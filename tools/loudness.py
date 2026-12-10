"""Measures the loudness of the game's sound effects and evens it out.

Why not just peak-normalise them (which is what the clips had before)? Then
every clip hits the same loudest sample, but your ears judge loudness by the
energy over roughly 400 ms. A 0.75 s door creak and a 0.03 s heel click with
the same peak sound nothing alike. So this measures each clip's loudest 400 ms
window (the EBU R128 "momentary" window), after K-weighting (the ITU-R BS.1770
filter that boosts the treble and cuts the lows the way hearing does). Then it
turns every clip up or down to the same target, and turns down any that would
go over the peak ceiling.

The numbers are roughly LUFS (dB, K-weighted, relative to full scale).

Usage (from the project folder):
    python tools/loudness.py measure resources/sounds
    python tools/loudness.py normalise resources/sounds [target]

Only reads 16-bit PCM WAV (what the game ships). Needs numpy.
"""
import sys
import wave
from pathlib import Path

import numpy as np

DEFAULT_TARGET = -18.0  # max momentary loudness every clip is brought to
PEAK_CEILING = 0.95     # never let a sample exceed this after gain
WINDOW_S = 0.4          # EBU R128 momentary window
HOP_S = 0.01


def read(path):
    with wave.open(str(path)) as w:
        assert w.getsampwidth() == 2, f"{path}: only 16-bit WAV is supported"
        params = w.getparams()
        a = np.frombuffer(w.readframes(w.getnframes()), dtype="<i2").astype(np.float32) / 32768
        a = a.reshape(-1, params.nchannels).mean(axis=1)
    return a, params


def write(path, a, params):
    with wave.open(str(path), "wb") as w:
        w.setparams(params._replace(nchannels=1))
        w.writeframes((np.clip(a, -1, 1) * 32767).astype("<i2").tobytes())


def biquad(x, b, a):
    y = np.zeros_like(x)
    x1 = x2 = y1 = y2 = 0.0
    for i, xi in enumerate(x):
        yi = b[0] * xi + b[1] * x1 + b[2] * x2 - a[1] * y1 - a[2] * y2
        x2, x1, y2, y1 = x1, xi, y1, yi
        y[i] = yi
    return y


def k_weight(x, fs):
    """ITU-R BS.1770 K-weighting (high-shelf + high-pass), coefficients for any fs."""
    # Stage 1: high shelf (+4 dB above ~1.5 kHz)
    f0, G, Q = 1681.974450955533, 3.999843853973347, 0.7071752369554196
    K = np.tan(np.pi * f0 / fs)
    Vh, Vb = 10 ** (G / 20), 10 ** (G / 40) ** 2
    a0 = 1 + K / Q + K * K
    b = [(Vh + Vb * K / Q + K * K) / a0, 2 * (K * K - Vh) / a0, (Vh - Vb * K / Q + K * K) / a0]
    a = [1, 2 * (K * K - 1) / a0, (1 - K / Q + K * K) / a0]
    x = biquad(x, b, a)
    # Stage 2: high-pass (~38 Hz)
    f0, Q = 38.13547087602444, 0.5003270373238773
    K = np.tan(np.pi * f0 / fs)
    a0 = 1 + K / Q + K * K
    b = [1, -2, 1]
    a = [1, 2 * (K * K - 1) / a0, (1 - K / Q + K * K) / a0]
    return biquad(x, b, a)


def momentary_max(a, fs):
    """Loudest 400 ms window of the K-weighted signal, in dB (LUFS-like)."""
    k = k_weight(a.astype(np.float64), fs)
    win, hop = int(WINDOW_S * fs), int(HOP_S * fs)
    padded = np.concatenate([k, np.zeros(win)])  # short clips: window includes the silence after
    energy = np.cumsum(np.concatenate([[0.0], padded ** 2]))
    best = max(energy[i + win] - energy[i] for i in range(0, len(k), hop)) / win
    return -0.691 + 10 * np.log10(max(best, 1e-12))


def main():
    mode, folder = sys.argv[1], Path(sys.argv[2])
    target = float(sys.argv[3]) if len(sys.argv) > 3 else DEFAULT_TARGET
    for path in sorted(folder.rglob("*.wav")):
        a, params = read(path)
        fs = params.framerate
        loud = momentary_max(a, fs)
        peak = 20 * np.log10(np.abs(a).max())
        line = f"{str(path.relative_to(folder)):34s} loudness {loud:6.1f}  peak {peak:6.1f} dBFS"
        if mode == "normalise":
            gain = 10 ** ((target - loud) / 20)
            limited = np.abs(a).max() * gain > PEAK_CEILING
            if limited:  # turn down rather than clip
                gain = PEAK_CEILING / np.abs(a).max()
            a = a * gain
            write(path, a, params)
            line += f"  ->  loudness {momentary_max(a, fs):6.1f}  peak {20 * np.log10(np.abs(a).max()):6.1f}"
            line += "  (peak-limited)" if limited else ""
        print(line)


if __name__ == "__main__":
    main()
