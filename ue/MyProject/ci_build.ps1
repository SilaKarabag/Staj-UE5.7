$Project = "$env:CI_PROJECT_DIR\MyProject.uproject" 

$SavedDir = "$env:CI_PROJECT_DIR\Saved\TextSplitTest" 

 

New-Item -ItemType Directory -Force -Path $SavedDir 

Copy-Item "$env:CI_PROJECT_DIR\TestAssets\input.txt" "$SavedDir\input.txt" 

 

& "C:\Program Files\Epic Games\UE_5.7\Engine\Build\BatchFiles\Build.bat" MyProjectEditor Win64 Development "$Project" -WaitMutex 

if ($LASTEXITCODE -ne 0) { Write-Host "BUILD FAILED"; exit 1 } 

 

& "C:\Program Files\Epic Games\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$Project" -ExecCmds="Automation RunTests OyunTestleri.Dinamik.MetinParcalamaDinamikTesti;Quit" -nullrhi -nosound -unattended -nopause -log -testexit="Automation Test Queue Empty" 

if ($LASTEXITCODE -ne 0) { Write-Host "TESTS FAILED"; exit 1 }