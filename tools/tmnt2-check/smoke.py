"""Run with python smoke.py path/to/TMNT2-Check.exe [path/to/TMNT2.exe]."""
from hashlib import sha256
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile


def check(tool, sample):
    with tempfile.TemporaryDirectory(prefix="tmnt2-check-") as tmp:
        folder = Path(tmp) / "Игра с пробелами"
        folder.mkdir()
        checker = folder / "TMNT2-Check.exe"
        shutil.copyfile(tool, checker)
        game = folder / "TMNT2.exe"
        report = folder / "TMNT2-Check.txt"

        def run(expected):
            result = subprocess.run([checker, "--quiet"], cwd=tmp, timeout=10)
            assert result.returncode == expected, result.returncode

        run(1)
        game.write_bytes(b"MZ")
        run(1)
        assert not report.exists()
        data = Path(sample).read_bytes()
        game.write_bytes(data)
        (folder / "TMNT.DAT").write_bytes(b"abc")
        (folder / "TMNTE.dat").touch()
        (folder / "tmntsave.dat").touch()
        (folder / "tmntsave-net.dat").touch()
        (folder / "other.DAT").touch()
        run(0)
        text = report.read_text(encoding="ascii")
        assert "Size={} SHA256={}".format(len(data), sha256(data).hexdigest()) in text
        assert text.split("TMNT*.DAT (bytes)\n")[1] == "TMNT.DAT 3\nTMNTE.dat 0\n"
        assert tmp not in text and "tmntsave" not in text.lower()
        pe, = struct.unpack_from("<I", data, 60)
        count, optional = struct.unpack_from("<H12xH", data, pe + 6)
        for i in range(count):
            offset = pe + 24 + optional + i * 40
            name, _, rva, size, pos = struct.unpack_from("<8sIIII", data, offset)
            name = name.rstrip(b"\0")
            if name in (b".text", b".rdata", b".data"):
                prefix = "{} RVA={:#x} ".format(name.decode(), rva)
                line = next(s for s in text.splitlines() if s.startswith(prefix))
                assert f" Size={size} " in line and line.endswith(sha256(data[pos:pos + size]).hexdigest())
        report.write_text("previous report", encoding="ascii")
        run(0)
        assert report.read_text() == "previous report"
        assert (folder / "TMNT2-Check-2.txt").read_text(encoding="ascii") == text
        assert game.read_bytes() == data
        assert (folder / "TMNT.DAT").read_bytes() == b"abc"
        print(text)
        print("OK: missing, truncated, hashes, DAT list, repeat, original bytes")


if __name__ == "__main__":
    check(sys.argv[1], sys.argv[-1])
