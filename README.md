# YINYANG RISE CUT 1.0 - YIN YANG MUSIK

## Estado
- DSP y 24 presets: compilados y probados (tests/dsp_tests.cpp, Linux, g++).
- Plugin JUCE (procesador e interfaz): codigo escrito, TODAVIA SIN COMPILAR.
- VST3: no incluido. Se genera con una de las dos opciones de abajo.
- Sin probar en ningun DAW.

## Opcion A: compilar en tu PC
1. Instala Visual Studio 2022 Community ("Desarrollo para el escritorio con C++"), CMake y Git.
2. Doble clic en BUILD_WINDOWS.bat (la primera vez descarga JUCE; necesita internet).
3. Clic derecho en INSTALL.bat > Ejecutar como administrador.

## Opcion B: compilar gratis en GitHub (sin instalar nada)
1. Crea un repositorio y sube el contenido de esta carpeta (incluida .github; lo mas facil es con GitHub Desktop).
2. Pestana Actions > "Compilar VST3 (Windows)".
3. Si termina en verde, descarga el artefacto y copia la carpeta "YINYANG RISE CUT.vst3" a C:\Program Files\Common Files\VST3\

## FL Studio
Options > Manage plugins > Find installed plugins. Luego, en el Mixer, anade "YINYANG RISE CUT" en un slot de efecto.

## Uso
- Rise Time (modo libre) o compases (Rise Sync). Con Loop, la subida se repite.
- Para lanzar la subida en un punto concreto: automatiza "Rise On" (modo libre) o usa Rise Sync.
- Cut Sync usa el BPM del DAW; desactivado usa "Free BPM".
- "Avanzado": filtro, pitch, ruido, reverb y ajustes de corte.
- Clic en el medidor para borrar CLIP. Doble clic en un control: valor por defecto.
- El ruido se silencia cuando el DAW esta parado.

## Lista de comprobacion en el DAW
Carga; audio entra y sale; 4 modos; cambiar BPM; automatizar Mix; guardar/reabrir proyecto; guardar/cargar preset; 44.1 y 96 kHz.

## Limitaciones de la 1.0
- Titulo con tipografia del sistema, sin el trazo de pincel de la imagen.
- Barra de herramientas anadida debajo del diseno original.
- Pitch por lineas de retardo: con intervalos grandes se nota modulacion.
- "Peak Protect" es saturacion suave, no un limitador true-peak.
- La comparacion A/B no se guarda al cerrar el proyecto.
