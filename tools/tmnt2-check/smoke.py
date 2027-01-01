"""Run with python smoke.py path/to/TMNT2-Check.exe [path/to/TMNT2.exe]."""
from hashlib import sha256
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile

REFERENCE = bytes.fromhex("22f49908bcd3b84278bea888b7285e1e0ba73a72a89764f495aceb76a42d8b6a")


def check(tool, sample):
    with tempfile.TemporaryDirectory(prefix="tmnt2-check-") as tmp:
        folder = Path(tmp) / "Игра с пробелами"
        folder.mkdir()
        checker = folder / "TMNT2-Check.exe"
        shutil.copyfile(tool, checker)
        game = folder / "TMNT2.exe"
        report = folder / "TMNT2-Check-1.1.0.txt"

        def run(expected=0):
            before = set(folder.glob("*.txt"))
            result = subprocess.run([checker, "--quiet"], cwd=tmp, timeout=10)
            assert result.returncode == expected, result.returncode
            added = set(folder.glob("*.txt")) - before
            if expected:
                assert not added
                return
            assert len(added) == 1
            text = added.pop().read_text(encoding="ascii")
            assert text.startswith("TMNT2-Check 1.1.0\n")
            assert tmp not in text and "tmntsave" not in text.lower() and "other.dat" not in text.lower()
            return text

        run(1)
        game.write_bytes(b"MZ")
        run(1)
        data = Path(sample).read_bytes()
        game.write_bytes(data)
        (folder / "tmntsave.dat").touch()
        (folder / "tmntsave-net.dat").touch()
        (folder / "other.DAT").touch()
        text = run()
        assert "Resources=TMNT.DAT missing" in text and "ResourcesSHA256=" not in text
        assert "Size={} SHA256={}".format(len(data), sha256(data).hexdigest()) in text
        if sha256(data).digest() == REFERENCE:
            assert "Build=v0.20.0 reference" in text
            for name, count, memory in ((".text", 149, 0), (".rdata", 16, 0), (".data", 9, 25)):
                assert f"{name} match={count} different=0 unavailable=0 memory-only={memory}" in text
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
        assert run() == text
        assert report.read_text() == "previous report"
        assert (folder / "TMNT2-Check-1.1.0-2.txt").exists()

        main = bytes(range(251)) * 19000
        english = b"language" * 140000
        (folder / "TMNT.DAT").write_bytes(main)
        (folder / "TMNTE.dat").write_bytes(english)
        (folder / "TMNTF.dat").write_bytes(b"fr")
        (folder / "TMNT2V06.DAT").touch()
        text = run()
        assert "Resources=partial" in text and "ResourcesSHA256=" not in text
        assert "TMNTF.DAT 2 SHA256=" + sha256(b"fr").hexdigest() in text
        assert "TMNT2V06.DAT 0" in text
        assert f"TMNTE.DAT {len(english)} SHA256=" + sha256(english).hexdigest() in text

        rest = [f"TMNT2V0{i}.DAT" for i in range(6)] + ["SeData.bin", "TrSeData.bin"]
        payload = bytearray(struct.pack("<Q", len(main)))
        for i in range(64):
            start = len(main) // 64 * i
            payload.extend(main[start:start + 65536])
        payload.extend(struct.pack("<Q", len(english)) + english[:1 << 20])
        for i, name in enumerate(rest, 1):
            (folder / name).write_bytes(b"x" * i)
            payload.extend(struct.pack("<Q", i))
        text = run()
        assert "Resources=complete" in text and "ReferenceResources=different" in text
        assert "ResourcesSHA256=" + sha256(payload).hexdigest() in text
        assert "WithReferenceExeSHA256=" + sha256(REFERENCE + payload).hexdigest() in text
        assert game.read_bytes() == data and (folder / "TMNT.DAT").read_bytes() == main
        print("OK: EXE, sections, missing/partial/complete resources, language, fingerprint, privacy, repeat")


if __name__ == "__main__":
    check(sys.argv[1], sys.argv[-1])
