#!/usr/bin/env python3
"""Berry Plugin Companion Server (127.0.0.1:8788).

Runs alongside Berry's existing mcp-hub (8080/8081), Berry Ear (8082),
and Pro Tools PTSL (31416). Connects the live Berry AAX/VST3/AU plugin
to natural-language vocal Sonic Memory prompts, live audio key/chord
detection, in-key riff/solo generation, and MCP live-parameter control.
"""

from __future__ import annotations

import os
import threading
from typing import Any, Dict, List, Optional

from fastapi import FastAPI
from pydantic import BaseModel
import uvicorn

from sonic_memories import SONIC_MEMORIES, list_memories, resolve_vocal_prompt
from audio_analysis import analyze_wav_file, query_berry_ear
from riff_engine import generate_in_key_part, dispatch_freestyle_mcp, dispatch_suno_api


app = FastAPI(title="Berry Plugin Companion", version="1.1.0")

# Thread-safe live state shared between the AAX/VST3 plugin and Berry MCP tools
_state_lock = threading.Lock()
_live_state: Dict[str, Any] = {
    "revision": 0,
    "preset_name": "Pinocchio Arena",
    "params": dict(SONIC_MEMORIES["pinocchio_arena"]["params"]),
    "session": {
        "bpm": 120.0,
        "key": "F",
        "scale": "minor",
        "chords": ["Fm7", "Dbmaj7", "Abmaj7", "Eb"],
    },
    "latest_part": None,
}


class VocalPromptRequest(BaseModel):
    prompt: str
    bpm: float = 120.0
    key: str = "F"
    scale: str = "minor"


class PushParamsRequest(BaseModel):
    preset_name: str = "Berry MCP"
    params: Dict[str, Any]


class AnalyzeTapRequest(BaseModel):
    wav_path: str
    host_bpm: float = 120.0


class GenerateRiffRequest(BaseModel):
    prompt: str = "8-bar jazzy piano solo"
    instrument: str = "Jazzy Piano Solo"
    bars: int = 8
    bpm: float = 120.0
    key: str = "F"
    scale: str = "minor"
    chords: Optional[List[str]] = None
    engine: str = "auto"  # auto | berry-local | freestyle-mcp | suno


@app.get("/health")
def health() -> Dict[str, Any]:
    return {"ok": True, "service": "berry-plugin-companion", "port": 8788}


@app.get("/api/memories")
def get_memories() -> Dict[str, Any]:
    return {"ok": True, "memories": list_memories()}


@app.post("/api/prompt-vocal")
def prompt_vocal(req: VocalPromptRequest) -> Dict[str, Any]:
    res = resolve_vocal_prompt(req.prompt)
    with _state_lock:
        _live_state["revision"] += 1
        _live_state["preset_name"] = res["name"]
        _live_state["params"] = dict(res["params"])
        _live_state["session"]["bpm"] = req.bpm
        _live_state["session"]["key"] = req.key
        _live_state["session"]["scale"] = req.scale
    return res


@app.post("/api/push-params")
def push_params(req: PushParamsRequest) -> Dict[str, Any]:
    with _state_lock:
        merged = dict(_live_state["params"])
        merged.update(req.params)
        _live_state["revision"] += 1
        _live_state["preset_name"] = req.preset_name
        _live_state["params"] = merged
        return {
            "ok": True,
            "revision": _live_state["revision"],
            "preset_name": _live_state["preset_name"],
            "params": merged,
        }


@app.get("/api/live-state")
def get_live_state(since: int = 0) -> Dict[str, Any]:
    with _state_lock:
        return {
            "ok": True,
            "changed": _live_state["revision"] > since,
            "revision": _live_state["revision"],
            "preset_name": _live_state["preset_name"],
            "params": _live_state["params"],
            "session": _live_state["session"],
            "latest_part": _live_state["latest_part"],
        }


@app.post("/api/ear-sync")
def ear_sync(seconds: int = 16) -> Dict[str, Any]:
    """Pull live Essentia key/BPM/chords directly from Berry Ear on TCP port 8082."""
    ear_port = int(os.environ.get("BERRY_EAR_PORT", "8082"))
    res = query_berry_ear(port=ear_port, seconds=seconds)
    if res.get("ok"):
        with _state_lock:
            _live_state["session"] = {
                "bpm": res["bpm"],
                "key": res["key"],
                "scale": res["scale"],
                "chords": res["chords"],
            }
    return res


@app.post("/api/analyze-tap")
def analyze_tap(req: AnalyzeTapRequest) -> Dict[str, Any]:
    # Try Berry Ear (8082) first if running, then fall back to local WAV tap analysis
    ear_port = int(os.environ.get("BERRY_EAR_PORT", "8082"))
    ear_res = query_berry_ear(port=ear_port, seconds=16, timeout=0.45)
    if ear_res.get("ok"):
        with _state_lock:
            _live_state["session"] = {
                "bpm": ear_res["bpm"],
                "key": ear_res["key"],
                "scale": ear_res["scale"],
                "chords": ear_res["chords"],
            }
        return ear_res

    if not os.path.isfile(req.wav_path):
        return {"ok": False, "error": f"WAV file not found: {req.wav_path}"}
    res = analyze_wav_file(req.wav_path, host_bpm=req.host_bpm)
    if res.get("ok"):
        with _state_lock:
            _live_state["session"] = {
                "bpm": res["bpm"],
                "key": res["key"],
                "scale": res["scale"],
                "chords": res["chords"],
            }
    return res


@app.post("/api/generate-riff")
def generate_riff(req: GenerateRiffRequest) -> Dict[str, Any]:
    with _state_lock:
        chords = req.chords or _live_state["session"].get("chords")

    external_meta = None
    if req.engine == "freestyle-mcp" or (req.engine == "auto" and os.environ.get("FREESTYLE_MCP_TOKEN")):
        external_meta = dispatch_freestyle_mcp(
            prompt=req.prompt, bpm=req.bpm, key=req.key, scale=req.scale, chords=chords
        )
    elif req.engine == "suno" or (req.engine == "auto" and os.environ.get("SUNO_API_URL")):
        external_meta = dispatch_suno_api(
            prompt=req.prompt, bpm=req.bpm, key=req.key, scale=req.scale, chords=chords
        )

    # Always also render an instant local MIDI + WAV so the producer never stalls
    res = generate_in_key_part(
        prompt=req.prompt,
        instrument=req.instrument,
        bars=req.bars,
        bpm=req.bpm,
        key=req.key,
        scale=req.scale,
        chords=chords,
    )
    if external_meta is not None:
        res["external_dispatch"] = external_meta
        if external_meta.get("ok"):
            res["engine"] = f"berry-local + {external_meta['engine']}"

    if res.get("ok"):
        with _state_lock:
            _live_state["latest_part"] = res
    return res


if __name__ == "__main__":
    port = int(os.environ.get("BERRY_COMPANION_PORT", "8788"))
    uvicorn.run(app, host="127.0.0.1", port=port, log_level="info")
