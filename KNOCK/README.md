# KNOCK — NEXUS STUDIO
**Professional Dynamics Compressor — versión de desarrollo 0.1.0**

Proyecto independiente C++17/JUCE 8.0.6, VST3 para macOS y Windows y AU para macOS. El motor y la interfaz son originales; no se ha modificado VYBE.

## Funciones
- Compresión de rodilla dura/suave, ratio entre 1 y 20:1 y un valor extremo de pendiente de limitación (21). No es un limitador brickwall ni true peak.
- Ataque, release, threshold, makeup, input/output, mezcla paralela, filtro de detector, enlace estéreo, sidechain externo, RMS/peak, compensación y release automáticos.
- Cuatro respuestas diferentes: Clean (control digital), FET Style (respuesta más rápida y saturación de carácter), Optical Style (rodilla suave y liberación más dependiente del programa), Bus (envolvente y knee más suaves).
- Lookahead de 0–20 ms. Latencia fija de 20 ms (redondeada a muestras) comunicada al host y preservada en bypass/escucha original. Cambiar lookahead no cambia la latencia.
- Medidores de pico, reducción de ganancia e historial; la curva representa la función de compresión estática (no incluye smoothing, compensación o saturación).
- 25 presets de fábrica; parámetros automatizables, estado guardado por el host, comparación A/B en memoria del editor.
- Interfaz redimensionable con potenciómetros y controles de texto.

## Compilación
Requiere CMake 3.22 o posterior, Git, Internet para descargar JUCE y las herramientas nativas de la plataforma.

macOS:
```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Windows (Visual Studio 2022):
```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Los binarios aparecerán en `build/KNOCK_artefacts/Release`. El workflow incluido requiere que el contenido de este proyecto esté en la raíz de un repositorio GitHub. Si se integra en un monorepo, debe ajustarse el directorio de trabajo y la ruta de artefactos.

## Prueba autónoma del DSP
Sin JUCE:
```sh
g++ -std=c++17 -O2 -Wall -Wextra -I Source tests/dsp.cpp -o knock-tests
./knock-tests
```
O mediante CMake con `-DKNOCK_DSP_ONLY=ON`.

## Estado y limitaciones
- Pruebas DSP ejecutadas localmente con g++: curva, soft knee, limiting ratio, compensación de latencia por impulso, respuesta ataque/release, sidechain, mono/estéreo, 25 presets, y 44,1–192 kHz: superadas.
- Revisada la sintaxis C++ de PluginProcessor y PluginEditor con headers JUCE 8.0.6 y g++ en Linux (sin errores).
- Pendiente: compilación JUCE nativa y validación de binarios/macOS universal/Windows, pluginval y pruebas reales en FL Studio y otros hosts, editor/retina/renderizado, automatización, roundtrip de estado, CPU/RAM, clics y cambios de modo.
- No se ha implementado oversampling, undo/redo ni medición true-peak. A/B solo dura mientras el editor está abierto. La firma ad hoc no es notarización de Apple.
- El modo externo usa el sidechain solo cuando el bus auxiliar está habilitado por el host; si no está disponible, utiliza la señal interna.
- Escucha original y bypass suavizan la transición; incluso en estos casos se mantiene el retardo declarado.
- No se garantiza un resultado de mezcla concreto: dependen de material y configuración.

## Licencias
JUCE 8 se obtiene por FetchContent; no está redistribuido en el código original. JUCE se ofrece con licencia comercial o AGPLv3; antes de una distribución comercial cerrada, Nexus Studio debe revisar y obtener una licencia compatible. No se asigna licencia al código original sin autorización del titular.
