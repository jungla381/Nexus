# Estado de la colección Nexus Studio 0.1.0

Proyectos independientes escritos en C++17 y JUCE, con motores DSP y editores originales. No son versiones comerciales finales. Consulte el README de cada plugin para conocer las funciones desarrolladas y pendientes.
- SPECTRA: EQ paramétrico de 24 bandas, dinámica, FFT, siete filtros básicos, presets.
- KNOCK: compresión con cuatro modos, sidechain, compresión paralela, lookahead y 25 presets.
- VOX: cadena vocal configurable y AUTO MIX (análisis de señal, ajustes manuales y presets).
- PULSE: modulador de volumen sincronizado, disparo por MIDI/audio sidechain, 20 formas, gráfico editable y tres modos de bandas.

Comprobaciones: pruebas matemáticas/DSP locales y análisis sintáctico de C++ contra los encabezados JUCE 8.0.6. La compilación enlazada, los paquetes nativos, la carga/escucha en FL Studio, automatización real del host, captura de interfaces y pluginval no se han verificado localmente. Los resultados remotos solo pueden confirmarse con los registros de GitHub Actions.

Las compilaciones de GitHub Actions están configuradas para producir ocho ZIP distintos (Mac universal con VST3/AU, Windows x64 con VST3), con firma ad hoc en macOS, no notarizada. VYBE permanece intacto.
