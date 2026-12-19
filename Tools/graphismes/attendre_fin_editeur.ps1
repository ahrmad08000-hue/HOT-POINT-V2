# T10 : attend la fin de l'éditeur ouvert par Claude ; s'il a fini de s'arrêter (journal immobile depuis 20 s après « EOS_Shutdown ») mais que
# son processus traîne, il est fermé. Ne touche qu'à un éditeur lancé sur /Engine/Maps/Entry (jamais une fenêtre de jeu du créateur).
for ($i = 0; $i -lt 60; $i++) {
    $p = Get-CimInstance Win32_Process -Filter "Name='UnrealEditor.exe'" | Where-Object { $_.CommandLine -match '/Engine/Maps/Entry' }
    if (-not $p) { 'editeur ferme'; exit 0 }
    $j = Get-Item "$PSScriptRoot\..\..\Saved\Logs\HotPoint.log"
    if (((Get-Date) - $j.LastWriteTime).TotalSeconds -gt 20 -and (Get-Content $j -Tail 3 | Select-String 'EOS_Shutdown|Log file closed')) {
        $p | ForEach-Object { Stop-Process -Id $_.ProcessId -Force -Confirm:$false }; 'editeur arrete, processus retire'; exit 0
    }
    Start-Sleep 2
}
'editeur toujours ouvert'; exit 1
