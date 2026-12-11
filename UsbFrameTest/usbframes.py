"""usbframes.py ANALYSE file.wav | RECORD seconds [--device NAME] [--out file.wav]

Counts the lost and repeated frames in a recording of UsbFrameTestPatch's output (USB audio from the device, or a
native render), from its left channel's ramp, and the block markers on its right channel.
RECORD records the device's USB audio input (sounddevice) first; --device picks an audio device by name (default:
the first whose name holds 'OWL').
"""
import sys, wave
import numpy as np

RAMP_STEP = 8 / 32768
RAMP_SPAN = 2048  # samples before the ramp wraps


def read_wav(path):
    w = wave.open(path)
    n, ch, width = w.getnframes(), w.getnchannels(), w.getsampwidth()
    raw = w.readframes(n)
    if width == 2:
        x = np.frombuffer(raw, "<i2").astype(np.float64) / 32768
    elif width == 3:
        b = np.frombuffer(raw, "u1").reshape(-1, 3).astype(np.int32)
        x = ((b[:, 0] | b[:, 1] << 8 | b[:, 2] << 16) << 8 >> 8).astype(np.float64) / 2 ** 23
    elif width == 4:
        x = np.frombuffer(raw, "<i4").astype(np.float64) / 2 ** 31
    else:
        sys.exit("unsupported sample width %d" % width)
    return x.reshape(-1, ch), w.getframerate()


def analyse(x, sr):
    left = x[:, 0]
    # the first sample of the ramp: skip silence before the patch's output starts
    active = np.flatnonzero(np.abs(np.diff(left)) > RAMP_STEP / 2)
    if len(active) == 0:
        return "no ramp in the left channel (silent recording?)"
    left = left[active[0]:]
    d = np.diff(left)
    # the step as recorded: RAMP_STEP times any gain on the way, the mean of the rising steps (a mean, since with
    # 16-bit quantisation the steps of a ramp at a gain of 0.97 are 7 or 8 LSB) below 1.5 times their median
    rising = d[d > 0]
    unit = np.mean(rising[rising < 1.5 * np.median(rising)])
    gain = unit / RAMP_STEP
    steps = np.rint(d / unit).astype(np.int64)
    # the wrap's step is -(RAMP_SPAN - 1); a frame lost or repeated next to it shifts it by one, so fold it
    steps = np.where(steps < -RAMP_SPAN // 2, steps + RAMP_SPAN, steps)
    bad = np.flatnonzero(steps != 1)
    # a step of k > 1 is k - 1 frames lost; a step of k <= 0 is 1 - k frames repeated (0: one, -1: a pair, ...)
    lost = int(np.sum(np.where(steps[bad] > 1, steps[bad] - 1, 0)))
    repeated = int(np.sum(np.where(steps[bad] <= 0, 1 - steps[bad], 0)))
    lines = ["%d frames (%.2f s, gain %.3f): %d glitches, %d frames lost, %d repeated"
             % (len(left), len(left) / sr, gain, len(bad), lost, repeated)]
    for i in bad[:20]:
        lines.append("  at %.4f s: step %d" % ((active[0] + i + 1) / sr, steps[i]))
    if len(bad) > 20:
        lines.append("  ... %d more" % (len(bad) - 20))
    if x.shape[1] > 1:
        # the markers (-0.5) below the sine (+-0.25)
        marks = np.flatnonzero(x[:, 1] < -0.375 * gain)
        if len(marks) > 1:
            gaps = np.diff(marks)
            sizes, counts = np.unique(gaps, return_counts=True)
            lines.append("block markers: %d, spacing %s" % (len(marks), ", ".join(
                "%d x%d" % (s, c) for s, c in sorted(zip(sizes, counts), key=lambda t: -t[1])[:4])))
    return "\n".join(lines)


def record(seconds, device=None, out=None):
    import sounddevice as sd
    sr = 48000
    devs = sd.query_devices()
    want = (device or "OWL").upper()
    idx = [i for i, d in enumerate(devs) if want in d["name"].upper() and d["max_input_channels"] >= 2]
    if not idx:
        sys.exit("no audio input matching %r" % want)
    x = sd.rec(int(seconds * sr), samplerate=sr, channels=2, dtype="float32", device=idx[0])
    sd.wait()
    if out:
        w = wave.open(out, "wb")
        w.setnchannels(2); w.setsampwidth(2); w.setframerate(sr)
        w.writeframes((np.clip(x, -1, 1 - 1 / 32768) * 32768).astype("<i2").tobytes())
        w.close()
    return x.astype(np.float64), sr


if __name__ == "__main__":
    args = sys.argv[1:]
    opt = lambda k: args[args.index(k) + 1] if k in args else None
    if args and args[0] == "ANALYSE":
        print(analyse(*read_wav(args[1])))
    elif args and args[0] == "RECORD":
        print(analyse(*record(float(args[1]), opt("--device"), opt("--out"))))
    else:
        sys.exit(__doc__)
