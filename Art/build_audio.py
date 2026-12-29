"""Synthesises the mech sounds that no stock asset covers. Run: python build_audio.py"""
import os
import wave

import numpy as np

RATE = 44100
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'audio')
rng = np.random.default_rng(7)


def t(seconds):
    return np.arange(int(RATE * seconds)) / RATE


def noise(seconds, low, high):
    """Band-limited noise shaped in the frequency domain, so it also loops seamlessly."""
    count = int(RATE * seconds)
    spectrum = np.fft.rfft(rng.standard_normal(count))
    freq = np.fft.rfftfreq(count, 1 / RATE)
    spectrum[(freq < low) | (freq > high)] = 0
    out = np.fft.irfft(spectrum, count)
    return out / np.abs(out).max()


def save(name, data, peak=.85):
    data = np.tanh(data / np.abs(data).max() * 1.4)
    data = (data / np.abs(data).max() * peak * 32767).astype('<i2')
    with wave.open(os.path.join(OUT, name + '.wav'), 'wb') as handle:
        handle.setnchannels(1)
        handle.setsampwidth(2)
        handle.setframerate(RATE)
        handle.writeframes(data.tobytes())


def main():
    x = t(.42)
    save('S_Cannon', noise(.42, 300, 9000) * np.exp(-x * 38) + 1.3 * np.sin(2 * np.pi * (52 * x + 3.2 * (1 - np.exp(-x * 30)))) * np.exp(-x * 13)
         + .35 * noise(.42, 80, 900) * np.exp(-x * 9))
    x = t(2.0)  # every partial completes whole cycles in two seconds, so the loop is click free
    motor = sum(np.sin(2 * np.pi * f * x + p) / (i + 1.5) for i, (f, p) in enumerate([(96, 0), (192, 1), (289, 2), (480, .5), (768, 1.4)]))
    save('S_Rollers', motor * (1 + .25 * np.sin(2 * np.pi * 24 * x)) + .9 * noise(2.0, 250, 2600), .6)
    x = t(.75)
    screech = sum(np.sin(2 * np.pi * (f * x + 9 * np.sin(2 * np.pi * 21 * x) / 21)) for f in (1370, 2215, 3120))
    save('S_Pick', noise(.75, 1500, 9000) * np.exp(-x * 5) + .35 * screech * np.exp(-x * 6) + 1.5 * np.sin(2 * np.pi * 70 * x) * np.exp(-x * 26), .7)
    x = t(.6)
    save('S_Punch', noise(.6, 100, 6000) * np.exp(-x * 24) + 1.4 * np.sin(2 * np.pi * 58 * x) * np.exp(-x * 12)
         + .4 * np.sin(2 * np.pi * 640 * x) * np.exp(-x * 18) + .3 * noise(.6, 3000, 9000) * np.exp(-((x - .3) * 12) ** 2))
    x = t(.35)
    save('S_Step', np.sin(2 * np.pi * 62 * x) * np.exp(-x * 16) + .5 * noise(.35, 200, 2500) * np.exp(-x * 30) + .15 * np.sin(2 * np.pi * 410 * x) * np.exp(-x * 20), .7)
    x = t(.22)
    save('S_Zoom', np.sin(2 * np.pi * (500 * x + 1500 * x ** 2)) * np.exp(-x * 9) + .4 * noise(.22, 2000, 6000) * np.exp(-x * 60), .4)


main()
