@echo off
cd /d "%~dp0"
net session >nul 2>nul || (echo Haz clic derecho en INSTALL.bat y elige "Ejecutar como administrador". & pause & exit /b 1)
set "SRC=build\YinYangRiseCut_artefacts\Release\VST3\YINYANG RISE CUT.vst3"
if not exist "%SRC%" set "SRC=YINYANG RISE CUT.vst3"
if not exist "%SRC%" (echo No encuentro el VST3. Ejecuta antes BUILD_WINDOWS.bat. & pause & exit /b 1)
xcopy "%SRC%" "%CommonProgramFiles%\VST3\YINYANG RISE CUT.vst3\" /E /I /Y || (echo ERROR al copiar. Cierra el DAW y repite. & pause & exit /b 1)
echo Instalado en %CommonProgramFiles%\VST3
pause
