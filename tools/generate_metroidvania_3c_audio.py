"""用标准库生成原创、固定 seed 的 3C 短音；不使用外部录音或音乐。

运行：py -3 tools/generate_metroidvania_3c_audio.py
输出为项目 Content/SlayTheSpireDemo/Metroidvania/Audio/Source 下四个 WAV。
重复运行产生相同的 16-bit、单声道、44100 Hz PCM 文件。
"""

import hashlib
import json
import math
from pathlib import Path
import random
import struct
import wave


SAMPLE_RATE = 44100
OUTPUT = Path(__file__).resolve().parents[1] / "Content/SlayTheSpireDemo/Metroidvania/Audio/Source"
CLIPS = (("Swing", 0.18, 3101), ("Hit", 0.17, 3102),
         ("Jump", 0.14, 3103), ("Land", 0.18, 3104))


def samples_for(name, duration, seed):
    rng = random.Random(seed)
    samples = []
    low_noise = 0.0
    for index in range(round(duration * SAMPLE_RATE)):
        time = index / SAMPLE_RATE
        progress = time / duration
        noise = rng.uniform(-1.0, 1.0)
        low_noise += (0.06 if name == "Land" else 0.20) * (noise - low_noise)
        if name == "Swing":
            envelope = math.sin(math.pi * progress) ** 1.7
            tone = math.sin(math.tau * (1200 * time - 2300 * time * time))
            sample = envelope * (0.88 * low_noise + 0.04 * tone)
        elif name == "Hit":
            body = math.sin(math.tau * (155 * time - 200 * time * time)) * math.exp(-time / 0.045)
            edge = math.sin(math.tau * 1650 * time) * math.exp(-time / 0.022)
            sample = 0.68 * body + 0.12 * edge + 0.40 * noise * math.exp(-time / 0.018)
        elif name == "Jump":
            rise = math.sin(math.tau * (380 * time + 1800 * time * time))
            sample = 0.65 * rise * math.sin(math.pi * progress) ** 1.3 + 0.05 * low_noise
        else:
            thud = math.sin(math.tau * (105 * time - 140 * time * time)) * math.exp(-time / 0.055)
            sample = 0.75 * thud + 0.65 * low_noise * math.exp(-time / 0.025)
        # Short ramps avoid clicks at the PCM boundaries.
        ramp = min(1.0, time / 0.002, (duration - time) / 0.015)
        samples.append(sample * max(0.0, ramp))
    peak = max(abs(sample) for sample in samples)
    assert peak > 0, "生成的音频不能为空。"
    return [round(sample / peak * 0.88 * 32767) for sample in samples]


def main():
    OUTPUT.mkdir(parents=True, exist_ok=True)
    records = []
    for name, duration, seed in CLIPS:
        samples = samples_for(name, duration, seed)
        path = OUTPUT / ("S_MV3C_" + name + ".wav")
        pcm = struct.pack("<" + "h" * len(samples), *samples)
        with wave.open(str(path), "wb") as output:
            output.setnchannels(1)
            output.setsampwidth(2)
            output.setframerate(SAMPLE_RATE)
            output.writeframes(pcm)
        # Verify the authored file format instead of assuming the writer options.
        with wave.open(str(path), "rb") as check:
            assert (check.getnchannels(), check.getsampwidth(), check.getframerate()) == (1, 2, SAMPLE_RATE)
            assert check.getnframes() == len(samples)
        records.append({"clip": name, "path": str(path), "seconds": len(samples) / SAMPLE_RATE,
                        "bytes": path.stat().st_size, "seed": seed,
                        "sha256": hashlib.sha256(path.read_bytes()).hexdigest()})
    print("MV_3C_ORIGINAL_AUDIO " + json.dumps(records, ensure_ascii=False))


if __name__ == "__main__":
    main()
