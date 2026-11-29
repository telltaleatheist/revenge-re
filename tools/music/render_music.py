#!/usr/bin/env python3
"""The original soundtrack: every song as the rebuild plays it by default, one
WAV file each, for listening outside the game (the project site's soundtrack
page). Nothing is played aloud, and nothing of the game's goes into the
repository: the songs are read from the player's own game folder, and the files
go wherever --out says.

    tools/music/render_music.py --jukebox BUILD/revenge_jukebox
        --soundfont BUILD/soundfont/FluidR3_GM-subset.sf2 --out DIR
        [--game GAME_DIR] [--rate 44100] [--fade-ms 500]

The same driver and bank the game plays by default (music=soundfont): the
jukebox (tools/music/jukebox.cpp) runs each song through the game's own
sequencer and Roland driver into the music (src/Audio/Music) on the soundfont,
rendering at --rate itself. Each song runs from its start to its own end: the
game starts a song once (PlayMusicResource) and the sequencer stops at the
track's end, so none loops. The jukebox lets each end ring out for 3 s. The
file ends at the song's last sound above -60 dBFS, then --fade-ms more, faded
out; a long release still sounding at the ring-out's end is faded over its last
--fade-ms instead. A song the jukebox had to cut (still playing at 300 s), or
one still loud (-40 dBFS) at the ring-out's end, a held note, is an error, not
a cut.

Out, in DIR: <song>.wav (16-bit stereo at --rate), named by the game's file in
lower case (title.wav for TITLE.MUS), and songs.tsv: file, the game's file,
seconds. GAME_DIR defaults to the REVENGE_GAME variable; without one, exit 77.
"""
import argparse, array, json, os, shutil, struct, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
TABLE = os.path.join(ROOT, "data", "music", "instruments.json")
QUIET = 1e-3 * 32767  # -60 dBFS
LOUD = 1e-2 * 32767   # -40 dBFS: a ring-out's last half second louder is a held note
SKIP = 77


def read_wav(path):
    """(rate, 16-bit stereo samples) of a WAV as the jukebox writes it."""
    with open(path, "rb") as f:
        d = f.read()
    if d[:4] != b"RIFF" or d[8:16] != b"WAVEfmt " or d[36:40] != b"data":
        raise ValueError(path + ": not a plain PCM WAV")
    fmt, channels, rate, _, _, bits = struct.unpack("<HHIIHH", d[20:36])
    if (fmt, channels, bits) != (1, 2, 16):
        raise ValueError(path + ": not 16-bit stereo PCM")
    samples = array.array("h")
    samples.frombytes(d[44:44 + struct.unpack("<I", d[40:44])[0]])
    if sys.byteorder != "little":
        samples.byteswap()
    return rate, samples


def write_wav(path, samples, rate):
    out = array.array("h", samples)
    if sys.byteorder != "little":
        out.byteswap()
    data = out.tobytes()
    with open(path, "wb") as f:
        f.write(b"RIFF" + struct.pack("<I", 36 + len(data)) + b"WAVEfmt " +
                struct.pack("<IHHIIHH", 16, 1, 2, rate, rate * 4, 4, 16) + b"data" + struct.pack("<I", len(data)) + data)


def trim(samples, rate, fade):
    """The song to its last sound and `fade` frames more, faded out; None and why if it never went quiet."""
    frames = len(samples) // 2
    end = frames
    while end > 0 and abs(samples[2 * end - 1]) < QUIET and abs(samples[2 * end - 2]) < QUIET:
        end -= 1
    if end == 0:
        return None, "silent"
    tail = samples[2 * max(0, frames - rate // 2):]
    if end == frames and (sum(v * v for v in tail) / max(1, len(tail))) ** 0.5 > LOUD:
        return None, "still loud at its ring-out's end (a held note?)"
    end = min(frames, end + fade)
    piece = samples[:2 * end]
    n = min(fade, end)
    for k in range(n):  # a linear fade over the last `fade` frames
        g = (n - 1 - k) / n
        at = 2 * (end - n + k)
        piece[at] = int(piece[at] * g)
        piece[at + 1] = int(piece[at + 1] * g)
    return piece, ""


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--jukebox", required=True)
    ap.add_argument("--soundfont", required=True)
    ap.add_argument("--out", required=True, help="the WAV files and songs.tsv (outside the repository)")
    ap.add_argument("--game", default=os.environ.get("REVENGE_GAME", ""), help="the player's game folder (only read)")
    ap.add_argument("--rate", type=int, default=44100, help="the files' sample rate (default 44100)")
    ap.add_argument("--fade-ms", type=int, default=500, help="the fade after a song's last sound (default 500)")
    a = ap.parse_args()
    if not a.game or not os.path.isdir(a.game):
        print("render_music: skipped, no game folder (REVENGE_GAME)")
        return SKIP
    out = os.path.abspath(a.out)
    os.makedirs(out, exist_ok=True)
    raw = tempfile.mkdtemp(prefix="render-", dir=out)
    try:
        try:
            run = subprocess.run([a.jukebox, "--rate", str(a.rate), TABLE, a.soundfont, a.game, raw],
                                 capture_output=True, text=True, timeout=900)
        except subprocess.TimeoutExpired:
            sys.exit("render_music: the jukebox ran past 15 minutes")
        if run.returncode:
            sys.exit("render_music: the jukebox failed\n" + run.stderr[-2000:])
        songs = [json.loads(line) for line in run.stdout.splitlines() if line.strip()]
        if not songs:
            sys.exit("render_music: the jukebox played no song")
        rows, wrong = [], []
        for song in songs:
            if song["cut"]:
                wrong.append("%s: still playing at 300 s" % song["song"])
                continue
            rate, samples = read_wav(os.path.join(raw, song["file"]))
            if rate != a.rate:
                wrong.append("%s: %d Hz, not %d" % (song["song"], rate, a.rate))
                continue
            piece, why = trim(samples, rate, a.fade_ms * rate // 1000)
            if piece is None:
                wrong.append("%s: %s" % (song["song"], why))
                continue
            wav = song["song"].lower() + ".wav"
            write_wav(os.path.join(out, wav), piece, rate)
            seconds = len(piece) / 2 / rate
            rows.append((wav, song["song"] + ".MUS", "%.1f" % seconds))
            print("%s: %s.MUS, %.1f s" % (wav, song["song"], seconds))
        if wrong:
            sys.exit("render_music: " + "; ".join(wrong))
    finally:
        shutil.rmtree(raw, ignore_errors=True)
    with open(os.path.join(out, "songs.tsv"), "w", encoding="utf-8") as f:
        f.write("file\tgame file\tseconds\n")
        f.writelines("\t".join(r) + "\n" for r in rows)
    print("%d songs and songs.tsv in %s" % (len(rows), out))
    return 0


if __name__ == "__main__":
    sys.exit(main())
