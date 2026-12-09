@echo off
setlocal
echo ==== Instalando NemonConverter ====
net session >nul 2>&1
if %errorlevel% neq 0 (
  echo Ejecuta este archivo como ADMINISTRADOR: clic derecho ^> Ejecutar como administrador
  pause
  exit /b 1
)
xcopy /E /I /Y "%~dp0NemonConverter.vst3" "%CommonProgramFiles%\VST3\NemonConverter.vst3"
if not exist "%APPDATA%\NemonConverter\tools" mkdir "%APPDATA%\NemonConverter\tools"
copy /Y "%~dp0tools\*.exe" "%APPDATA%\NemonConverter\tools\"
echo.
echo Listo. En FL Studio: Options ^> Manage plugins ^> Find installed plugins.
pause
