"""Gera 301-bau.wav, o som de quando aparece um jogo: a trava solta, a tampa range e abre,
as moedas tilintam e o tesouro brilha. Tudo é calculado aqui, sem gravação de ninguém.
Precisa do Python com numpy:  python bau.py"""
import os
import wave

import numpy as np

HZ = 44100
R = np.random.default_rng(7)
som = np.zeros(int(HZ * 2.2))


def tempo(s):
    return np.arange(int(HZ * s)) / HZ


def por(quando, onda, volume):
    i = int(quando * HZ)
    n = min(len(onda), len(som) - i)
    som[i:i + n] += onda[:n] * volume


def faixa(x, baixo, alto):
    """Deixa passar só as frequências entre baixo e alto."""
    f = np.fft.rfft(x)
    h = np.fft.rfftfreq(len(x), 1 / HZ)
    return np.fft.irfft(f / np.sqrt((1 + (baixo / np.maximum(h, 1)) ** 4) * (1 + (h / alto) ** 4)), len(x))


def sino(hz, dura, parciais):
    t = tempo(dura)
    o = sum(v * np.sin(2 * np.pi * hz * m * t) * np.exp(-t * q / dura) for m, v, q in parciais)
    return o * np.minimum(1, t / .002)


# A trava: dois estalos de metal com um baque de madeira.
for quando, v in ((.02, .5), (.10, .8)):
    t = tempo(.12)
    por(quando, faixa(R.normal(size=len(t)), 900, 5000) * np.exp(-t * 90), .35 * v)
    por(quando, sino(1250, .12, ((1, 1, 6), (2.76, .5, 8))), .10 * v)
    por(quando, np.sin(2 * np.pi * 150 * t) * np.exp(-t * 45), .30 * v)

# A dobradiça: madeira que prende e solta cada vez mais depressa, e ressoa.
dura = .62
t = tempo(dura)
ritmo = 34 + 60 * (t / dura) ** 1.4 + 7 * np.sin(2 * np.pi * 5 * t)
fase = np.cumsum(ritmo) / HZ
trancos = np.diff(np.floor(fase), prepend=0) * R.uniform(.6, 1, len(t))
corpo = tempo(.03)
madeira = sum(v * np.sin(2 * np.pi * f * corpo) * np.exp(-corpo * q) for f, v, q in ((420, 1, 160), (760, .8, 190), (1330, .5, 240)))
rangido = np.convolve(trancos, madeira)[:len(t)] * np.sin(np.pi * t / dura) ** .7
por(.20, faixa(rangido, 250, 2600), .20)
# A tampa encosta.
t = tempo(.25)
por(.80, np.sin(2 * np.pi * (95 + 40 * np.exp(-t * 40)) * t) * np.exp(-t * 20), .32)

# As moedas: metal pequeno, muitas no começo e poucas no fim.
METAL = ((1, 1, 7), (1.51, .6, 8), (2.32, .45, 10), (3.17, .25, 13))
for i in range(20):
    por(.82 + 1.0 * (i / 20) ** 1.35 + R.uniform(0, .03), sino(R.uniform(2300, 4300), R.uniform(.12, .3), METAL), R.uniform(.03, .075) * (1 - i / 32))

# O brilho do tesouro: um acorde que sobe.
SININHO = ((1, 1, 5), (2, .35, 7), (3.01, .15, 10))
for i, hz in enumerate((783.99, 987.77, 1174.66, 1567.98)):
    por(.86 + .095 * i, sino(hz, 1.35, SININHO), .15)

# Um pouco de eco, como numa caverna.
seco = som.copy()
for atraso, v in ((.053, .20), (.097, .14), (.151, .09), (.223, .05)):
    n = int(atraso * HZ)
    som[n:] += seco[:-n] * v
som *= np.minimum(1, (len(som) - np.arange(len(som))) / (HZ * .25))
som *= .5 / np.abs(som).max()

with wave.open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "301-bau.wav"), "wb") as w:
    w.setnchannels(1)
    w.setsampwidth(2)
    w.setframerate(HZ)
    w.writeframes((som * 32767).astype("<i2").tobytes())
