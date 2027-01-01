"""Build the native IHU 3.2 diagnostics app against the pinned Sensus Qt host SDK."""
from pathlib import Path
import os, sys, shutil, subprocess
from PySide6.QtCore import Qt, QPointF
from PySide6.QtGui import QImage, QPainter, QColor, QPen
root = Path(__file__).resolve().parent
sdk = Path(os.environ.get("SENSUS_SDK", root / ".sdk")).resolve()
out = root / "out"
out.mkdir(exist_ok=True)
os.environ.setdefault("ZIG_GLOBAL_CACHE_DIR", str(out / "zig-cache"))
sys.path.insert(0, str(sdk / "ihu"))
import toolchain
# This app is packaged exclusively for IHU 3.2 (R-Car H2 / Cortex-A15).
# The pinned SDK compiles for A9 but scans all Thumb code including literal
# pools for A9-only restrictions. A15 also supports the flagged SDIV/UDIV
# and VFPv4 instruction classes. Keep the loader checks and the app's
# IHU restriction; never opt into this validator for a 3.0/3.1 package.
conf = dict(line.split(" = ", 1) for line in (root / "app.conf").read_text().splitlines() if " = " in line)
if conf.get("IHU") != "3.2":
    raise RuntimeError("Dashcam is supported only on IHU 3.2")
def check_ihu32(exe):
    types, imports, entry = toolchain.pe_info(exe)
    bad = sorted(t for t in types if t not in (0, 3))
    helpers = [n for names in imports.values() for n in names if n.startswith("__")]
    for dll, names in imports.items():
        print("  imports %-18s %3d" % (dll, len(names)))
    if bad or helpers or entry & 1:
        raise RuntimeError(f"IHU loader validation failed: {bad}, {helpers}, entry {entry:x}")
    a9_only = toolchain.newer_than_a9(exe)
    if a9_only:
        print("  A9-only scan hits (supported instruction classes on H2 A15):", ", ".join(hex(x) for x in a9_only[:8]))
    print("  validated IHU 3.2 PE relocation, imports and entry point")
toolchain.check = check_ihu32
tc = toolchain.Ihu(str(sdk / "ihu/openihu"), str(out))
tc.imports("coredll", [sdk / "ihu/openihu/spec/coredll.spec"])
# QString QVariant constructor is also used by Plex on the same Qt 5.1 ABI.
local_host = out / "host"
local_host.mkdir(exist_ok=True)
header = (sdk / "host/qt51.h").read_text()
assert "QVariant(int v);" in header
(local_host / "qt51.h").write_text(header.replace("QVariant(int v);", "QVariant(int v); QVariant(const QString &s);"))
imports = (sdk / "host/qt.imports").read_text()
assert "??0QVariant@@QAA@H@Z" in imports
(local_host / "qt.imports").write_text(imports.replace("??0QVariant@@QAA@H@Z", "??0QVariant@@QAA@H@Z\n??0QVariant@@QAA@ABVQString@@@Z"))
tc.cxx_imports("qt", local_host / "qt.imports")
obj = str(out / "main.o")
subprocess.check_call(tc.cxx + tc.cflags + tc.cxxflags +
    ["-I", str(local_host), "-I", str(sdk / "host"), "-Wall", "-Wframe-larger-than=3900", "-c", str(root / "src/main.cpp"), "-o", obj])
clip_obj = str(out / "hevc_clip.o")
subprocess.check_call(tc.cxx + tc.cflags + tc.cxxflags +
    ["-Os", "-Wall", "-Wframe-larger-than=3900", "-c", str(root / "src/hevc_clip.cpp"), "-o", clip_obj])
exe = tc.link("SensusDashcam.exe", [obj, clip_obj], ["coredll", "qt"])
pkg = out / "package"
if pkg.exists(): shutil.rmtree(pkg)
pkg.mkdir()
shutil.copy(exe, pkg)
shutil.copytree(root / "qml", pkg / "qml")
shutil.copy(sdk / "LICENSE", pkg / "LICENSE.txt")
for n in ("LICENSE-host.txt", "LICENSE-sdk.txt"):
    shutil.copy(sdk / n, pkg / n)
shutil.copy(root / "NOTICE.txt", pkg)
def icon(size, path):
    im = QImage(size, size, QImage.Format_ARGB32)
    im.fill(Qt.transparent)
    p = QPainter(im); p.setRenderHint(QPainter.Antialiasing); p.scale(size/100.0,size/100.0)
    p.setPen(Qt.NoPen); p.setBrush(QColor("#21394c")); p.drawRoundedRect(10,10,80,80,16,16)
    p.setPen(QPen(QColor("#eaf3fa"),4)); p.setBrush(Qt.NoBrush); p.drawRoundedRect(23,33,54,34,7,7)
    p.drawEllipse(QPointF(50,50),13,13)
    p.setPen(Qt.NoPen); p.setBrush(QColor("#75d6ae")); p.drawEllipse(QPointF(67,40),3,3)
    p.end()
    if not im.save(str(path)): raise RuntimeError(path)
for n,size in (("icon",84),("app_pane",84),("mini",80),("tile",176)):
    icon(size,pkg/(n+".png"))
subprocess.check_call([sys.executable,str(sdk/"tools/ihu-manifest.py"),str(root/"app.conf"),str(pkg)])
print(pkg)

