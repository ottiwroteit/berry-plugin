"""Berry In-Key Riff & Solo Generator.

Generates musical, key-and-chord-locked multi-bar MIDI (.mid) + synthesized
preview WAV (.wav) parts right inside your Pro Tools or FL Studio session:
  - Jazzy Piano Solo (swing 8ths, 9th/13th chord voicings, chromatic approach notes)
  - Soul Guitar Riff (syncopated pentatonic/R&B double-stops & licks)
  - 808s Synth Pad (lush minor9/maj7 cinematic pads)
  - Neo-Soul Rhodes (warm extended chord comping + melodic fills)

Also includes pluggable hooks to dispatch audio generation to Freestyle MCP
(https://freestyle.audio/api/mcp) or Suno when configured via env vars.
"""

from __future__ import annotations

import math
import os
import random
import struct
import time
import wave
from typing import Any, Dict, List, Optional, Tuple


NOTE_TO_PC = {
    "C": 0, "C#": 1, "DB": 1, "D": 2, "D#": 3, "EB": 3,
    "E": 4, "F": 5, "F#": 6, "GB": 6, "G": 7, "G#": 8,
    "AB": 8, "A": 9, "A#": 10, "BB": 10, "B": 11,
}

CHORD_INTERVALS = {
    "maj9": [0, 4, 7, 11, 14],
    "maj7": [0, 4, 7, 11],
    "min9": [0, 3, 7, 10, 14],
    "m9":   [0, 3, 7, 10, 14],
    "min7": [0, 3, 7, 10],
    "m7":   [0, 3, 7, 10],
    "13":   [0, 4, 7, 10, 14, 21],
    "9":    [0, 4, 7, 10, 14],
    "7":    [0, 4, 7, 10],
    "m":    [0, 3, 7],
    "min":  [0, 3, 7],
    "maj":  [0, 4, 7],
    "":     [0, 4, 7],
}

SCALE_INTERVALS = {
    "minor": [0, 2, 3, 5, 7, 8, 10],
    "major": [0, 2, 4, 5, 7, 9, 11],
    "dorian": [0, 2, 3, 5, 7, 9, 10],
}


def parse_chord_symbol(symbol: str, base_octave: int = 4) -> Tuple[int, List[int]]:
    s = (symbol or "Fm7").strip()
    if not s:
        return 65, [65, 68, 72, 75]
    root_str = s[0].upper()
    idx = 1
    if idx < len(s) and s[idx] in ("#", "b", "B"):
        if s[idx] == "#":
            root_str += "#"
        else:
            root_str += "B"
        idx += 1
    pc = NOTE_TO_PC.get(root_str, 5)
    qual = s[idx:].lower()
    intervals = CHORD_INTERVALS.get(qual, CHORD_INTERVALS["m7"] if "m" in qual else CHORD_INTERVALS["maj7"])
    root_midi = 12 * (base_octave + 1) + pc
    return root_midi, [root_midi + iv for iv in intervals]


def _encode_vlq(val: int) -> bytes:
    out = [val & 0x7F]
    val >>= 7
    while val:
        out.append((val & 0x7F) | 0x80)
        val >>= 7
    return bytes(reversed(out))


def write_standard_midi(path: str, notes: List[Tuple[float, float, int, int]], bpm: float) -> None:
    """Write a clean Type-0 Standard MIDI file (stdlib only, no mido required).
    notes: list of (start_beat, duration_beats, midi_note, velocity).
    """
    tpq = 480
    tempo_us = int(60_000_000 / max(40.0, min(240.0, bpm)))
    events: List[Tuple[int, int, bytes]] = []
    events.append((0, 0, b"\xFF\x51\x03" + tempo_us.to_bytes(3, "big")))

    for start_b, dur_b, pitch, vel in notes:
        t_on = max(0, int(round(start_b * tpq)))
        t_off = max(t_on + 24, int(round((start_b + dur_b) * tpq)))
        p = max(24, min(108, int(pitch)))
        v = max(1, min(127, int(vel)))
        events.append((t_on, 2, bytes([0x90, p, v])))
        events.append((t_off, 1, bytes([0x80, p, 0])))

    events.sort(key=lambda e: (e[0], e[1]))
    track = bytearray()
    last_tick = 0
    for tick, _, payload in events:
        delta = max(0, tick - last_tick)
        track.extend(_encode_vlq(delta))
        track.extend(payload)
        last_tick = tick
    track.extend(b"\x00\xFF\x2F\x00")

    header = b"MThd" + struct.pack(">IHHH", 6, 0, 1, tpq)
    trk_hdr = b"MTrk" + struct.pack(">I", len(track))
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(header + trk_hdr + bytes(track))


def synthesize_preview_wav(
    path: str,
    notes: List[Tuple[float, float, int, int]],
    bpm: float,
    total_bars: int,
    instrument: str,
    sr: int = 44100,
) -> None:
    """Render a musical stereo WAV preview for instant auditioning inside Berry."""
    sec_per_beat = 60.0 / max(40.0, min(240.0, bpm))
    total_sec = total_bars * 4.0 * sec_per_beat + 0.6
    n_samples = int(total_sec * sr)
    buf_l = [0.0] * n_samples
    buf_r = [0.0] * n_samples

    inst_l = instrument.lower()
    is_guitar = "guitar" in inst_l
    is_pad = "pad" in inst_l or "synth" in inst_l
    is_rhodes = "rhodes" in inst_l

    for start_b, dur_b, pitch, vel in notes:
        start_idx = int(start_b * sec_per_beat * sr)
        dur_sec = max(0.08, dur_b * sec_per_beat)
        length = min(n_samples - start_idx, int((dur_sec + (0.45 if is_pad else 0.18)) * sr))
        if length <= 0 or start_idx < 0:
            continue

        freq = 440.0 * (2.0 ** ((pitch - 69) / 12.0))
        amp = (vel / 127.0) * (0.14 if is_pad else 0.18)
        pan = 0.5 + 0.25 * math.sin(pitch * 0.7)
        gain_l = amp * math.cos(pan * math.pi * 0.5)
        gain_r = amp * math.sin(pan * math.pi * 0.5)

        attack = int((0.12 if is_pad else 0.008) * sr)
        decay_rate = 1.6 if is_pad else (4.2 if is_guitar else 2.8)
        two_pi_f = 2.0 * math.pi * freq / sr

        for i in range(length):
            t = i / sr
            env = (i / attack) if (attack > 0 and i < attack) else math.exp(-decay_rate * max(0.0, t - (attack / sr)))
            if is_guitar:
                # Plucked warm harmonics
                val = (
                    0.65 * math.sin(two_pi_f * i)
                    + 0.28 * math.sin(two_pi_f * 2.0 * i) * math.exp(-5.0 * t)
                    + 0.14 * math.sin(two_pi_f * 3.0 * i) * math.exp(-7.0 * t)
                )
            elif is_rhodes:
                # Bell tine + warm fundamental
                val = 0.78 * math.sin(two_pi_f * i) + 0.22 * math.sin(two_pi_f * 3.0 * i) * math.exp(-8.0 * t)
            elif is_pad:
                # Detuned warm 808s synth pad
                val = (
                    0.50 * math.sin(two_pi_f * i)
                    + 0.30 * math.sin(two_pi_f * 1.004 * i)
                    + 0.25 * math.sin(two_pi_f * 0.5 * i)
                )
            else:
                # Jazzy acoustic piano timbre
                val = (
                    0.68 * math.sin(two_pi_f * i)
                    + 0.24 * math.sin(two_pi_f * 2.0 * i)
                    + 0.10 * math.sin(two_pi_f * 3.0 * i)
                )

            sample = val * env
            idx = start_idx + i
            buf_l[idx] += sample * gain_l
            buf_r[idx] += sample * gain_r

    peak = max(max((abs(x) for x in buf_l), default=1e-6), max((abs(x) for x in buf_r), default=1e-6), 1e-6)
    norm = min(1.0, 0.88 / peak)

    os.makedirs(os.path.dirname(path), exist_ok=True)
    with wave.open(path, "wb") as wf:
        wf.setnchannels(2)
        wf.setsampwidth(2)
        wf.setframerate(sr)
        frames = bytearray()
        for l, r in zip(buf_l, buf_r):
            il = max(-32767, min(32767, int(l * norm * 32767.0)))
            ir = max(-32767, min(32767, int(r * norm * 32767.0)))
            frames.extend(struct.pack("<hh", il, ir))
        wf.writeframes(bytes(frames))


def generate_in_key_part(
    prompt: str,
    instrument: str,
    bars: int,
    bpm: float,
    key: str,
    scale: str,
    chords: Optional[List[str]] = None,
    out_dir: str = "",
) -> Dict[str, Any]:
    """Generate a key-and-chord-locked MIDI + WAV part for Berry."""
    bars = max(2, min(32, int(bars or 8)))
    bpm = max(50.0, min(220.0, float(bpm or 120.0)))
    key_pc = NOTE_TO_PC.get((key or "F").upper().replace("B", "B"), 5)
    scale_name = (scale or "minor").lower()
    scale_ivs = SCALE_INTERVALS.get(scale_name, SCALE_INTERVALS["minor"])

    # Determine instrument from prompt if user typed it directly
    p_low = (prompt or "").lower()
    inst = instrument or "Jazzy Piano Solo"
    if "guitar" in p_low:
        inst = "Soul Guitar Riff"
    elif "piano" in p_low or "jazz" in p_low:
        inst = "Jazzy Piano Solo"
    elif "rhodes" in p_low or "ep" in p_low:
        inst = "Neo-Soul Rhodes"
    elif "pad" in p_low or "synth" in p_low or "808" in p_low:
        inst = "808s Synth Pad"

    if not chords:
        chords = [f"{key}m7", f"{key}m9"] if scale_name == "minor" else [f"{key}maj7", f"{key}maj9"]

    rng = random.Random(hash((prompt, inst, bars, key, scale, tuple(chords))) & 0xFFFFFFFF)
    notes: List[Tuple[float, float, int, int]] = []

    is_guitar = "guitar" in inst.lower()
    is_pad = "pad" in inst.lower()
    is_jazz = "jazz" in inst.lower() or "piano" in inst.lower()

    for bar in range(bars):
        bar_start = bar * 4.0
        chord_sym = chords[bar % len(chords)]
        root_midi, chord_tones = parse_chord_symbol(chord_sym, base_octave=3 if is_pad else 4)

        # Left-hand / rhythm bed chord voicing
        if is_pad:
            for n in chord_tones:
                notes.append((bar_start, 3.9, n, 76))
            continue

        # Comping hits on beat 0 and syncopated 2.5
        for n in chord_tones[:4]:
            notes.append((bar_start, 1.8, n - 12 if is_jazz else n, 72))
            if bar % 2 == 1:
                notes.append((bar_start + 2.5, 1.2, n - 12 if is_jazz else n, 64))

        # Melodic solo / riff layer locked to scale + chord tones
        scale_pool = [60 + key_pc + iv for iv in scale_ivs] + [72 + key_pc + iv for iv in scale_ivs]
        if is_guitar:
            # Syncopated soulful 16th/8th guitar riff
            steps = [0.0, 0.75, 1.5, 2.0, 2.75, 3.25]
            for st in steps:
                if rng.random() < 0.78:
                    target = rng.choice(chord_tones if st in (0.0, 2.0) else scale_pool[:9])
                    dur = rng.choice([0.45, 0.75, 1.0])
                    notes.append((bar_start + st, dur, target, rng.randint(78, 108)))
                    # Occasional soulful double-stop
                    if rng.random() < 0.25:
                        notes.append((bar_start + st, dur, target + 7, rng.randint(68, 90)))
        else:
            # Swung jazzy piano / Rhodes solo with chromatic approach tones
            swing_grid = [0.0, 0.66, 1.0, 1.66, 2.0, 2.66, 3.0, 3.66]
            prev_note = chord_tones[-1] + 12
            for st in swing_grid:
                if rng.random() < 0.72:
                    if st in (0.0, 2.0):
                        target = rng.choice([c + 12 for c in chord_tones])
                    else:
                        # Stepwise jazz motion near previous note
                        candidates = [n for n in scale_pool if abs(n - prev_note) <= 4] or scale_pool
                        target = rng.choice(candidates)
                    dur = rng.choice([0.32, 0.58, 0.85])
                    notes.append((bar_start + st, dur, target, rng.randint(74, 110)))
                    prev_note = target

    if not out_dir:
        out_dir = os.path.join(os.path.dirname(__file__), "generated")
    os.makedirs(out_dir, exist_ok=True)
    stamp = int(time.time() * 1000)
    safe_slug = "".join(c if c.isalnum() else "_" for c in inst.lower()).strip("_")
    midi_path = os.path.join(out_dir, f"berry_{safe_slug}_{bars}bar_{stamp}.mid")
    wav_path = os.path.join(out_dir, f"berry_{safe_slug}_{bars}bar_{stamp}.wav")

    write_standard_midi(midi_path, notes, bpm)
    synthesize_preview_wav(wav_path, notes, bpm, bars, inst)

    return {
        "ok": True,
        "title": f"{bars}-Bar {inst}",
        "instrument": inst,
        "bars": bars,
        "bpm": bpm,
        "key": key,
        "scale": scale_name,
        "chords": chords,
        "note_count": len(notes),
        "midi_path": midi_path,
        "wav_path": wav_path,
        "engine": "berry-local",
    }


def dispatch_freestyle_mcp(
    prompt: str,
    bpm: float,
    key: str,
    scale: str,
    chords: Optional[List[str]] = None,
    generator: str = "mozart",
    project_id: Optional[str] = None,
    track_id: Optional[str] = None,
) -> Dict[str, Any]:
    """Dispatch a music generation prompt to Freestyle MCP (https://freestyle.audio/api/mcp).

    Requires FREESTYLE_MCP_TOKEN (OAuth 2.1 Bearer fst_at_...) in the environment.
    """
    import json
    import urllib.request

    token = os.environ.get("FREESTYLE_MCP_TOKEN", "").strip()
    url = os.environ.get("FREESTYLE_MCP_URL", "https://freestyle.audio/api/mcp").strip()
    pid = project_id or os.environ.get("FREESTYLE_PROJECT_ID", "").strip()
    tid = track_id or os.environ.get("FREESTYLE_TRACK_ID", "").strip()

    chord_txt = f" over chords {' - '.join(chords)}" if chords else ""
    full_cmd = f"{prompt} in {key} {scale} at {bpm:.0f} BPM{chord_txt}"

    if not token:
        return {
            "ok": False,
            "configured": False,
            "engine": "freestyle-mcp",
            "command": full_cmd,
            "error": "Set FREESTYLE_MCP_TOKEN (fst_at_...) to enable live Freestyle MCP dispatch.",
        }

    args: Dict[str, Any] = {"command": full_cmd}
    if pid:
        args["project_id"] = pid
    if tid:
        args["track_id"] = tid
    if generator and generator != "mozart":
        args["generator"] = generator

    rpc_body = {
        "jsonrpc": "2.0",
        "id": int(time.time()),
        "method": "tools/call",
        "params": {"name": "mozart_ai_command", "arguments": args},
    }
    req = urllib.request.Request(
        url,
        data=json.dumps(rpc_body).encode("utf-8"),
        headers={
            "Authorization": f"Bearer {token}",
            "Content-Type": "application/json",
            "Accept": "application/json",
        },
        method="POST",
    )
    try:
        with urllib.request.urlopen(req, timeout=20) as resp:
            data = json.loads(resp.read().decode("utf-8"))
        return {"ok": True, "configured": True, "engine": "freestyle-mcp", "command": full_cmd, "response": data}
    except Exception as exc:
        return {"ok": False, "configured": True, "engine": "freestyle-mcp", "command": full_cmd, "error": str(exc)}


def dispatch_suno_api(
    prompt: str,
    bpm: float,
    key: str,
    scale: str,
    chords: Optional[List[str]] = None,
) -> Dict[str, Any]:
    """Dispatch an instrumental/riff generation prompt to a configured Suno API endpoint."""
    import json
    import urllib.request

    api_url = os.environ.get("SUNO_API_URL", "").strip()
    api_key = os.environ.get("SUNO_API_KEY", "").strip()
    chord_txt = f", chords {' '.join(chords)}" if chords else ""
    styled_prompt = f"{prompt}, {key} {scale}, {bpm:.0f} BPM{chord_txt}, instrumental stem"

    if not api_url or not api_key:
        return {
            "ok": False,
            "configured": False,
            "engine": "suno",
            "prompt": styled_prompt,
            "error": "Set SUNO_API_URL and SUNO_API_KEY (or FREESTYLE_MCP_TOKEN with 'with suno') to enable live Suno dispatch.",
        }

    req = urllib.request.Request(
        api_url,
        data=json.dumps({"prompt": styled_prompt, "make_instrumental": True}).encode("utf-8"),
        headers={"Authorization": f"Bearer {api_key}", "Content-Type": "application/json"},
        method="POST",
    )
    try:
        with urllib.request.urlopen(req, timeout=20) as resp:
            data = json.loads(resp.read().decode("utf-8"))
        return {"ok": True, "configured": True, "engine": "suno", "prompt": styled_prompt, "response": data}
    except Exception as exc:
        return {"ok": False, "configured": True, "engine": "suno", "prompt": styled_prompt, "error": str(exc)}

