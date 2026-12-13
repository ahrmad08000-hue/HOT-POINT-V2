#include "DVKCarVisual.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"

UDVKCarVisualComponent::UDVKCarVisualComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UDVKCarVisualComponent::BeginPlay()
{
	Super::BeginPlay();
	if (VisualSet && Created.Num() == 0) BuildFromSet(VisualSet);
}

void UDVKCarVisualComponent::OnComponentDestroyed(bool bDestroyingHierarchy)
{
	Clear();
	Super::OnComponentDestroyed(bDestroyingHierarchy);
}

void UDVKCarVisualComponent::Clear()
{
	if (EmergencyLights && IsValid(EmergencyLights)) EmergencyLights->DestroyComponent();   // removes its lights, which hang on the nodes below
	EmergencyLights = nullptr;
	for (USceneComponent* C : Created) if (C && IsValid(C)) C->DestroyComponent();
	Created.Reset();
	Meshes.Reset();
	NodeList.Reset();
	NodeIndex.Reset();
	PanelNodes.Reset();
	for (int32 i = 0; i < 4; ++i) { CornerWheel[i] = -1; CornerCarrier[i] = -1; Spin[i] = 0.f; }
	MeshCount = 0;
}

bool UDVKCarVisualComponent::BuildFromSet(UDVKCarVisualSet* Set)
{
	Clear();
	AActor* Owner = GetOwner();
	if (!Set || !Owner) return false;
	VisualSet = Set;

	// create the nodes, parents first (the set is in the reference's bone order, but do not rely on it)
	const int32 N = Set->Nodes.Num();
	TArray<bool> Done; Done.Init(false, N);
	TMap<FName, int32> ByName;
	for (int32 i = 0; i < N; ++i) ByName.Add(Set->Nodes[i].Name, i);
	NodeList.SetNum(N);
	int32 Remaining = N;
	for (int32 Pass = 0; Pass < N + 1 && Remaining > 0; ++Pass)
	{
		for (int32 i = 0; i < N; ++i)
		{
			if (Done[i]) continue;
			const FDVKVisualNode& D = Set->Nodes[i];
			const int32* ParentIdx = (D.Parent == NAME_None) ? nullptr : ByName.Find(D.Parent);
			if (ParentIdx && !Done[*ParentIdx]) continue;   // wait for the parent
			USceneComponent* ParentComp = ParentIdx ? NodeList[*ParentIdx].Comp.Get() : static_cast<USceneComponent*>(this);
			const FVector ParentPivot = ParentIdx ? Set->Nodes[*ParentIdx].PivotCm : FVector::ZeroVector;

			USceneComponent* C = nullptr;
			if (D.Mesh)
			{
				UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(Owner, NAME_None, RF_Transient);
				M->SetStaticMesh(D.Mesh);
				M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				M->SetCastShadow(bCastShadows);
				Meshes.Add(M);
				++MeshCount;
				C = M;
			}
			else
			{
				C = NewObject<USceneComponent>(Owner, NAME_None, RF_Transient);
			}
			C->SetMobility(EComponentMobility::Movable);
			C->RegisterComponent();
			C->AttachToComponent(ParentComp, FAttachmentTransformRules::KeepRelativeTransform);
			C->SetRelativeLocation(D.PivotCm - ParentPivot);
			Created.Add(C);

			FNode& Nd = NodeList[i];
			Nd.Name = D.Name; Nd.PivotCm = D.PivotCm; Nd.RestLocal = D.PivotCm - ParentPivot;
			Nd.Role = D.Role; Nd.Corner = D.Corner; Nd.Comp = C;
			if (D.Role == EDVKVisualRole::Wheel && D.Corner >= 0 && D.Corner < 4) CornerWheel[D.Corner] = i;
			if (D.Role == EDVKVisualRole::WheelCarrier && D.Corner >= 0 && D.Corner < 4) CornerCarrier[D.Corner] = i;
			if (D.Role == EDVKVisualRole::DoorLeft || D.Role == EDVKVisualRole::DoorRight || D.Role == EDVKVisualRole::Hood || D.Role == EDVKVisualRole::Trunk) PanelNodes.Add(i);
			Done[i] = true; --Remaining;
		}
	}
	for (int32 i = 0; i < N; ++i) NodeIndex.Add(NodeList[i].Name, i);

	// police car: beacons, halos, siren (a set with an empty EmergencyLights gets nothing)
	if (Remaining == 0 && Set->EmergencyLights.HasContent())
	{
		UDVKEmergencyLightsComponent* E = NewObject<UDVKEmergencyLightsComponent>(Owner, NAME_None, RF_Transient);
		E->bAutoTick = bAutoTickEmergencyLights;
		E->RegisterComponent();
		EmergencyLights = E;
		E->Setup(Set->EmergencyLights, this);
	}
	return Remaining == 0;
}

USceneComponent* UDVKCarVisualComponent::GetNodeComponent(FName NodeName) const
{
	const int32* I = NodeIndex.Find(NodeName);
	return (I && NodeList.IsValidIndex(*I)) ? NodeList[*I].Comp.Get() : nullptr;
}

void UDVKCarVisualComponent::SetEmergencyLights(bool bOn)
{
	if (EmergencyLights) EmergencyLights->SetEmergencyLights(bOn);
}

void UDVKCarVisualComponent::SetSiren(bool bOn)
{
	if (EmergencyLights) EmergencyLights->SetSiren(bOn);
}

bool UDVKCarVisualComponent::IsPoliceCar() const
{
	return EmergencyLights && EmergencyLights->IsPolice();
}

void UDVKCarVisualComponent::StepEmergencyLights(float DeltaSeconds)
{
	if (EmergencyLights) EmergencyLights->Step(DeltaSeconds);
}

void UDVKCarVisualComponent::SetWheelStates(const TArray<FDVKWheelVisualState>& States, float DeltaSeconds)
{
	if (!VisualSet || DeltaSeconds <= 0.f) return;
	const float R = VisualSet->WheelRadiusCm;
	const FTransform Self = GetComponentTransform();
	const FVector Up = Self.GetUnitAxis(EAxis::Z);
	for (int32 c = 0; c < 4 && c < States.Num(); ++c)
	{
		const FDVKWheelVisualState& S = States[c];
		const int32 WI = CornerWheel[c];
		const int32 CI = CornerCarrier[c];
		if (WI < 0 && CI < 0) continue;
		const FVector RestLocal = (WI >= 0 ? NodeList[WI].PivotCm : NodeList[CI].PivotCm);   // model space
		const FVector RestWorld = Self.TransformPosition(RestLocal);

		// height of the wheel centre above its rest position, along the car's up axis
		float Offset;
		if (S.bGrounded)
		{
			const FVector CentreWorld = S.ContactPoint + S.ContactNormal * R;
			Offset = FVector::DotProduct(CentreWorld - RestWorld, Up);
		}
		else
		{
			Offset = -TravelCm;     // hangs at the end of its travel
		}
		Offset = FMath::Clamp(Offset, -(TravelCm + 6.f), TravelCm + 8.f);

		Spin[c] = FMath::Fmod(Spin[c] + S.AngularVelocity * DeltaSeconds, 2.f * PI);
		const float SteerDeg = FMath::RadiansToDegrees(S.SteerAngleRad);
		const float SpinDeg = FMath::RadiansToDegrees(Spin[c]);
		// Unreal: a positive pitch moves the top of a wheel backward, so rolling forward is a negative pitch.
		const FQuat SteerQ = FRotator(0.f, SteerDeg, 0.f).Quaternion();
		const FQuat SpinQ = FRotator(-SpinDeg, 0.f, 0.f).Quaternion();

		if (WI >= 0)
		{
			FNode& Nd = NodeList[WI];
			Nd.Comp->SetRelativeLocation(Nd.RestLocal + FVector(0.f, 0.f, Offset));
			Nd.Comp->SetRelativeRotation(SteerQ * SpinQ);
		}
		if (CI >= 0)
		{
			FNode& Nd = NodeList[CI];
			Nd.Comp->SetRelativeLocation(Nd.RestLocal + FVector(0.f, 0.f, Offset));
			Nd.Comp->SetRelativeRotation(SteerQ);
		}
	}
}

void UDVKCarVisualComponent::SetPanelOpen(EDVKVisualRole Panel, float Alpha)
{
	Alpha = FMath::Clamp(Alpha, 0.f, 1.f);
	for (int32 i : PanelNodes)
	{
		FNode& Nd = NodeList[i];
		if (Nd.Role != Panel || !Nd.Comp) continue;
		FRotator R = FRotator::ZeroRotator;
		switch (Panel)
		{
		case EDVKVisualRole::DoorLeft: R.Yaw = 65.f * Alpha; break;
		case EDVKVisualRole::DoorRight: R.Yaw = -65.f * Alpha; break;
		case EDVKVisualRole::Hood: R.Pitch = 50.f * Alpha; break;
		case EDVKVisualRole::Trunk: R.Pitch = -50.f * Alpha; break;
		default: break;
		}
		Nd.Comp->SetRelativeRotation(R);
	}
}

FVector UDVKCarVisualComponent::GetWheelCentreWorld(int32 Corner) const
{
	if (Corner < 0 || Corner > 3 || CornerWheel[Corner] < 0) return FVector::ZeroVector;
	const FNode& Nd = NodeList[CornerWheel[Corner]];
	return Nd.Comp ? Nd.Comp->GetComponentLocation() : FVector::ZeroVector;
}

FVector UDVKCarVisualComponent::GetNodePointWorld(FName NodeName, FVector LocalPoint) const
{
	const int32* I = NodeIndex.Find(NodeName);
	if (!I || !NodeList[*I].Comp) return FVector::ZeroVector;
	return NodeList[*I].Comp->GetComponentTransform().TransformPosition(LocalPoint);
}

FVector UDVKCarVisualComponent::GetWheelAxleWorld(int32 Corner) const
{
	if (Corner < 0 || Corner > 3 || CornerWheel[Corner] < 0) return FVector::RightVector;
	const FNode& Nd = NodeList[CornerWheel[Corner]];
	return Nd.Comp ? Nd.Comp->GetComponentTransform().GetUnitAxis(EAxis::Y) : FVector::RightVector;
}

FVector UDVKCarVisualComponent::GetWheelTopWorld(int32 Corner) const
{
	if (Corner < 0 || Corner > 3 || CornerWheel[Corner] < 0 || !VisualSet) return FVector::ZeroVector;
	const FNode& Nd = NodeList[CornerWheel[Corner]];
	return Nd.Comp ? Nd.Comp->GetComponentTransform().TransformPosition(FVector(0.f, 0.f, VisualSet->WheelRadiusCm)) : FVector::ZeroVector;
}

// ---------------------------------------------------------------------------------------------------------------------
ADVKCarPreviewActor::ADVKCarPreviewActor()
{
	PrimaryActorTick.bCanEverTick = true;
	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
	Visual = CreateDefaultSubobject<UDVKCarVisualComponent>(TEXT("Visual"));
	Visual->SetupAttachment(Root);
	Visual->bAutoTickEmergencyLights = false;   // this actor steps them in Step(), also in the editor viewport
}

bool ADVKCarPreviewActor::Rebuild()
{
	if (!Catalog) Catalog = LoadObject<UDVKCarCatalog>(nullptr, TEXT("/Game/DVK/CarCatalog.CarCatalog"));
	if (!Catalog) return false;
	const FDVKCatalogEntry* Entry = Catalog->Cars.Find(CarName);
	if (!Entry) return false;
	UDVKCarVisualSet* VS = Entry->Visual.LoadSynchronous();
	if (!VS) return false;
	Visual->VisualSet = VS;
	AppliedEmergencyLights = -1; AppliedSiren = -1;
	return Visual->BuildFromSet(VS);
}

void ADVKCarPreviewActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Rebuild();
	Step(0.f);
}

void ADVKCarPreviewActor::Step(float DeltaSeconds)
{
	Visual->SetPanelOpen(EDVKVisualRole::DoorLeft, DoorsOpen);
	Visual->SetPanelOpen(EDVKVisualRole::DoorRight, DoorsOpen);
	Visual->SetPanelOpen(EDVKVisualRole::Hood, HoodOpen);
	Visual->SetPanelOpen(EDVKVisualRole::Trunk, TrunkOpen);
	if (Visual->GetEmergencyLightsComponent())
	{
		if (AppliedEmergencyLights != (int8)bEmergencyLights) { Visual->SetEmergencyLights(bEmergencyLights); AppliedEmergencyLights = (int8)bEmergencyLights; }
		if (AppliedSiren != (int8)bSiren) { Visual->SetSiren(bSiren); AppliedSiren = (int8)bSiren; }
		if (DeltaSeconds > 0.f) Visual->StepEmergencyLights(DeltaSeconds);
	}
	if (DeltaSeconds <= 0.f || !Visual->VisualSet) return;
	const float R = Visual->VisualSet->WheelRadiusCm * 0.01f;
	const float Omega = (PreviewSpeedKph / 3.6f) / FMath::Max(R, 0.1f);
	TArray<FDVKWheelVisualState> S;
	S.SetNum(4);
	for (int32 i = 0; i < 4; ++i)
	{
		S[i].bGrounded = true;
		S[i].ContactPoint = GetActorLocation();                       // the ground under the car: the wheels sit at their rest height
		S[i].ContactNormal = FVector::UpVector;
		S[i].SteerAngleRad = (i < 2) ? FMath::DegreesToRadians(PreviewSteerDeg) : 0.f;
		S[i].AngularVelocity = Omega;
	}
	Visual->SetWheelStates(S, DeltaSeconds);
}

void ADVKCarPreviewActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Step(DeltaSeconds);
}
