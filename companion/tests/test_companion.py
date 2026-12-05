"""Automated verification tests for Berry Plugin Companion."""

import math
import os
import struct
import sys
import wave

sys.path.insert(0, os.path.dirname(os.path.dirname(__file__)))

from sonic_memories import list_memories, resolve_vocal_prompt
from audio_analysis import analyze_wav_file
from riff_engine import generate_in_key_part


def _write_test_chord_wav(path: str, sr: int = 22050, duration: float = 2.0) -> None:
    # Synthesize an F minor triad (F3, Ab3, C4) so key detector has clear harmonic content
    freqs = [174.61, 207.65, 261.63]
    n = int(sr * duration)
    frames = bytearray()
    for i in range(n):
        t = i / sr
        val = sum(math.sin(2.0 * math.pi * f * t) for f in freqs) / len(freqs)
        frames.extend(struct.pack("<h", int(val * 16000)))
    with wave.open(path, "wb") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(sr)
        wf.writeframes(bytes(frames))


def test_list_and_resolve_sonic_memories():
    mems = list_memories()
    assert len(mems) >= 6

    p1 = resolve_vocal_prompt("Kanye on Pinocchio Story")
    assert p1["ok"] is True
    assert p1["id"] == "pinocchio_arena"
    assert p1["params"]["reverbSize"] > 0.9

    p2 = resolve_vocal_prompt("end of Blame Game outro darker")
    assert p2["id"] == "blame_game_outro"
    assert p2["params"]["filterLp"] < 3200.0

    p3 = resolve_vocal_prompt("T-Pain on Good Life brighter")
    assert p3["id"] == "tpain_good_life"
    assert p3["params"]["airBoost"] >= 0.72

    p4 = resolve_vocal_prompt("I'm in Love with a Stripper")
    assert p4["id"] == "tpain_stripper"


def test_audio_analysis_detects_key_and_chords(tmp_path):
    wav_path = str(tmp_path / "f_minor_test.wav")
    _write_test_chord_wav(wav_path)
    res = analyze_wav_file(wav_path, host_bpm=92.0)
    assert res["ok"] is True
    assert res["bpm"] == 92.0
    assert res["key"] in ("F", "Ab")  # F minor or relative Ab major
    assert len(res["chords"]) == 4


def test_generate_in_key_piano_and_guitar(tmp_path):
    out_dir = str(tmp_path / "gen")

    piano = generate_in_key_part(
        prompt="8-bar jazzy piano solo",
        instrument="Jazzy Piano Solo",
        bars=8,
        bpm=96.0,
        key="F",
        scale="minor",
        chords=["Fm7", "Dbmaj7", "Abmaj7", "Eb"],
        out_dir=out_dir,
    )
    assert piano["ok"] is True
    assert os.path.isfile(piano["midi_path"])
    assert os.path.isfile(piano["wav_path"])
    assert os.path.getsize(piano["midi_path"]) > 100
    assert os.path.getsize(piano["wav_path"]) > 10000

    guitar = generate_in_key_part(
        prompt="8-bar soulful guitar riff",
        instrument="Soul Guitar Riff",
        bars=8,
        bpm=118.0,
        key="Eb",
        scale="minor",
        chords=["Ebm7", "Bmaj7", "Gbmaj7", "Db"],
        out_dir=out_dir,
    )
    assert guitar["ok"] is True
    assert os.path.isfile(guitar["midi_path"])
    assert os.path.isfile(guitar["wav_path"])


def test_ear_and_external_dispatch_graceful_fallback():
    from audio_analysis import query_berry_ear
    from riff_engine import dispatch_freestyle_mcp, dispatch_suno_api

    ear = query_berry_ear(port=19999, timeout=0.2)
    assert ear["ok"] is False

    fs = dispatch_freestyle_mcp("8-bar jazzy piano solo", 96.0, "F", "minor", ["Fm7", "Dbmaj7"])
    assert fs["configured"] is False
    assert "Fm7" in fs["command"]

    suno = dispatch_suno_api("8-bar soulful guitar riff", 118.0, "Eb", "minor", ["Ebm7"])
    assert suno["configured"] is False
    assert "Ebm7" in suno["prompt"]

