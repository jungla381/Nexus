# Manual de usuario de KNOCK
1. Instala el binario VST3 en `~/Library/Audio/Plug-Ins/VST3` (Mac) o `C:\Program Files\Common Files\VST3` (Windows). AU: `~/Library/Audio/Plug-Ins/Components` (Mac). En FL Studio, abre Options → Manage plugins, verifica la carpeta y vuelve a escanear. Las opciones del host pueden variar.
2. Carga KNOCK en el canal de mezcla que quieras comprimir. Selecciona un preset o empieza en CLEAN.
3. Ajusta threshold hasta ver reducción de ganancia durante las partes fuertes. Ratio ajusta la intensidad, attack determina velocidad de entrada y release la recuperación. Knee controla suavidad alrededor del umbral.
4. Ajusta makeup para compensar el nivel, sin clipping. Output aplica ajuste final. Mix permite compresión paralela (100% totalmente procesado).
5. Cambia el modo para variar la respuesta temporal y el carácter. El control de saturación añade color armónico; úsalo con moderación.
6. RMS (desactivado: pico) cambia la detección; Sidechain HP evita que el exceso de graves controle toda la compresión. EXT SC activa un detector auxiliar si el host ofrece y enruta ese bus.
7. Lookahead adelanta la detección con respecto al audio; el plugin siempre declara 20 ms de latencia. Stereo Link controla el acoplamiento de reducción entre canales. Auto Gain aporta compensación aproximada y Auto Release adapta la recuperación.
8. Pulsa A/B para comparar dos configuraciones durante la sesión del editor. Copy A → B copia el ajuste actual a ambos espacios; cambia una de ellas antes de comparar. ORIGINAL permite escuchar la entrada sin el procesamiento (con retardo compensado).
9. Guarda el proyecto en tu DAW para recuperar los parámetros. Los presets de fábrica no deben sustituir las decisiones de mezcla.
