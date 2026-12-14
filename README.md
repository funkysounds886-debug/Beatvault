# FUNKYSOUNDSS Producer Studio

A free, offline-first Windows desktop MIDI sketchpad for Afrobeats, Amapiano, Trap, Dancehall and Gospel Trap. It exports standard multi-track `.mid` files for FL Studio.

## Features
- Choose style, key, scale, BPM and 1–16 bars.
- Generate chord, melody, bass and drum MIDI tracks.
- Export a standard MIDI Type 1 file; no account, API key or internet connection is needed at runtime.
- Windows `.exe` build is automated by GitHub Actions.

## Run from source (Windows)
1. Install Python 3.11 or newer from https://www.python.org/downloads/windows/ (enable **Add Python to PATH**).
2. Download this repository as a ZIP and extract it.
3. Double-click `run_windows.bat`.

## Build the Windows executable
Push to GitHub. Open **Actions**, select **Build Windows EXE**, and run the workflow (or push a commit). Download `FUNKYSOUNDSS-Producer-Studio-Windows` from the completed workflow's Artifacts section. Extract the ZIP and run `FUNKYSOUNDSS-Producer-Studio.exe`.

The app uses Python's standard library at runtime. The packaged executable is unsigned, so Windows SmartScreen may show an unknown-publisher warning. Only run builds downloaded from this repository's Actions page; do not disable antivirus or SmartScreen globally.

## MVP limitations
This is a pattern-based MIDI idea generator, not an audio workstation or AI music generator. It creates editable MIDI notes, not instrument sounds. Load your own instruments in FL Studio. Generated patterns are starting points; review and edit them before release.

## License
MIT. See [LICENSE](LICENSE).
