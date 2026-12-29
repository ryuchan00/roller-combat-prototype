@echo off
setlocal
set "UE=C:\Program Files\Epic Games\UE_5.5\Engine"
set "PROJECT=%~dp0RollerCombatPrototype.uproject"
call "%UE%\Build\BatchFiles\Build.bat" RollerCombatPrototypeEditor Win64 Development "%PROJECT%" -WaitMutex
if errorlevel 1 exit /b 1
if not exist "%~dp0Content\Building" (
  echo Run Scripts\import_vault_assets.py first. See README.md.
  exit /b 1
)
rem The first import reports missing assets that it is about to create, so check its output instead of its exit code.
if not exist "%~dp0Content\Materials\M_Puff.uasset" "%UE%\Binaries\Win64\UnrealEditor-Cmd.exe" "%PROJECT%" -run=pythonscript -script="%~dp0Scripts\import_assets.py" -unattended -nullrhi
if not exist "%~dp0Content\Audio\S_Zoom.uasset" exit /b 1
if not exist "%~dp0Content\Maps\CityCombat.umap" "%UE%\Binaries\Win64\UnrealEditor-Cmd.exe" "%PROJECT%" -run=pythonscript -script="%~dp0Scripts\create_map.py" -unattended -nullrhi -nosound
if not exist "%~dp0Content\Maps\CityCombat.umap" exit /b 1
echo Build complete. Start the game with Launch.cmd.
