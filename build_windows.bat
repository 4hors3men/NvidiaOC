@echo off
setlocal
cd /d "%~dp0"
where cmake >nul 2>nul
if errorlevel 1 (
  echo Instale CMake e Visual Studio Build Tools com Desenvolvimento para desktop com C++.
  pause
  exit /b 1
)
taskkill /F /IM NvidiaOC.exe >nul 2>nul
cmake -S . -B build -A x64
if errorlevel 1 goto failure
cmake --build build --config Release
if errorlevel 1 goto failure
ctest --test-dir build -C Release --output-on-failure
if errorlevel 1 goto failure
if not exist dist mkdir dist
copy /Y build\Release\NvidiaOC.exe dist\NvidiaOC.exe >nul
if errorlevel 1 goto failure
copy /Y build\Release\vf_curve.dll dist\vf_curve.dll >nul
if errorlevel 1 goto failure
echo Compilacao v1.3.13 concluida: dist\NvidiaOC.exe e dist\vf_curve.dll
echo Nenhuma configuracao ou perfil foi excluido.
pause
exit /b 0
:failure
echo Falha. Consulte a mensagem acima.
pause
exit /b 1
