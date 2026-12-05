#!/usr/bin/env python3
"""Berry Plugin MCP Server (stdio).

Add this server to your berry-mcp-config.json or claude_desktop_config.json
alongside Berry's mcp-hub and pro-tools-ptsl to control the live Berry
AAX / VST3 / AU plugin directly from Claude, ChatGPT, or Antigravity.

Tools exposed:
  - list_sonic_memories
  - apply_sonic_memory       (e.g. "Kanye on Pinocchio Story", "Blame Game outro", "T-Pain Good Life")
  - set_berry_vocal_params   (fine-tune live knobs on the Berry plugin)
  - get_berry_session_state  (read detected BPM/Key/Chords and active FX from the plugin)
  - generate_in_key_part     (e.g. "8-bar jazzy piano solo" or "8-bar guitar riff" -> MIDI + WAV)
"""

from __future__ import annotations

import json
import os
import urllib.request
from typing import Any, Dict, List, Optional

from mcp.server.fastmcp import FastMCP

from sonic_memories import list_memories, resolve_vocal_prompt
from riff_engine import generate_in_key_part

COMPANION_URL = os.environ.get("BERRY_COMPANION_URL", "http://127.0.0.1:8788")

mcp = FastMCP("berry-plugin")


def _http_json(method: str, path: str, payload: Optional[Dict[str, Any]] = None) -> Optional[Dict[str, Any]]:
    url = f"{COMPANION_URL}{path}"
    data = json.dumps(payload).encode("utf-8") if payload is not None else None
    req = urllib.request.Request(
        url,
        data=data,
        headers={"Content-Type": "application/json"},
        method=method,
    )
    try:
        with urllib.request.urlopen(req, timeout=5) as resp:
            return json.loads(resp.read().decode("utf-8"))
    except Exception:
        return None


@mcp.tool()
def list_sonic_memories() -> str:
    """List all built-in Berry Vocal Sonic Memories (Kanye 808s/Pinocchio/Blame Game, T-Pain, etc.)."""
    return json.dumps({"ok": True, "memories": list_memories()}, indent=2)


@mcp.tool()
def apply_sonic_memory(prompt: str) -> str:
    """Summon a vocal sonic memory on the live Berry AAX/VST3 plugin in Pro Tools or FL Studio.

    Examples:
      - "Kanye on Pinocchio Story"
      - "end of Blame Game outro"
      - "T-Pain on Good Life, brighter and wider"
      - "T-Pain I'm in Love with a Stripper"
    """
    live = _http_json("POST", "/api/prompt-vocal", {"prompt": prompt})
    if live and live.get("ok"):
        live["pushed_to_live_plugin"] = True
        return json.dumps(live, indent=2)

    # Fallback if companion HTTP daemon isn't running yet
    res = resolve_vocal_prompt(prompt)
    res["pushed_to_live_plugin"] = False
    res["note"] = "Start companion/run.sh so the live AAX/VST3 plugin receives parameter pushes automatically."
    return json.dumps(res, indent=2)


@mcp.tool()
def set_berry_vocal_params(
    momentMix: Optional[float] = None,
    drive: Optional[float] = None,
    airBoost: Optional[float] = None,
    filterHp: Optional[float] = None,
    filterLp: Optional[float] = None,
    flutter: Optional[float] = None,
    chorusMix: Optional[float] = None,
    stereoWidth: Optional[float] = None,
    reverbSize: Optional[float] = None,
    reverbDamp: Optional[float] = None,
    reverbMix: Optional[float] = None,
    delayMix: Optional[float] = None,
    delayFeedback: Optional[float] = None,
    outputGain: Optional[float] = None,
    label: str = "Berry MCP Tweak",
) -> str:
    """Fine-tune specific DSP parameters on the live Berry plugin instance."""
    raw = {
        "momentMix": momentMix,
        "drive": drive,
        "airBoost": airBoost,
        "filterHp": filterHp,
        "filterLp": filterLp,
        "flutter": flutter,
        "chorusMix": chorusMix,
        "stereoWidth": stereoWidth,
        "reverbSize": reverbSize,
        "reverbDamp": reverbDamp,
        "reverbMix": reverbMix,
        "delayMix": delayMix,
        "delayFeedback": delayFeedback,
        "outputGain": outputGain,
    }
    updates = {k: v for k, v in raw.items() if v is not None}
    res = _http_json("POST", "/api/push-params", {"preset_name": label, "params": updates})
    if res:
        return json.dumps(res, indent=2)
    return json.dumps({"ok": False, "error": "Berry Companion not reachable on 127.0.0.1:8788", "updates": updates})


@mcp.tool()
def get_berry_session_state() -> str:
    """Get the current detected BPM, Key, Scale, Chords, and active Vocal Memory from Berry."""
    state = _http_json("GET", "/api/live-state")
    if state:
        return json.dumps(state, indent=2)
    return json.dumps({"ok": False, "error": "Berry Companion not running on 127.0.0.1:8788"})


@mcp.tool()
def sync_from_berry_ear(seconds: int = 16) -> str:
    """Pull live Essentia Key, BPM, Scale, and Chords from Berry Ear (port 8082) into Berry Plugin."""
    res = _http_json("POST", f"/api/ear-sync?seconds={int(seconds)}")
    if res:
        return json.dumps(res, indent=2)
    return json.dumps({"ok": False, "error": "Berry Companion not running on 127.0.0.1:8788"})


@mcp.tool()
def generate_in_key_part(
    prompt: str,
    instrument: str = "Jazzy Piano Solo",
    bars: int = 8,
    bpm: Optional[float] = None,
    key: Optional[str] = None,
    scale: Optional[str] = None,
    chords: Optional[List[str]] = None,
    engine: str = "auto",
) -> str:
    """Generate a key-and-chord-locked musical part (MIDI + WAV) ready to drag into Pro Tools or FL Studio.

    engine: "auto" | "berry-local" | "freestyle-mcp" | "suno"
    """
    state = _http_json("GET", "/api/live-state") or {}
    session = state.get("session", {})
    use_bpm = bpm or session.get("bpm", 120.0)
    use_key = key or session.get("key", "F")
    use_scale = scale or session.get("scale", "minor")
    use_chords = chords or session.get("chords")

    live = _http_json(
        "POST",
        "/api/generate-riff",
        {
            "prompt": prompt,
            "instrument": instrument,
            "bars": bars,
            "bpm": use_bpm,
            "key": use_key,
            "scale": use_scale,
            "chords": use_chords,
            "engine": engine,
        },
    )
    if live:
        return json.dumps(live, indent=2)

    local = generate_in_key_part(
        prompt=prompt,
        instrument=instrument,
        bars=bars,
        bpm=use_bpm,
        key=use_key,
        scale=use_scale,
        chords=use_chords,
    )
    return json.dumps(local, indent=2)


if __name__ == "__main__":
    mcp.run()
