"""Reproduce the synth signal chain of firmware/stm32f746_disco/src in Python.

- ADSR envelope with the firmware settings (A=0.1 s, D=0.1 s, S=0.8, R=0.5 s)
- 4th-order Butterworth low-pass built like IIR_calc_coeff_f32():
  two biquads, frequency pre-warping, bilinear transform
- a sawtooth note before and after the filter

Usage: python plot_synth.py [output.png]
"""
import sys
import numpy as np
from scipy import signal
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

FS = 44100.0
BUTTER4 = (0.765367, 1.847759)  # normalised Butterworth sections, same as the firmware


def iir_coeffs(fc, fs=FS):
    """Return the two biquads (b, a) computed exactly like IIR_calc_coeff_f32()."""
    wa = 2.0 * fs * np.tan(np.pi * fc / fs)
    sos = []
    for b1n in BUTTER4:
        a0, a1, a2 = 1.0, 0.0, 0.0          # numerator of H(s) (low-pass)
        b0, b1, b2 = 1.0, b1n / wa, 1.0 / wa**2  # denominator after pre-warping
        ad = 4 * a2 * fs**2 + 2 * a1 * fs + a0
        bd = 4 * b2 * fs**2 + 2 * b1 * fs + b0
        k = ad / bd
        beta1 = (2 * b0 - 8 * b2 * fs**2) / bd
        beta2 = (4 * b2 * fs**2 - 2 * b1 * fs + b0) / bd
        alpha1 = (2 * a0 - 8 * a2 * fs**2) / ad
        alpha2 = (4 * a2 * fs**2 - 2 * a1 * fs + a0) / ad
        sos.append(([k, k * alpha1, k * alpha2], [1.0, beta1, beta2]))
    return sos


def apply(sos, x):
    for b, a in sos:
        x = signal.lfilter(b, a, x)
    return x


def adsr(t_on, t_total, a=0.1, d=0.1, s=0.8, r=0.5, fs=FS):
    n = int(t_total * fs)
    env = np.zeros(n)
    level, state, inc = 0.0, 1, 1.0 / (a * fs)
    for i in range(n):
        if state == 1:
            level += inc
            if level >= 1.0:
                level, state, inc = 1.0, 2, (s - 1.0) / (d * fs)
        elif state == 2:
            level += inc
            if level <= s:
                level, state = s, 3
        if state == 3 and i >= t_on * fs:
            state, inc = 4, -level / (r * fs)
        if state == 4:
            level = max(level + inc, 0.0)
        env[i] = level
    return env


def main(out):
    fig, axs = plt.subplots(1, 3, figsize=(15, 4.2), dpi=130)

    env = adsr(t_on=0.6, t_total=1.3)
    t = np.arange(len(env)) / FS
    axs[0].plot(t, env, lw=2)
    axs[0].axvline(0.6, color="gray", ls="--", lw=1)
    axs[0].text(0.62, 0.92, "note off", color="gray")
    axs[0].set(title="ADSR envelope", xlabel="time (s)", ylabel="level")

    note = 440.0
    for cc in (1, 4, 16):
        sos = iir_coeffs(cc * note)
        b = np.polymul(sos[0][0], sos[1][0])
        a = np.polymul(sos[0][1], sos[1][1])
        w, h = signal.freqz(b, a, worN=4096, fs=FS)
        axs[1].semilogx(w[1:], 20 * np.log10(np.abs(h[1:]) + 1e-12), lw=2, label=f"CC = {cc}  →  fc = {cc*note:.0f} Hz")
    axs[1].set(title="4th-order Butterworth low-pass (A4 = 440 Hz)", xlabel="frequency (Hz)",
               ylabel="gain (dB)", ylim=(-80, 5), xlim=(20, FS / 2))
    axs[1].legend(loc="lower left", fontsize=8)

    f0 = 220.0
    tt = np.arange(int(round(4 * FS / f0))) / FS  # exactly 4 periods, so the tiled signal is continuous
    saw = 2.0 * ((f0 * tt) % 1.0) - 1.0
    y = apply(iir_coeffs(2 * f0), np.tile(saw, 5))[-len(tt):]
    axs[2].plot(tt * 1e3, saw, lw=1.2, label="sawtooth oscillator")
    axs[2].plot(tt * 1e3, y, lw=2, label="after the filter (fc = 440 Hz)")
    axs[2].set(title="A3 note through the filter", xlabel="time (ms)", ylabel="amplitude")
    axs[2].legend(loc="lower left", fontsize=8)

    for ax in axs:
        ax.grid(alpha=0.3)
    fig.tight_layout()
    fig.savefig(out)


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else "synth_chain.png")
