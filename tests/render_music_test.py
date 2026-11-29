"""The original soundtrack's render (tools/music/render_music.py): every song of
the player's game a 16-bit stereo 44.1 kHz WAV, not silent, and as long as the
song is. A song's length is read from the player's own .MUS file: the time of
its last note, counted as an SMF player counts it (its division, its tempo
events). The render runs on past it by the instruments' release and the fade,
and the sequencer's tempo is a whole number of beats a minute, so the file must
be from 2% short of the last note to 2% and five seconds past it. Needs the
player's files (REVENGE_GAME); skipped (77) without them. Nothing is kept: the
files are under --work."""
import argparse, array, math, os, shutil, struct, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOOL = os.path.join(os.path.dirname(HERE), "tools", "music", "render_music.py")
RATE = 44100
SKIP = 77


def vlq(b, i):
    q = 0
    while True:
        c = b[i]
        i += 1
        q = (q << 7) | (c & 0x7F)
        if not c & 0x80:
            return q, i


def last_note(path):
    """Seconds to the track's last channel message (a one-track SMF, as the game's are)."""
    with open(path, "rb") as f:
        b = f.read()
    if b[:4] != b"MThd":
        raise ValueError(path + ": not an SMF")
    division = struct.unpack(">H", b[12:14])[0]
    i = 8 + struct.unpack(">I", b[4:8])[0] + 8
    tempo, secs, last, running = 500000, 0.0, 0.0, 0
    while i < len(b):
        delta, i = vlq(b, i)
        secs += delta * tempo / division / 1e6
        status = b[i]
        if status < 0x80:
            status = running
        else:
            i += 1
        if status == 0xFF:
            kind = b[i]
            n, i = vlq(b, i + 1)
            if kind == 0x2F:
                break
            if kind == 0x51:
                tempo = (b[i] << 16) | (b[i + 1] << 8) | b[i + 2]
            i += n
        elif status in (0xF0, 0xF7):
            n, i = vlq(b, i)
            i += n
        elif status >= 0xF8 or status == 0xF6:
            pass  # real-time and tune request: the status byte alone
        elif status >= 0xF1:
            i += 2 if status == 0xF2 else 1
        else:
            running = status
            i += 1 if (status & 0xF0) in (0xC0, 0xD0) else 2
            last = secs
    return last


def wav(path):
    """(channels, rate, bits, seconds, rms) of a PCM WAV as render_music.py writes it."""
    with open(path, "rb") as f:
        d = f.read()
    if d[:4] != b"RIFF" or d[8:16] != b"WAVEfmt " or d[36:40] != b"data":
        raise ValueError(path + ": not a plain PCM WAV")
    fmt, channels, rate, _, _, bits = struct.unpack("<HHIIHH", d[20:36])
    if fmt != 1 or bits != 16:
        raise ValueError("%s: format %d, %d bits" % (path, fmt, bits))
    a = array.array("h")
    a.frombytes(d[44:44 + struct.unpack("<I", d[40:44])[0]])
    if sys.byteorder != "little":
        a.byteswap()
    step = a[::101]
    rms = math.sqrt(sum(v * v for v in step) / max(1, len(step))) / 32768
    return channels, rate, bits, len(a) / channels / rate, rms


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--jukebox", required=True)
    ap.add_argument("--soundfont", required=True)
    ap.add_argument("--work", required=True)
    a = ap.parse_args()
    game = os.environ.get("REVENGE_GAME", "")
    songs = sorted(n[:-4].upper() for n in os.listdir(game) if n.upper().endswith(".MUS")) if os.path.isdir(game) else []
    if not songs:
        print("skipped: REVENGE_GAME (the player's game folder) isn't set or has no .MUS files")
        return SKIP
    files = {n[:-4].upper(): os.path.join(game, n) for n in os.listdir(game) if n.upper().endswith(".MUS")}
    work = os.path.abspath(a.work)
    shutil.rmtree(work, ignore_errors=True)
    out = os.path.join(work, "out")
    run = subprocess.run([sys.executable, "-I", TOOL, "--jukebox", a.jukebox, "--soundfont", a.soundfont,
                          "--game", game, "--out", out], capture_output=True, text=True, timeout=1200)
    failures = 0

    def check(ok, what):
        nonlocal failures
        print(("ok   " if ok else "FAIL ") + what, flush=True)
        failures += not ok

    check(run.returncode == 0, "render_music.py ran" + ("" if run.returncode == 0 else ": " + (run.stdout + run.stderr)[-400:]))
    if run.returncode != 0:
        return 1
    listed = {}
    with open(os.path.join(out, "songs.tsv"), encoding="utf-8") as f:
        for line in f.read().splitlines()[1:]:
            name, game_file, seconds = line.split("\t")
            listed[name] = (game_file, float(seconds))
    for song in songs:
        name = song.lower() + ".wav"
        channels, rate, bits, seconds, rms = wav(os.path.join(out, name))
        expect = last_note(files[song])
        check(channels == 2 and rate == RATE and bits == 16, "%s: %d channels, %d Hz, %d bits" % (name, channels, rate, bits))
        check(rms > 0.01, "%s: not silent (rms %.3f)" % (name, rms))
        check(expect * 0.98 <= seconds <= expect * 1.02 + 5,
              "%s: %.1f s, its last note at %.1f s" % (name, seconds, expect))
        check(listed.get(name) == (song + ".MUS", round(seconds, 1)), "%s: in songs.tsv as %s" % (name, listed.get(name)))
    check(len(listed) == len(songs), "songs.tsv lists %d songs of %d" % (len(listed), len(songs)))
    shutil.rmtree(work, ignore_errors=True)
    print("%d songs, %d failures" % (len(songs), failures))
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
