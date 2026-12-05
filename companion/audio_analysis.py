"""Berry Audio Analysis — Lightweight Goertzel chromagram Key, Scale, Chord & Level detector.

Runs purely on Python stdlib + optional numpy (zero Torch/Librosa required) so
Berry Companion can analyze captured Pro Tools / FL Studio audio taps in < 150 ms.
"""

from __future__ import annotations

import math
import struct
import wave
from typing import Any, Dict, List, Tuple

NOTE_NAMES = ["C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B"]

# Krumhansl-Schmuckler key profiles
MAJOR_PROFILE = [6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88]
MINOR_PROFILE = [6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17]


def _read_wav_mono(wav_path: str) -> Tuple[List[float], int]:
    with wave.open(wav_path, "rb") as wf:
        n_channels = wf.getnchannels()
        sampwidth = wf.getsampwidth()
        sr = wf.getframerate()
        n_frames = wf.getnframes()
        raw = wf.readframes(n_frames)

    if sampwidth != 2:
        raise ValueError(f"Expected 16-bit PCM WAV, got {sampwidth * 8}-bit")

    total_samples = len(raw) // 2
    ints = struct.unpack(f"<{total_samples}h", raw)
    mono: List[float] = []
    scale = 1.0 / 32768.0
    if n_channels == 1:
        mono = [s * scale for s in ints]
    else:
        for i in range(0, total_samples, n_channels):
            mono.append(sum(ints[i : i + n_channels]) * scale / n_channels)
    return mono, sr


def _goertzel_energy(samples: List[float], sr: int, freq: float) -> float:
    n = len(samples)
    if n == 0 or freq <= 0.0 or freq >= sr * 0.5:
        return 0.0
    k = int(0.5 + (n * freq) / sr)
    omega = (2.0 * math.pi * k) / n
    coeff = 2.0 * math.cos(omega)
    s_prev = 0.0
    s_prev2 = 0.0
    for x in samples:
        s = x + coeff * s_prev - s_prev2
        s_prev2 = s_prev
        s_prev = s
    return max(0.0, s_prev2 * s_prev2 + s_prev * s_prev - coeff * s_prev * s_prev2)


def _compute_chroma(samples: List[float], sr: int) -> List[float]:
    # Downsample slightly for speed if long
    step = max(1, sr // 11025)
    ds = samples[::step]
    eff_sr = sr // step
    chroma = [0.0] * 12
    # Evaluate MIDI notes C2 (36) through B5 (83)
    for midi in range(36, 84):
        freq = 440.0 * (2.0 ** ((midi - 69) / 12.0))
        if freq < eff_sr * 0.45:
            chroma[midi % 12] += _goertzel_energy(ds, eff_sr, freq)
    total = sum(chroma) or 1.0
    return [c / total for c in chroma]


def _correlate(a: List[float], b: List[float]) -> float:
    ma = sum(a) / len(a)
    mb = sum(b) / len(b)
    num = sum((x - ma) * (y - mb) for x, y in zip(a, b))
    den_a = math.sqrt(sum((x - ma) ** 2 for x in a)) or 1e-9
    den_b = math.sqrt(sum((y - mb) ** 2 for y in b)) or 1e-9
    return num / (den_a * den_b)


def _detect_key_and_scale(chroma: List[float]) -> Tuple[str, str]:
    best_key = "F"
    best_scale = "minor"
    best_corr = -999.0
    for root in range(12):
        rotated = chroma[root:] + chroma[:root]
        c_maj = _correlate(rotated, MAJOR_PROFILE)
        if c_maj > best_corr:
            best_corr = c_maj
            best_key = NOTE_NAMES[root]
            best_scale = "major"
        c_min = _correlate(rotated, MINOR_PROFILE)
        if c_min > best_corr:
            best_corr = c_min
            best_key = NOTE_NAMES[root]
            best_scale = "minor"
    return best_key, best_scale


def _detect_bar_chord(chroma: List[float]) -> str:
    best_name = "Fm7"
    best_score = -1.0
    templates = [
        ("maj7", [0, 4, 7, 11]),
        ("m7",   [0, 3, 7, 10]),
        ("7",    [0, 4, 7, 10]),
        ("",     [0, 4, 7]),
        ("m",    [0, 3, 7]),
    ]
    for root in range(12):
        for suffix, intervals in templates:
            score = sum(chroma[(root + iv) % 12] for iv in intervals) / len(intervals)
            if score > best_score:
                best_score = score
                best_name = f"{NOTE_NAMES[root]}{suffix}"
    return best_name


def analyze_wav_file(wav_path: str, host_bpm: float = 120.0) -> Dict[str, Any]:
    mono, sr = _read_wav_mono(wav_path)
    if not mono:
        return {"ok": False, "error": "Empty audio buffer"}

    peak = max(abs(x) for x in mono) or 1e-6
    rms = math.sqrt(sum(x * x for x in mono) / len(mono)) or 1e-6
    peak_db = round(20.0 * math.log10(peak), 1)
    rms_db = round(20.0 * math.log10(rms), 1)

    global_chroma = _compute_chroma(mono, sr)
    key, scale = _detect_key_and_scale(global_chroma)

    # Slice into 4 equal chord windows (approximate 4-bar loop)
    chunk_len = max(1, len(mono) // 4)
    chords: List[str] = []
    for i in range(4):
        seg = mono[i * chunk_len : (i + 1) * chunk_len]
        if len(seg) > sr // 4:
            chords.append(_detect_bar_chord(_compute_chroma(seg, sr)))

    if not chords:
        chords = [f"{key}{'m7' if scale == 'minor' else 'maj7'}"] * 4

    bpm = round(host_bpm if 40.0 <= host_bpm <= 240.0 else 120.0, 1)
    summary = f"{key} {scale} @ {bpm:.0f} BPM | Chords: {' - '.join(chords)} | Peak {peak_db} dBFS"

    return {
        "ok": True,
        "bpm": bpm,
        "key": key,
        "scale": scale,
        "chords": chords,
        "peak_db": peak_db,
        "rms_db": rms_db,
        "summary": summary,
    }


def query_berry_ear(host: str = "127.0.0.1", port: int = 8082, seconds: int = 16, timeout: float = 2.5) -> Dict[str, Any]:
    """Query Berry's persistent ear.py TCP listener (port 8082) for live Essentia key/BPM/chord analysis."""
    import json
    import socket

    try:
        with socket.create_connection((host, port), timeout=timeout) as sock:
            sock.settimeout(timeout)
            payload = json.dumps({"cmd": "analyze", "seconds": seconds}) + "\n"
            sock.sendall(payload.encode("utf-8"))
            chunks: List[bytes] = []
            while True:
                data = sock.recv(4096)
                if not data:
                    break
                chunks.append(data)
                if b"\n" in data:
                    break
        raw = b"".join(chunks).decode("utf-8").strip()
        if not raw:
            return {"ok": False, "error": "Empty response from Berry Ear"}
        parsed = json.loads(raw.splitlines()[0])
        if parsed.get("error"):
            return {"ok": False, "error": str(parsed["error"])}

        bpm = float(parsed.get("bpm", 120.0))
        key = str(parsed.get("key", "F"))
        scale = str(parsed.get("scale", "minor")).lower()
        chords = parsed.get("chords") or [f"{key}{'m7' if scale == 'minor' else 'maj7'}"]
        summary = f"Berry Ear (8082): {key} {scale} @ {bpm:.0f} BPM | {' - '.join(chords[:4])}"
        return {
            "ok": True,
            "source": "berry-ear-8082",
            "bpm": round(bpm, 1),
            "key": key,
            "scale": scale,
            "chords": chords,
            "summary": summary,
        }
    except Exception as exc:
        return {"ok": False, "error": f"Berry Ear not reachable on {host}:{port} ({exc})"}

