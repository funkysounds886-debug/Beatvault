# FUNKYSOUNDSS MELODY GEN (VST3 prototype)

A JUCE-based VST3 MIDI idea generator for FL Studio.

## Planned / prototype capabilities
- Audio pass-through effect with input analysis for a suggested pitch class.
- Manual root-note selection and scale selection.
- Host BPM display and optional host-tempo sync for MIDI export.
- Afrobeats, Amapiano, Trap, Dancehall and Gospel Trap pattern choices.
- MIDI export and an external file drag operation intended for the FL Studio Playlist.

## Build on Windows
Install Visual Studio 2022 Community with **Desktop development with C++**, CMake, and Git. From this folder:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
```

JUCE is fetched from its public Git repository by CMake. The VST3 bundle is produced under `build/FUNKYSOUNDSS_Melody_Gen_artefacts/Release/VST3`.

## Important prototype limitations
Audio key estimation is a lightweight chroma/profile estimate, not a guaranteed key detector. It needs the loop audio routed through this effect. The first MIDI generator is a simple four-bar note sketch; genre-specific rhythm and scale-aware chord/bass/drum tracks are iterative work. FL Studio may require enabling MIDI output for a plugin in its wrapper, and host drag-and-drop behavior must be verified in FL Studio on Windows.

This prototype does not include commercial samples or instruments.
