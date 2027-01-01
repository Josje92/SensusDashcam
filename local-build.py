#!/usr/bin/env python3
"""Build and validate Sensus Dashcam locally, without pushing or publishing."""
import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import venv

ROOT = Path(__file__).resolve().parent
OUT = ROOT / "out"
SDK = ROOT / ".sdk"
SDK_URL = "https://github.com/Josje92/SensusCarPlay-Source.git"
# Same immutable SDK revision as .github/workflows/build.yml.
SDK_REV = "adbe84c82d45694fbfa22b02b0e66c86562370c9"


def run(*args, **kwargs):
    print("+", subprocess.list2cmdline([str(a) for a in args]), flush=True)
    subprocess.run([str(a) for a in args], cwd=ROOT, check=True, **kwargs)


def require(name):
    if not shutil.which(name):
        raise SystemExit(f"Missing {name}. See LOCAL-BUILD.md.")


def git_value(*args):
    return subprocess.check_output(
        ["git", "-C", str(SDK), *args], text=True
    ).strip()


def prepare_sdk():
    require("git")
    if not SDK.exists():
        run("git", "clone", "--no-checkout", SDK_URL, SDK)
        run("git", "-C", SDK, "checkout", "--detach", SDK_REV)
    if not (SDK / ".git").exists():
        raise SystemExit(f"{SDK} exists but is not an SDK Git checkout.")
    if git_value("rev-parse", "HEAD") != SDK_REV:
        raise SystemExit(f"SDK version mismatch. Expected {SDK_REV}. "
                         "Move the existing .sdk aside and rerun.")
    if git_value("status", "--porcelain", "--untracked-files=no"):
        raise SystemExit("SDK has tracked changes; use an unmodified pinned checkout.")


def host_tests():
    compiler = os.environ.get("CXX", "c++")
    require(compiler)
    require("ffmpeg")
    flags = ["-std=c++17", "-fsanitize=address,undefined"]
    env = dict(os.environ, ASAN_OPTIONS="detect_leaks=0")
    with tempfile.TemporaryDirectory(prefix="dashcam-tests-", dir=OUT) as work:
        work = Path(work)
        protocol = work / "protocol-test"
        ts = work / "hevc-ts-test"
        clip = work / "hevc-clip-test"
        fixture = work / "fixture.ts"
        frame = work / "keyframe.hevc"
        mp4 = work / "preview.mp4"
        run(compiler, *flags, "-Wall", "-Wextra", "tests/protocol_test.cpp", "-o", protocol)
        run(protocol, env=env)
        run(compiler, *flags, "tests/hevc_ts_test.cpp", "-o", ts)
        run("ffmpeg", "-hide_banner", "-loglevel", "error", "-f", "lavfi",
            "-i", "testsrc2=size=320x180:rate=4", "-t", "1",
            "-c:v", "libx265", "-pix_fmt", "yuv420p", "-x265-params",
            "pools=1:frame-threads=1:keyint=2:min-keyint=2:repeat-headers=1:log-level=error",
            "-an", "-f", "mpegts", fixture)
        with frame.open("wb") as f:
            run(ts, fixture, stdout=f, env=env)
        run("ffmpeg", "-hide_banner", "-loglevel", "error", "-xerror",
            "-i", frame, "-frames:v", "1", "-f", "null", "-")
        if os.environ.get("TEST_LIBDE265") == "1":
            decoder = work / "decode"
            prefix = Path(os.environ.get("DE265_PREFIX", "/opt/homebrew"))
            run(compiler, *flags, "tests/hevc_decode_test.cpp", "-I", prefix / "include",
                "-L", prefix / "lib", "-lde265", "-o", decoder)
            reference = subprocess.check_output([
                "ffmpeg", "-v", "error", "-xerror", "-i", frame,
                "-frames:v", "1", "-pix_fmt", "yuv420p", "-f", "rawvideo", "-"])
            decoded = subprocess.check_output([decoder], input=frame.read_bytes(), env=env)
            if len(decoded) != 320 * 180 * 3 // 2 or decoded != reference:
                raise RuntimeError("libde265 output differs from FFmpeg")
            print("libde265: all YUV samples match FFmpeg")
        run(compiler, *flags, "tests/hevc_clip_test.cpp", "src/hevc_clip.cpp", "-o", clip)
        with mp4.open("wb") as f:
            run(clip, fixture, stdout=f, env=env)
        run("ffmpeg", "-hide_banner", "-loglevel", "error", "-xerror",
            "-i", mp4, "-f", "null", "-")
    run(sys.executable, "-m", "py_compile", "tools/camera_probe.py", "build.py")
    print("Host regression tests passed (not an IHU playback test).")


def build():
    if sys.version_info[:2] != (3, 12):
        raise SystemExit("Run with Python 3.12, matching GitHub Actions.")
    prepare_sdk()
    envdir = OUT / "venv"
    python = envdir / "bin" / "python"
    if not python.is_file():
        venv.EnvBuilder(with_pip=True).create(envdir)
    # pip will reuse packages already installed at their pinned versions.
    run(python, "-m", "pip", "--disable-pip-version-check", "install", "-r", "requirements.txt")
    env = dict(os.environ, SENSUS_SDK=str(SDK), QT_QPA_PLATFORM="offscreen")
    run(python, "build.py", env=env)
    store = Path(tempfile.mkdtemp(prefix="local-store-", dir=OUT))
    run(python, "repo-tool.py", "init", store, "--name", "Sensus Dashcam (local)")
    run(python, "repo-tool.py", "add", store, OUT / "package", "--ihu", "3.2")
    index = store / "spappstore.json"
    data = json.loads(index.read_text(encoding="utf-8"))
    data["discoverable"] = False
    index.write_text(json.dumps(data, indent=2) + "\n", encoding="utf-8")
    run(python, "repo-tool.py", "check", store)
    print(f"\nNative executable: {OUT / 'package' / 'SensusDashcam.exe'}")
    print(f"Validated local Homebrew store: {store}")
    print("No changes were pushed or published.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--test-only", action="store_true", help="Run desktop tests only; no SDK or Python dependencies.")
    args = parser.parse_args()
    if sys.platform not in ("darwin", "linux"):
        parser.error("Use macOS or Linux (including WSL2 on Windows).")
    OUT.mkdir(exist_ok=True)
    host_tests()
    if not args.test_only:
        build()


if __name__ == "__main__":
    main()
