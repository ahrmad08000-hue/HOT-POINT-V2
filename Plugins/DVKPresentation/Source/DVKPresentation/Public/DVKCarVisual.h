#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "Engine/DataAsset.h"
#include "DVKEmergencyLights.h"
#include "DVKCarVisual.generated.h"

class UStaticMesh;
class UStaticMeshComponent;
class USoundBase;
class UDVKVehicleSoundSet;

/** What a node of the car model is for. */
UENUM(BlueprintType)
enum class EDVKVisualRole : uint8
{
	None,
	/** WHEEL_<corner> and everything under it: follows the ground, steers (front) and spins. */
	Wheel,
	/** SUSP_<corner> and everything under it (brake calipers): follows the ground and steers, does not spin. */
	WheelCarrier,
	DoorLeft,
	DoorRight,
	Hood,
	Trunk
};

/** One node of the car model: a bone of the reference's skeleton with its mesh (if it has geometry). Positions are the car's model space, cm, X forward, Y right, Z up, origin on the ground. */
USTRUCT(BlueprintType)
struct DVKPRESENTATION_API FDVKVisualNode
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Name;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Parent;
	/** Pivot of the node in model space (for a door, bonnet or boot: the hinge). The mesh vertices are relative to it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector PivotCm = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UStaticMesh> Mesh;
	/** Wheel corner for Wheel / WheelCarrier nodes: 0 front left, 1 front right, 2 rear left, 3 rear right (the order of the vehicle simulation). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Corner = -1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) EDVKVisualRole Role = EDVKVisualRole::None;
};

/** The whole model of one car, as data: built by ue_build_car_visual.py from the reference's skeleton and the imported meshes. */
UCLASS(BlueprintType)
class DVKPRESENTATION_API UDVKCarVisualSet : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") FName CarName;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") TArray<FDVKVisualNode> Nodes;
	/** Tyre radius per wheel (cm), the same for the four unless the car has staggered wheels. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") float WheelRadiusCm = 33.f;
	/** Sound set to use with this car (optional). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") TSoftObjectPtr<UDVKVehicleSoundSet> SoundSet;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") FString Source;
	/** Beacons, blinking halos, siren and police flags. EMPTY for every car except the police car: the visual component then creates no emergency component. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") FDVKEmergencyLightConfig EmergencyLights;
};

/** Catalogue: which visual set (and sound set) goes with which car name of the preset tables. */
USTRUCT(BlueprintType)
struct DVKPRESENTATION_API FDVKCatalogEntry
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UDVKCarVisualSet> Visual;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UDVKVehicleSoundSet> SoundSet;
};

UCLASS(BlueprintType)
class DVKPRESENTATION_API UDVKCarCatalog : public UDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Catalog") TMap<FName, FDVKCatalogEntry> Cars;
};

/** What the visual needs from the simulation for one wheel. World-space contact (cm) and the angles of the wheel. */
USTRUCT(BlueprintType)
struct DVKPRESENTATION_API FDVKWheelVisualState
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bGrounded = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector ContactPoint = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector ContactNormal = FVector::UpVector;
	/** Steering angle of the wheel, radians, positive = to the right. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SteerAngleRad = 0.f;
	/** Rolling speed, rad/s, positive = the car rolls forward. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AngularVelocity = 0.f;
};

/**
 * The 3D car on a vehicle pawn: builds the nodes of a UDVKCarVisualSet as components under this one (put this component under the body,
 * at the height of the ground when the car rests), and animates the wheels from the simulation: each wheel touches the ground it
 * is on (or hangs at the end of its travel in the air), steers and rolls; calipers steer; doors, bonnet and boot can be opened.
 * No dependency on the physics plugin: fill FDVKWheelVisualState from its wheel states and call SetWheelStates every frame.
 */
UCLASS(ClassGroup = (Vehicle), meta = (BlueprintSpawnableComponent))
class DVKPRESENTATION_API UDVKCarVisualComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UDVKCarVisualComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual") TObjectPtr<UDVKCarVisualSet> VisualSet;
	/** Free length of suspension travel below the rest position, cm (the wheel hangs this far below its rest height in the air). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual") float TravelCm = 14.f;
	/** Collision of the visual meshes: none (the pawn's box is the collision). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual") bool bCastShadows = true;

	/** Builds (or rebuilds) the components from the visual set. Called by BeginPlay; callable from the editor / tests. */
	UFUNCTION(BlueprintCallable, Category = "Visual") bool BuildFromSet(UDVKCarVisualSet* Set);
	UFUNCTION(BlueprintCallable, Category = "Visual") void SetWheelStates(const TArray<FDVKWheelVisualState>& States, float DeltaSeconds);
	/** Open (1) or close (0) the doors, bonnet and boot: door left / right: +/-65 degrees about the vertical hinge, bonnet +50, boot -50 about the lateral hinge. */
	UFUNCTION(BlueprintCallable, Category = "Visual") void SetPanelOpen(EDVKVisualRole Panel, float Alpha);
	/** Number of mesh components that were created. */
	UFUNCTION(BlueprintPure, Category = "Visual") int32 GetMeshCount() const { return MeshCount; }
	/** Where a wheel mesh is right now in world space: the centre of wheel Corner (test hook). */
	UFUNCTION(BlueprintPure, Category = "Visual") FVector GetWheelCentreWorld(int32 Corner) const;
	/** World position of the point on the wheel that is at the top at rest, now (test hook: it moves forward with the car rolling forward). */
	UFUNCTION(BlueprintPure, Category = "Visual") FVector GetWheelTopWorld(int32 Corner) const;
	/** The axle direction of a wheel (its local Y axis) in world space (test hook: turns with the steering, not with the rolling). */
	UFUNCTION(BlueprintPure, Category = "Visual") FVector GetWheelAxleWorld(int32 Corner) const;
	/** World position of a point given in the local space of a node (test hook, for example a door's rear edge relative to its hinge). */
	UFUNCTION(BlueprintPure, Category = "Visual") FVector GetNodePointWorld(FName NodeName, FVector LocalPoint) const;
	/** The component that stands for a node of the model (null if the set has no such node). */
	UFUNCTION(BlueprintPure, Category = "Visual") USceneComponent* GetNodeComponent(FName NodeName) const;

	// ---- police car functions (only a set with a non-empty EmergencyLights gets them; all of these do nothing on the other cars)
	/** The beacons / halos / siren component, null when the set has no emergency lights. */
	UFUNCTION(BlueprintPure, Category = "Emergency") UDVKEmergencyLightsComponent* GetEmergencyLightsComponent() const { return EmergencyLights; }
	/** Beacons turn and shine, halos blink (true) or everything dark and still (false). */
	UFUNCTION(BlueprintCallable, Category = "Emergency") void SetEmergencyLights(bool bOn);
	/** Siren on (start sound then loop) or off. */
	UFUNCTION(BlueprintCallable, Category = "Emergency") void SetSiren(bool bOn);
	/** The reference's IsPolice flag of the active variant (false on a car without emergency lights). */
	UFUNCTION(BlueprintPure, Category = "Emergency") bool IsPoliceCar() const;
	/** Advance the emergency lights by hand (used when bAutoTickEmergencyLights is off). */
	UFUNCTION(BlueprintCallable, Category = "Emergency") void StepEmergencyLights(float DeltaSeconds);
	/** The emergency component steps itself with its own tick. Off: something else calls StepEmergencyLights (the car preview actor does). Read when the model is built. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Emergency") bool bAutoTickEmergencyLights = true;

	virtual void BeginPlay() override;
	virtual void OnComponentDestroyed(bool bDestroyingHierarchy) override;

private:
	struct FNode
	{
		FName Name;
		FVector PivotCm = FVector::ZeroVector;
		FVector RestLocal = FVector::ZeroVector;   // location relative to the parent node at rest
		EDVKVisualRole Role = EDVKVisualRole::None;
		int32 Corner = -1;
		TObjectPtr<USceneComponent> Comp;
	};
	TArray<FNode> NodeList;
	TMap<FName, int32> NodeIndex;
	int32 CornerWheel[4] = { -1, -1, -1, -1 };
	int32 CornerCarrier[4] = { -1, -1, -1, -1 };
	TArray<int32> PanelNodes;
	float Spin[4] = { 0.f, 0.f, 0.f, 0.f };   // radians, accumulated
	int32 MeshCount = 0;

	UPROPERTY(Transient) TArray<TObjectPtr<USceneComponent>> Created;
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> Meshes;
	UPROPERTY(Transient) TObjectPtr<UDVKEmergencyLightsComponent> EmergencyLights;

	void Clear();
};

/**
 * Drop it in a level to see a car: builds the 3D model of CarName from the catalogue (default /Game/DVK/CarCatalog), also in the editor viewport.
 * The wheels can roll and steer (PreviewSpeedKph, PreviewSteerDeg) and the doors, bonnet and boot can be opened, to check the model without driving.
 */
UCLASS()
class DVKPRESENTATION_API ADVKCarPreviewActor : public AActor
{
	GENERATED_BODY()

public:
	ADVKCarPreviewActor();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Preview") TObjectPtr<UDVKCarVisualComponent> Visual;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Preview") FName CarName = TEXT("car_046");
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Preview") TObjectPtr<UDVKCarCatalog> Catalog;
	/** Roll the wheels as if the car drove at this speed (0 = still). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Preview") float PreviewSpeedKph = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Preview") float PreviewSteerDeg = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Preview", meta = (ClampMin = "0", ClampMax = "1")) float DoorsOpen = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Preview", meta = (ClampMin = "0", ClampMax = "1")) float HoodOpen = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Preview", meta = (ClampMin = "0", ClampMax = "1")) float TrunkOpen = 0.f;
	/** Police car only: beacons turning and halos blinking. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Preview") bool bEmergencyLights = true;
	/** Police car only: the siren (start sound then loop). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Preview") bool bSiren = false;

	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Preview") bool Rebuild();
	/** Advance the preview by DeltaSeconds (the tick calls it; callable by hand for tests). */
	UFUNCTION(BlueprintCallable, Category = "Preview") void Step(float DeltaSeconds);

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual bool ShouldTickIfViewportsOnly() const override { return true; }

private:
	int8 AppliedEmergencyLights = -1;
	int8 AppliedSiren = -1;
};
