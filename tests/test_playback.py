"""macOS: python3.12 tests/test_playback.py recording.MOV (Homebrew libde265 and ffmpeg)."""
import argparse
import os
from pathlib import Path
import resource
import subprocess
import tempfile
import time

ROOT = Path(__file__).resolve().parents[1]


def digests(source):
    result = subprocess.check_output([
        'ffmpeg', '-v', 'error', '-xerror', '-i', source, '-map', '0:v:0',
        '-fps_mode', 'passthrough', '-f', 'framemd5', '-'], text=True)
    return [line.split()[-1] for line in result.splitlines() if line.startswith('0,')]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('recording', type=Path)
    args = parser.parse_args()
    prefix = Path(os.environ.get('DE265_PREFIX', '/opt/homebrew'))
    with tempfile.TemporaryDirectory() as work:
        decoder = Path(work) / 'playback'
        stream = Path(work) / 'recording.hevc'
        subprocess.run(['c++', '-O2', '-std=c++17', '-Wno-deprecated-declarations',
                        ROOT / 'tests/hevc_playback_test.cpp', '-I', prefix / 'include',
                        '-L', prefix / 'lib', '-lde265', '-o', decoder], check=True)
        subprocess.run(['ffmpeg', '-v', 'error', '-i', args.recording, '-map', '0:v:0',
                        '-c', 'copy', '-bsf:v', 'hevc_mp4toannexb', '-f', 'hevc', stream], check=True)
        with stream.open('rb') as source:
            start = time.monotonic()
            process = subprocess.Popen([decoder], stdin=source, stdout=subprocess.PIPE, text=True)
            actual = process.stdout.read().splitlines()
            _, status, usage = os.wait4(process.pid, 0)
            process.returncode = os.waitstatus_to_exitcode(status)
            elapsed = time.monotonic() - start
            if process.returncode or not actual:
                raise RuntimeError('libde265 failed to decode the recording')
        print(f'{len(actual)} frames in {elapsed:.2f} s, {len(actual)/elapsed:.2f} fps, '
              f'peak RSS {usage.ru_maxrss / 2**20:.1f} MiB (includes MD5)')
        reference = digests(args.recording)
        if actual != reference:
            raise RuntimeError(f'Frame mismatch or count differs (FFmpeg: {len(reference)})')
        print('All frame hashes match FFmpeg.')


if __name__ == '__main__':
    main()
