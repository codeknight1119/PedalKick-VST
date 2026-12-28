# PedalKick

PedalKick is a minimal MIDI-effect VST3 that converts each rising CC64 (damper pedal) press into a kick drum note. It consumes CC64 and passes all other MIDI messages through at their original sample positions.

## Controls

- **Kick MIDI Note:** 0-127 (default 36)
- **Velocity:** 1-127 (default 110)
- **Trigger Duration:** 10-500 ms (default 100 ms)

The settings are saved in the DAW project. A held pedal triggers only once; releasing below CC64 value 64 and pressing again triggers another hit. Overlapping hits of the same note are held until the last hit's duration expires.

## Build on Windows

Requires CMake 3.22 or newer and a Visual Studio 2022 C++ x64 toolchain. JUCE 8.0.6 is fetched by CMake.

```powershell
cmake -S . -B build -A x64 -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target PedalKick_VST3 --parallel
```

The bundle is produced under `build/PedalKick_artefacts/Release/VST3/PedalKick.vst3`. Copy the complete `.vst3` folder to either:

- `%LOCALAPPDATA%\Programs\Common\VST3`
- `C:\Program Files\Common Files\VST3`

Restart Waveform Free, rescan plugins if needed, then place **PedalKick** before **ML Drums Free** in the MIDI signal chain. Send the sustain-pedal MIDI CC64 to PedalKick; the generated note uses the same MIDI channel as that pedal event.

## Download a Windows build

The **Build Windows VST3** GitHub Actions workflow builds and verifies the x64 bundle on Windows and uploads `PedalKick-Windows-x64-VST3.zip` as a workflow artifact. Open the latest successful workflow run in the repository's Actions tab to download it. Artifacts are retained for 30 days.
