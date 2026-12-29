@echo off
cd /d "%~dp0"
where cmake >nul 2>nul || (echo ERROR: falta CMake. Instalalo desde cmake.org y marca "Add to PATH". & goto :fail)
where git >nul 2>nul || (echo ERROR: falta Git. Instalalo desde git-scm.com. & goto :fail)
cmake -S . -B build -A x64 || (echo ERROR en la configuracion. Instala Visual Studio 2022 con "Desarrollo para el escritorio con C++". & goto :fail)
cmake --build build --config Release --parallel || (echo ERROR de compilacion. Copia el primer mensaje "error" y pasalo para corregirlo. & goto :fail)
ctest --test-dir build -C Release --output-on-failure || (echo ERROR: fallan las pruebas de audio. & goto :fail)
if not exist "build\YinYangRiseCut_artefacts\Release\VST3\YINYANG RISE CUT.vst3" (echo ERROR: no se genero el VST3. & goto :fail)
echo.
echo CORRECTO. Ahora ejecuta INSTALL.bat como administrador.
pause
exit /b 0
:fail
pause
exit /b 1
