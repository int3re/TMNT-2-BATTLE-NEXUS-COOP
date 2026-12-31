"""Run Battle Nexus PC stage/rejoin checks on isolated local instances (Windows)."""

import argparse
import concurrent.futures
import hashlib
import json
import os
import re
import shutil
import socket
import subprocess
import sys
import threading
import time
import uuid
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]
GAME_HASH = "22f49908bcd3b84278bea888b7285e1e0ba73a72a89764f495aceb76a42d8b6a"
# Table order, not story order. ID 4 is Home (a menu).
AREAS = [
    "0-1",
    "0-2",
    "home",
    "1-1",
    "1-2",
    "1-3",
    "2-1",
    "2-2",
    "2-3",
    "3-1",
    "3-2",
    "3-3",
    "4-1",
    "4-2",
    "4-3",
    "4-4",
    "4-5",
    "4-6",
    "4-7",
    "4-8",
    "4-9",
    "5-1",
    "5-4",
    "5-5",
    "5-2",
    "5-3",
    "5-6",
    "5-7",
    "5-8",
    "6-1",
    "6-4",
    "6-5",
    "6-2",
    "6-3",
    "6-6",
    "6-7",
    "6-8",
    "7-1",
    "7-2",
    "8-1",
    "8-2",
    "9-1",
    "9-2",
    "9-3",
    "10-1",
    "10-2",
    "10-3",
    "11-1",
    "11-2",
    "11-3",
    "11-4",
    "11-5",
    "11-6",
    "11-7",
]
DOUBLE = {2, 4, 15, 17, 18, 27, 41, 44, 48, 49, 50, 51, 54}
ASSETS = re.compile(
    r"TMNT(E|2V\d+)?\.DAT|VOICE\d+\.BIN|WaveData\.bin|TrSeData\.bin|strbgm\.vas|SeData\.bin", re.IGNORECASE
)
ERROR = re.compile(r"ERROR (?!net: DESYNC )|failed while quitting|did not finish quitting|did not quit within")
OUTPUT_LOCK = threading.Lock()


def report(*args):
    with OUTPUT_LOCK:
        print(*args, flush=True)


def stages():
    result = {}
    sid = 0
    for area, name in enumerate(AREAS, 1):
        for index in range(2 if area in DOUBLE else 1):
            sid += 1
            if name != "home":
                result[sid] = (name, area, index)
    for tournament in range(4):
        for index in range(10):
            sid += 1
            result[sid] = (f"T{tournament + 1}", 121 + tournament, index)
    assert sid == 107
    return result


def text(path):
    try:
        return path.read_text(encoding="utf-8", errors="replace")
    except (FileNotFoundError, PermissionError):
        return ""


def first_difference(a, b):
    return next((i for i, (x, y) in enumerate(zip(a, b), 1) if x != y), None)


def settings(i, slot, area, part, opt):
    keys = ["120:RETURN:3, 340:RETURN:3", "120:RETURN:3, 300:RETURN:3, 500:RIGHT:3"][i]
    keys += (
        ", 700:RETURN:3, 760:RETURN:3, 820:RETURN:3, 940:RETURN:3, 1150:RETURN:3, 1250:RETURN:3, 1800:RETURN:3"
    )
    keys += [
        ", 1900:W:180, 2110:D:160, 2320:W:220, 2560:A:180, 2820:W:165, 3100:D:280, 3500:W:230",
        ", 1900:D:195, 2110:W:230, 2380:A:170, 2610:W:250, 2900:D:130, 3120:W:175, 3400:A:220",
    ][i]
    for f in range(1920 + 31 * i, max(opt.fault + 2000, 4800), 121):
        keys += f", {f}:F:4, {f + 18}:G:4, {f + 55}:R:5, {f + 93}:SPACE:4"
    return f"""[audio]
music = 0
effects = 0
voices = 0
[video]
mode = windowed
window_size = {["640x480", "688x387"][i]}
aspect = auto
camera_zoom = {[1.0, 2.50][i]}
fov = {[1.0, 1.2][i]}
background = run
intro = skip
vsync = 0
antialiasing = 0
sharpen = 0
colors = 0
fps_limit = {opt.fps}
[log]
level = debug
exceptions = 1
[mod]
settings = 3
language = {["ru", "en"][i]}
[debug]
no_activate = 1
offscreen = 1
multi_instance = 1
autoquit = {opt.timeout}
sweep_test = 1
area_test = {area}
area_test_index = {part}
replay_draws = {int(opt.render)}
frame_script = {keys}
rng_mutant_frame = {opt.fault * i}
drop_input_frame = {opt.drop_input * i}
virtual_pads = 1
script = 40:PAD1.A:0.25
[net]
steam_invites = 1
transport = mock
name = test{i}
mock_slot = {slot + i}
mock_latency_ms = {opt.latency}
mock_send_rate = 245760
mock_dir = ..\\network
mode = {["host", "join"][i]}
port = {26980 + slot}
input_delay = {opt.delay}
auto_start = 2
join = steam
player_id = {10 + i}
"""


def save_record(folder):
    """Return the shared progress after the file header and local options."""
    file = folder / "tmntsave-net.dat"
    if not file.exists():
        return None
    try:
        data = file.read_bytes()
    except PermissionError:
        return None
    if len(data) != 0x584 or int.from_bytes(data[:4], "little") != 3:
        return None
    if int.from_bytes(data[4:8], "little") != len(data) or data[8] != sum(data[12:]) % 256:
        return None
    return data[12 + 0x114 :]


def inspect(root, sid, fault, drop_input=0, quit_on_save=False):
    h, c = root / "p0", root / "p1"
    runs = [(h, ""), (c, "-previous"), (c, "")]
    logs = [text(p / f"tmnt2net{suffix}.log") for p, suffix in runs]
    host, original, replay = logs
    frames = [
        [line for line in text(p / f"tmnt2net{suffix}-sim.log").splitlines() if line[:1].isdigit()]
        for p, suffix in runs
    ]
    before = first_difference(frames[0], frames[1][:fault])
    after = first_difference(frames[0], frames[2])
    count = min(len(frames[0]), len(frames[2]))
    drift = [int(f) for f in re.findall(r"net: DESYNC at frame (\d+)", host)]
    catch = re.search(r"caught up: in from frame (\d+)", host)
    joined = int(catch[1]) if catch else 0
    progress = max(map(int, re.findall(r"net: replay (\d+)%", replay)), default=0)
    name, area, index = stages()[sid]
    pattern = rf"sweep: area {area} index {index} stage {sid} players 3 frame (\d+)"
    samples = [set(map(int, re.findall(pattern, log))) for log in logs]
    live = [f for f in samples[0] & samples[1] if f <= fault]
    returned = [f for f in samples[0] & samples[2] if joined and f >= joined]
    checks = {
        "engine": not any(ERROR.search(log) for log in logs),
        "desync": drift == [fault]
        and f"extra RpRandom at frame {fault}" in original
        and before is None
        and after is None,
        "stage": len(live) >= 5
        and max(live, default=0) >= fault - 30
        and all("health: P2 starts" in log or "network ride uses the shared stage view" in log for log in logs),
        "restart": "the game restarts joined to" in original
        and progress >= 90
        and "net: caught up at frame" in replay,
        "rejoin": joined > fault and count >= joined + 150 and len(returned) >= 4,
        "frames": len(frames[1]) >= fault
        and all(lines and all(line.startswith(f"{n} ") for n, line in enumerate(lines, 1)) for lines in frames),
        "muted": all(
            "music 0, effects 0, voices 0" in log and "offscreen, window moved" in log for log in logs
        ),
        "shutdown": all("shutdown: stage and root sequence released" in log for log in logs)
        and all(re.search(r"^WIDTH=", text(p / "TMNT2.ini"), re.MULTILINE) for p in (h, c)),
    }
    if drop_input:
        retries = re.findall(r"net: resending older input (\d+)\.\.(\d+)", original)
        checks["retransmit"] = "sweep: dropping input packet" in original and any(
            int(first) <= drop_input <= int(last) for first, last in retries
        )
    if quit_on_save:
        # The round ended during replay. Test the result screen separately
        # from a normal run that must rejoin while both players are fighting.
        record = save_record(h)
        checks["save"] = bool(record) and record == save_record(c)
        checks["rejoin"] = joined > fault and count >= joined
        checks["shutdown"] = (
            "shutdown: stage and root sequence released" in original
            and any("shutdown: released the save result" in log for log in (host, replay))
            and all("quit requested (window closed)" in log for log in (host, replay))
            and all(re.search(r"^WIDTH=", text(p / "TMNT2.ini"), re.MULTILINE) for p in (h, c))
        )
    return {
        "id": sid,
        "area": name,
        "part": index + 1,
        "errors": [k for k, v in checks.items() if not v],
        "live": len(live),
        "returned": len(returned),
        "frames": count,
        "desync": drift,
        "before": before,
        "after": after,
        "rejoin": joined,
        "progress": progress,
    }


def run(root, sid, slot, opt):
    _, area, part = stages()[sid]
    host, client = [root / f"p{i}" for i in range(2)]
    for i, path in enumerate([host, client]):
        path.mkdir(parents=True)
        for f in opt.game.iterdir():
            if f.is_file() and ASSETS.fullmatch(f.name):
                os.link(f, path / f.name)
        for f in [opt.game / "TMNT2.exe", opt.dist / "winmm.dll", opt.dist / "tmnt2net.asi"]:
            shutil.copyfile(f, path / f.name)
        (path / "tmnt2net.ini").write_text(settings(i, slot, area, part, opt), encoding="utf-16")
    start = time.monotonic()
    info = subprocess.STARTUPINFO()
    info.dwFlags |= subprocess.STARTF_USESHOWWINDOW
    info.wShowWindow = 0
    flags = subprocess.BELOW_NORMAL_PRIORITY_CLASS
    processes = []
    try:
        for folder in (host, client):
            processes.append(
                subprocess.Popen([str(folder / "TMNT2.exe")], cwd=folder, startupinfo=info, creationflags=flags)
            )
            time.sleep(0.4)
        server = processes[0]
        while server.poll() is None and time.monotonic() - start < opt.timeout - 3:
            log = text(host / "tmnt2net.log")
            joined = re.search(r"caught up: in from frame (\d+)", log)
            if opt.quit_on_save:
                if joined and save_record(host) and save_record(client):
                    break
            elif joined and int(re.findall(r"\[f=(\d+)\]", log)[-1]) > int(joined[1]) + 260:
                break
            if log.count("net: DESYNC at frame") > 1:
                break
            # A client can still rejoin after an error on shutdown. Let the
            # new process finish the test and report both outcomes.
            if ERROR.search(log):
                break
            time.sleep(0.03 if opt.quit_on_save and joined else 0.25)
    finally:
        for path in (client, host):
            (path / "tmnt2net-test.stop").touch()
        for proc in processes:
            proc.wait(timeout=opt.timeout + 20)
        # Rejoining creates a child with a different PID. Its last log line
        # can appear well after its parent exits.
        until = time.monotonic() + 16
        while time.monotonic() < until:
            last = text(client / "tmnt2net.log")
            if "video: TMNT2.ini keeps" in last and "restarts joined to" not in last:
                break
            time.sleep(0.2)
    result = inspect(root, sid, opt.fault, opt.drop_input, opt.quit_on_save)
    if any(proc.returncode for proc in processes):
        result["errors"].append("exit")
    result.update(seconds=round(time.monotonic() - start, 1), slot=slot)
    (root / "result.json").write_text(json.dumps(result, indent=2))
    report("FAIL" if result["errors"] else "PASS", json.dumps(result))
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("game", type=Path)
    parser.add_argument("--dist", type=Path, default=REPO / "build/dist/Release")
    parser.add_argument("--jobs", type=int, choices=range(1, 5), default=1)
    parser.add_argument("--ids", type=int, nargs="+", choices=stages())
    parser.add_argument("--fps", type=int, default=280)
    parser.add_argument("--fault", type=int, help="Override the desync frame for every selected stage")
    parser.add_argument("--timeout", type=int, default=110)
    parser.add_argument("--latency", type=int, default=4)
    parser.add_argument("--delay", type=int, choices=range(1, 16), default=7)
    parser.add_argument(
        "--drop-input", type=int, default=0, help="Drop normal input packets containing this frame"
    )
    parser.add_argument("--render", action="store_true")
    parser.add_argument(
        "--quit-on-save", action="store_true", help="Check exit during the tournament save result"
    )
    opt = parser.parse_args()
    if opt.quit_on_save and opt.ids != [90]:
        parser.error("Use --ids 90 for the tournament save test.")
    if opt.fps <= 0 or not 0 <= opt.latency <= 2000:
        parser.error("Use a positive frame rate and one-way latency from 0 to 2000 ms.")
    ids = list(dict.fromkeys(opt.ids or stages()))
    # The third round of the third tournament can end before a normal
    # restart finishes. The separate save test intentionally reaches that screen.
    faults = {sid: (1560 if sid == 90 and not opt.quit_on_save else 2490) for sid in ids}
    if opt.fault is not None:
        faults = dict.fromkeys(ids, opt.fault)
    if opt.drop_input and not (opt.delay >= 8 and opt.delay < opt.drop_input < min(faults.values()) - 30):
        parser.error("Use a delay of at least 8 and drop input after this delay, well before the desync.")
    if sys.platform != "win32" or any(f % 30 or f <= 0 for f in faults.values()) or opt.timeout < 30:
        parser.error("Use Windows, a positive fault frame divisible by 30 and at least 30 seconds per test.")
    if hashlib.sha256((opt.game / "TMNT2.exe").read_bytes()).hexdigest() != GAME_HASH:
        parser.error("Unsupported TMNT2.exe")
    if not (opt.game / "TMNT.DAT").exists():
        parser.error("Game data missing")
    root = REPO / "build" / ("stages-" + uuid.uuid4().hex[:12])
    root.mkdir(parents=True)
    report(root)
    (root / "config.json").write_text(json.dumps(vars(opt), default=str, indent=2))

    def worker(slot, cases):
        failed = 0
        for index, sid in enumerate(cases):
            deadline = time.monotonic() + opt.timeout + 20
            while True:
                if (root / "pause").exists() or time.monotonic() > deadline:
                    report(f"Skipped stages on slot {slot}: {cases[index:]}")
                    return failed + len(cases) - index
                try:
                    with socket.socket(type=socket.SOCK_DGRAM) as a, socket.socket(type=socket.SOCK_DGRAM) as b:
                        a.bind(("127.0.0.1", 47900 + slot))
                        b.bind(("127.0.0.1", 47901 + slot))
                    break
                except OSError:
                    time.sleep(2)
            report(f"START {sid} {stages()[sid]} slot {slot}")
            opts = argparse.Namespace(**vars(opt))
            opts.fault = faults[sid]
            data = run(root / f"{sid:03d}", sid, slot, opts)
            failed += bool(data["errors"])
        return failed

    with concurrent.futures.ThreadPoolExecutor(opt.jobs) as pool:
        futures = [pool.submit(worker, 2 * i + 1, ids[i :: opt.jobs]) for i in range(opt.jobs)]
        failures = sum(job.result() for job in futures)
    report("Failed:", failures)
    return int(bool(failures))


if __name__ == "__main__":
    sys.exit(main())
