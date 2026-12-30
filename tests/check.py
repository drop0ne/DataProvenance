"""Check independent implementations against the DP1 definition."""
import hashlib
import io
from pathlib import Path
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "python"))
from provenance import stamp

if not __debug__:
    sys.exit("run without Python -O")
APPS = [[ROOT / "build/stamp-c"], [ROOT / "build/stamp-cpp"],
        [sys.executable, ROOT / "python/stamp_cli.py"]]


def run(cmd, args, body=b"", code=0):
    p = subprocess.run(cmd + args, input=body, capture_output=True, timeout=30)
    if p.returncode != code or bool(p.stderr) != bool(code) or (code and p.stdout):
        raise AssertionError((args, p.returncode, p.stderr[:300]))
    return p.stdout


def expected(data, parent="-"):
    lines = data.count(b"\n") + int(bool(data) and not data.endswith(b"\n"))
    return (f"DP1\tdemo\tstage.1\t{parent}\t{len(data)}\t{lines}\t"
            f"{hashlib.sha256(data).hexdigest()}\n").encode("ascii")


class Broken:
    def read(self, n):
        raise OSError("input interrupted")


try:
    stamp(Broken(), "a", "b")
    raise AssertionError("expected read failure")
except OSError:
    pass
label = ["demo", "stage.1"]
assert stamp(io.BytesIO(b"abc"), *label).endswith(
    "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad\n")
for lang, app in zip(("C", "C++", "Python"), APPS):
    for data in (b"", b"\n", b"\r\n", b"\n\n", b"a\nb", bytes(range(256)),
                 "café🌐".encode(), b"a"*32767+b"\nB", b"\x00\xff"*16384):
        result = run(app, label, data)
        assert result == expected(data)
        parent = result.decode().strip().split("\t")[-1]
        assert run(app, label + [parent], b"child") == expected(b"child", parent)
    assert run(app, label, b"a") != run(app, label, b"b")
    for args in ([], ["id"], ["a", ""], ["a" * 65, "b"], ["a\tb", "c"],
                 ["a", "a\nb"], ["é", "x"], label + ["0" * 63],
                 label + ["F" * 64], label + ["z" * 64], label + ["-", "x"]):
        run(app, args, b"abc", 2)
    body = bytes(range(256)) * 65536
    t0 = time.perf_counter()
    row = run(app, label, body)
    elapsed = time.perf_counter() - t0
    assert row == expected(body)
    print(lang, "16 MiB checked, seconds", round(elapsed, 4))
