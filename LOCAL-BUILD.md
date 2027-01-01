# Local development (macOS / Linux / WSL2)

Build the same native IHU 3.2 package as CI without an emulator, GitHub Actions, a push, or publication. The Python wrapper runs the desktop regression tests, checks out the same pinned SDK revision, installs the pinned build dependencies in `out/venv`, calls the existing `build.py` (including PE loader validation), and validates a new local Homebrew store.

## Mac (Apple Silicon or Intel)

Install Xcode command line tools if needed, then install Python 3.12, Git and FFmpeg via Homebrew:

```sh
xcode-select --install
brew install python@3.12 git ffmpeg
git clone https://github.com/Josje92/SensusDashcam.git
cd SensusDashcam
python3.12 local-build.py
```

If you already cloned the repository, use the existing checkout instead. The first full build requires internet access to obtain the pinned SDK and Python packages. Subsequent builds reuse them. Apple Silicon compatibility depends on the pinned Python wheels being available for your Mac; don't substitute compiler versions silently.

## Linux / Windows (WSL2)

On Ubuntu 24.04, including WSL2 on Windows:

```sh
sudo apt update
sudo apt install git python3.12 python3.12-venv build-essential ffmpeg libegl1 libgl1 libxkbcommon0 libfontconfig1 libdbus-1-3
git clone https://github.com/Josje92/SensusDashcam.git
cd SensusDashcam
python3.12 local-build.py
```

Use a checkout inside the Linux filesystem in WSL. Native Windows host testing is not configured by this wrapper.

## Iterate without publishing

```sh
python3.12 local-build.py --test-only
python3.12 local-build.py
```

The test-only command needs a C++ compiler with ASan/UBSan and FFmpeg with libx265; it generates its own synthetic video and does not download the SDK. No private recordings are uploaded. The tests verify parsing, extraction and desktop decoding of HEVC; they do not prove decoding or video display on Sensus. The current app does not bundle a software HEVC decoder.

Outputs: `out/package/SensusDashcam.exe`, `out/package/` (the complete package), and a freshly validated `out/local-store-*/` directory containing `spappstore.json` and the ZIP. A local store is not automatically accessible from the car. To install through the existing GitHub Homebrew store, publish using the existing workflow after testing; increment the app version for a new release. No local build changes the published store. Build products, SDK, dependency environment and synthetic fixtures are excluded by the existing Git ignore rules.

The wrapper uses the SDK revision in `.github/workflows/build.yml`. Update the pin in both places if intentionally changing the SDK. A full build rejects a mismatched or modified SDK checkout instead of altering it. Tests and compilation are not a substitute for stationary hardware testing on IHU 3.2.

### Real recording benchmark (Apple Silicon)

With Homebrew libde265 and FFmpeg installed, run
`python3.12 tests/test_playback.py path/to/recording.MOV` for 8-bit HEVC 4:2:0.
The single-threaded Mac decoder hashes each decoded picture in presentation
order and compares all three planes against FFmpeg. Timing includes hashing.
Set DE265_PREFIX to the library prefix if installed elsewhere.
The temporary Annex B copy requires about the size of the video in free space.

The 0.1.20 diagnostic build still uses the platform Qt player for HEVC.
Its preview holds up to twelve independent frames (2 fps for the tested
Mangoal recording) within 2 MiB. System RAM shows sampled free physical
memory, minimum free memory and largest decrease since playback started.
Other processes affect these values. If GlobalMemoryStatus is unavailable
the line is omitted. This is not a process memory measurement.
