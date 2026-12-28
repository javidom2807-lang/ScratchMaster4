# ScratchMaster4

Plugin de audio **VST3** en C++20 y JUCE 8 diseñado para **Fender Studio Pro**, enfocado en emular de forma orgánica, expresiva y no repetitiva a un DJ real haciendo *scratch* en vivo (Boom Bap, Rap Groove, Battle Agg. y Street Cuts) sobre **audio entrante en tiempo real** o un **sample cargado** (WAV/AIFF/FLAC).

## Características principales

### 1. Motor DSP de realismo
- **Cero movimientos lineales:** Trayectorias de plato evaluadas con **curvas Bézier cúbicas** filtradas por un modelo físico de **motor + fricción sobre slipmat** (controlado por `Vinyl Speed` e `Inertia`).
- **Audio anti-artefactos:** Buffer circular estéreo preasignado con **interpolación Hermite cúbica de 4 puntos** para varispeed/reversa limpio, filtro antialiasing adaptativo y DC blocker.
- **Crossfader battle anti-click:** Curva rápida configurable (`Cut Sharpness`) con **micro-fade / slew limiter de 1 a 3 ms** ligeramente humanizado en cada corte.
- **Humanización orgánica (`Humanize`):** Desviaciones de timing de **±5 ms a ±18 ms** respecto a `AudioPlayHead`, jitter en amplitud/velocidad y asimetría en apertura/cierre del fader.

### 2. Motor generativo (Markov Chain sin locks)
- Diccionario de 10 estados musicales: `Rest/Breath`, `Baby Scratch`, `Chirp`, `Transform`, `Forward`, `Stutter/Release`, `1-Click Flare`, `2-Click Flare`, `Drag` y `Spinback`.
- Matrices de transición diferenciadas para **Boom Bap**, **Rap Groove**, **Battle Agg.** y **Street Cuts**, con frases de 1, 2 o 4 compases y penalización anti-repetición.
- Generación en **doble buffer preasignado sin locks** (`PhraseDoubleBuffer`) para evitar asignaciones de memoria o bloqueos en `processBlock`.
- `Re-roll / Live` regenera una nueva secuencia al instante; `Freeze` bloquea la frase actual en bucle.

### 3. Interfaz oscura neón con DJ animado a 60 fps
- Ilustración multicapa del DJ reactiva a la música leyendo variables `std::atomic` desde `juce::Timer` (~60 Hz):
  - Cabeza/torso con *bounce* sincronizado al BPM (`AudioPlayHead`).
  - Mano en el vinilo sincronizada a la posición real del plato.
  - Arcos luminosos/cue del vinilo girando con la física real del motor.
  - Mano en el mixer sincronizada al corte real del crossfader.
- Visualizador en tiempo real con curva de plato (cian), curva de crossfader (morado), trayectoria Bézier punteada próxima, texto `CURRENT TECHNIQUE` y mini crossfader.
- Soporta modo **Live Input** y modo **Sample** (botón de carga o *drag & drop* de WAV/AIFF/FLAC sobre la interfaz).

## Descargar el VST3 compilado (Windows)

Este proyecto se compila automáticamente en **GitHub Actions** (`windows-latest` / Visual Studio 2022):
1. Ve a la pestaña **Actions** del repositorio.
2. Abre la última ejecución verde de **Build ScratchMaster4 VST3 (Windows)**.
3. Descarga el artefacto **`ScratchMaster4-Windows-VST3`**.
4. Descomprime y copia la carpeta `ScratchMaster4.vst3` en:
   `C:\Program Files\Common Files\VST3\`
5. Escanea los plugins en **Fender Studio Pro**.

## Compilación manual (opcional, Windows)

```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64 -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target ScratchMaster4_VST3 --parallel
```
El plugin generado quedará en `build/ScratchMaster4_artefacts/Release/VST3/ScratchMaster4.vst3`.
