@echo off
rem Build first so the game always runs the newest code. Close a running game before starting this.
call "%~dp0Build.cmd"
if errorlevel 1 (
  echo.
  echo Build failed. If the game is already running, close it and try again.
  pause
  exit /b 1
)
setlocal
set "UE_EDITOR=C:\Program Files\Epic Games\UE_5.5\Engine\Binaries\Win64\UnrealEditor.exe"
if not exist "%UE_EDITOR%" (
  echo Unreal Engine 5.5 was not found. Edit UE_EDITOR in this launcher.
  pause
  exit /b 1
)
if not exist "%~dp0Binaries\Win64\UnrealEditor-RollerCombatPrototype.dll" (
  echo Build the project using Build.cmd first.
  pause
  exit /b 1
)
start "Roller Combat" "%UE_EDITOR%" "%~dp0RollerCombatPrototype.uproject" /Game/Maps/CityCombat -game -windowed -ResX=1600 -ResY=900 -log
