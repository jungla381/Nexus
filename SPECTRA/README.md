# NEXUS STUDIO / SPECTRA

Ecualizador paramétrico de fase mínima de 24 bandas, con dinámica y análisis FFT. Versión de desarrollo 0.1.0; C++17 y JUCE 8.0.6.

## Compilación

En una máquina con CMake >= 3.22, Xcode o Visual Studio y acceso a JUCE:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Para binario universal en macOS, añadir `-DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0`.
El proyecto puede compilarse de forma independiente. La carpeta `.github/workflows` permite compilar los dos sistemas automáticamente si este proyecto se sitúa en la raíz de un repositorio. Los archivos VST3/AU aparecerán dentro de `build/SPECTRA_artefacts/Release/`.

## Uso

- Doble clic en el gráfico para activar una nueva banda; clic para seleccionarla; arrastrar para frecuencia y ganancia; rueda sobre un nodo para Q. Botón derecho desactiva una banda.
- Tipo y canal por banda. Los cortes ofrecen pendientes de 6, 12, 24, 48 y 96 dB/octava. Los demás filtros utilizan biquads.
- Rango dinámico: 0 dB desactiva la dinámica; valores negativos atenúan los picos, positivos realzan. Umbral del detector filtrado, ataque y liberación son ajustables. Solo Bell/Low Shelf/High Shelf tienen ganancia dinámica.
- Solo escucha la banda filtrada como pasa banda. Si se activan varios solos, se escucha el de menor número.
- La gráfica presenta espectro FFT real de suma mono de entrada y salida y respuesta EQ nominal agregada. En M/S y L/R esta respuesta no es una representación estéreo separada. La posición del nodo representa ganancia configurada y no pendiente o magnitud de un corte.
- Compensación automática opcional basada en relación de niveles de corto plazo, limitada a ±12 dB.
- Resonances muestra una sugerencia de pico espectral sin alterar ajustes (no diagnostica resonancias acústicas).
- 25 presets iniciales; el estado del DAW guarda parámetros, no el nombre del preset. A/B alterna una instantánea del editor.
- La salida tiene ganancia independiente, medidores de pico y bypass.

## Validación realizada

Prueba autónoma del motor DSP compilada con C++17 (GCC) y ejecutada en el entorno Linux. Pasaron comprobaciones a 44,1/48/96/192 kHz de ganancia Bell, filtros de corte de 96 dB, Notch, estantes, canal L independiente, valores finitos y detector dinámico.

```sh
c++ -std=c++17 -O2 -ISource Tests/DspTests.cpp -o spectra-tests
./spectra-tests
```

También se ha comprobado la sintaxis de PluginProcessor.cpp y PluginEditor.cpp contra cabeceras oficiales JUCE 8.0.6 (GCC, -fsyntax-only). No equivale a compilar ni enlazar los binarios.

Pendientes: compilación JUCE completa en macOS y Windows, validación pluginval, carga en DAW, pruebas de GUI, automatización, estado, estrés CPU/memoria, clics y evaluación auditiva; en el entorno local no se dispone de un host ni se ha compilado/enlazado JUCE. No es posible certificar compatibilidad FL Studio aún.

## Limitaciones de esta versión

No incluye fase lineal, multiselección, zoom de frecuencia ni presets externos de usuario independientes del host. El analizador y la respuesta son agregados; solo visualiza un canal de datos espectrales común. Q de los estantes está fijada por el diseño del filtro, y los cortes de orden superior utilizan secciones Butterworth; no todos los tipos aprovechan todos los controles. Cambiar tipos/pendientes/rutas/bypass puede causar transitorios; parámetros de frecuencia y ganancia se suavizan, pero hace falta validar automatización rápida y transiciones. El sistema de undo usa el UndoManager de JUCE; comportamiento exacto de host/gestos pendiente de prueba. A/B no se conserva entre nuevas instancias. Firma ad hoc de macOS no equivale a notarización ni autoriza distribución comercial garantizada.

## Instalación (solo tras compilación correcta)

- macOS VST3: copiar SPECTRA.vst3 a `~/Library/Audio/Plug-Ins/VST3/`.
- macOS AU: copiar SPECTRA.component a `~/Library/Audio/Plug-Ins/Components/`.
- Windows: copiar SPECTRA.vst3 a `C:\Program Files\Common Files\VST3\`.
- Volver a escanear efectos desde el administrador de plugins de FL Studio. No se recomienda desactivar globalmente Gatekeeper para instalar un plugin. 

## Licencias

El código DSP/GUI se ha escrito para este proyecto. JUCE se obtiene separadamente de su repositorio oficial y su licencia debe revisarse antes de distribuir un producto comercial. No se incorpora código ni interfaz de terceros.
