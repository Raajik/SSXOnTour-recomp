"""Snapshot the game's .data section and the screen at set times of a headless run.

    python3 tools/snap_data.py <out dir> "<RECOMP_PAD_SCRIPT>" 57,80,102 [run seconds] [NAME=value ...]

Runs build-linux/ssxot_recomp (BIN=... for another) headless as a child of this
script, which lets it read the game's memory (/proc/<pid>/mem; with Yama
ptrace_scope 1 only a parent may). At each time it writes <out>/tNNN.N.data
(.data from the XBE header, read at guest base 0x100000000000 + VA) and asks
for a screenshot <out>/tNNN.N.bmp. Label the snapshots by their screenshots,
then compare words across states, e.g. which are 0 in every menu snapshot and
1 in every race snapshot. Found the event flag and the overlay stack
(docs/BRINGUP.md, Widescreen).
"""
import os
import struct
import subprocess
import sys
import time

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GUEST_BASE = 0x100000000000


def data_section(xbe_path):
    d = open(xbe_path, "rb").read()
    if d[:4] != b"XBEH":
        sys.exit(f"{xbe_path}: not an XBE")
    base, = struct.unpack_from("<I", d, 0x104)
    count, hdrs = struct.unpack_from("<II", d, 0x11C)
    for k in range(count):
        _, va, vsize, _, _, name_va = struct.unpack_from("<6I", d, hdrs - base + k * 56)
        name = d[name_va - base:d.index(b"\0", name_va - base)]
        if name == b".data":
            return va, vsize
    sys.exit(f"{xbe_path}: no .data section")


def main():
    if len(sys.argv) < 4:
        sys.exit(__doc__)
    out, pad = sys.argv[1], sys.argv[2]
    try:
        times = sorted(float(t) for t in sys.argv[3].split(","))
        total = float(sys.argv[4]) if len(sys.argv) > 4 else times[-1] + 4
    except ValueError:
        sys.exit("times and run seconds are numbers, e.g. 57,80,102 120")
    extra = sys.argv[5:]
    if any("=" not in kv for kv in extra):
        sys.exit("extra settings are NAME=value")
    game_dir = os.environ.get("RECOMP_GAME_DIR", os.path.join(REPO, "game"))
    va, size = data_section(os.path.join(game_dir, "default.xbe"))
    exe = os.environ.get("BIN", os.path.join(REPO, "build-linux", "ssxot_recomp"))
    if not os.access(exe, os.X_OK):
        sys.exit(f"{exe}: not found (BIN=... for another build)")

    os.makedirs(out, exist_ok=True)
    trig = os.path.join(out, "snap.trigger")
    env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy", RECOMP_NO_HOST_PAD="1",
               RECOMP_PAD_SCRIPT=pad, RECOMP_SNAP_TRIGGER=trig, RECOMP_SAVE_DIR=os.path.join(out, "save"))
    env.update(kv.split("=", 1) for kv in extra)
    with open(os.path.join(out, "stderr.txt"), "wb") as err:
        game = subprocess.Popen([exe], cwd=REPO, env=env, stdout=subprocess.DEVNULL, stderr=err)
        t0 = time.monotonic()
        try:
            for t in times:
                time.sleep(max(0.0, t0 + t - time.monotonic()))
                if game.poll() is not None:
                    sys.exit(f"the game exited ({game.returncode}) before {t} s; see {out}/stderr.txt")
                tag = os.path.join(out, "t%05.1f" % t)
                with open(f"/proc/{game.pid}/mem", "rb") as mem:
                    mem.seek(GUEST_BASE + va)
                    data = mem.read(size)
                with open(tag + ".data", "wb") as f:
                    f.write(data)
                with open(trig, "w") as f:
                    f.write(tag + ".bmp")
                print(tag + ".data", flush=True)
            time.sleep(max(0.0, t0 + total - time.monotonic()))
        finally:
            game.kill()
            game.wait()


if __name__ == "__main__":
    main()
