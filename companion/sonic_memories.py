"""Berry Sonic Memories — Prompt-to-Vocal-FX DSP parameter engine.

Maps musical references and natural-language energy prompts (e.g.
"Kanye on Pinocchio Story", "Blame Game outro", "T-Pain on Good Life",
"I'm in Love with a Stripper") into exact real-time Berry AAX/VST3 DSP parameters.
"""

from __future__ import annotations

import copy
from typing import Any, Dict, List, Tuple


SONIC_MEMORIES: Dict[str, Dict[str, Any]] = {
    "pinocchio_arena": {
        "id": "pinocchio_arena",
        "name": "Pinocchio Arena",
        "era_tag": "808s Live Strain",
        "keywords": ["pinocchio", "arena", "stadium", "live", "raw", "strain", "scream", "emotional"],
        "explanation": (
            "Raw live vocal strain saturation, mid-forward bite, and massive stadium hall tail. "
            "Pair right after hard Antares Auto-Tune."
        ),
        "params": {
            "momentMix": 0.85,
            "drive": 0.58,
            "airBoost": 0.42,
            "filterHp": 160.0,
            "filterLp": 11500.0,
            "flutter": 0.12,
            "chorusMix": 0.22,
            "stereoWidth": 1.35,
            "reverbSize": 0.94,
            "reverbDamp": 0.38,
            "reverbMix": 0.58,
            "delayMix": 0.26,
            "delayFeedback": 0.42,
            "delaySyncDiv": 1,
            "outputGain": -0.5,
        },
    },
    "blame_game_outro": {
        "id": "blame_game_outro",
        "name": "Blame Game Outro",
        "era_tag": "Lo-Fi Formant Drift",
        "keywords": ["blame game", "blame", "outro", "john legend", "telephone", "lofi", "lo-fi", "formant", "vocoder", "swirl"],
        "explanation": (
            "Telephone band-pass sweep, swirling stereo chorus, tape flutter, and haunted outro echo. "
            "Automate MOMENT from 0% to 90% over the last 8 bars."
        ),
        "params": {
            "momentMix": 0.90,
            "drive": 0.38,
            "airBoost": 0.10,
            "filterHp": 420.0,
            "filterLp": 3200.0,
            "flutter": 0.62,
            "chorusMix": 0.68,
            "stereoWidth": 1.65,
            "reverbSize": 0.72,
            "reverbDamp": 0.68,
            "reverbMix": 0.44,
            "delayMix": 0.36,
            "delayFeedback": 0.52,
            "delaySyncDiv": 2,
            "outputGain": 0.5,
        },
    },
    "808s_heartbreak": {
        "id": "808s_heartbreak",
        "name": "808s Cold Hall",
        "era_tag": "Minimal Dark Plate",
        "keywords": ["808", "808s", "heartbreak", "cold", "kanye", "minimal", "dark plate", "say you will", "welcome to heartbreak"],
        "explanation": (
            "Icy high-passed vocal clarity with dark cavernous plate reverb and controlled stereo width."
        ),
        "params": {
            "momentMix": 0.78,
            "drive": 0.18,
            "airBoost": 0.50,
            "filterHp": 120.0,
            "filterLp": 16000.0,
            "flutter": 0.08,
            "chorusMix": 0.18,
            "stereoWidth": 1.25,
            "reverbSize": 0.82,
            "reverbDamp": 0.62,
            "reverbMix": 0.46,
            "delayMix": 0.20,
            "delayFeedback": 0.35,
            "delaySyncDiv": 1,
            "outputGain": 0.0,
        },
    },
    "tpain_good_life": {
        "id": "tpain_good_life",
        "name": "Good Life Gloss",
        "era_tag": "T-Pain Bright Stack",
        "keywords": ["good life", "gloss", "bright", "stack", "pop", "anthem", "t-pain", "tpain", "buy u a drank"],
        "explanation": (
            "Glossy, wide chorus-doubled vocal sheen with crisp top-end air and tight slap/plate."
        ),
        "params": {
            "momentMix": 0.80,
            "drive": 0.14,
            "airBoost": 0.72,
            "filterHp": 100.0,
            "filterLp": 19500.0,
            "flutter": 0.06,
            "chorusMix": 0.52,
            "stereoWidth": 1.50,
            "reverbSize": 0.42,
            "reverbDamp": 0.25,
            "reverbMix": 0.24,
            "delayMix": 0.18,
            "delayFeedback": 0.24,
            "delaySyncDiv": 0,
            "outputGain": 0.5,
        },
    },
    "tpain_stripper": {
        "id": "tpain_stripper",
        "name": "Club Wet Throw",
        "era_tag": "T-Pain Moody Plate",
        "keywords": ["stripper", "club", "wet", "moody", "throw", "late night", "bartender", "r&b"],
        "explanation": (
            "Warm low-mid body, lush wet club plate, and rhythmic dotted delay throws."
        ),
        "params": {
            "momentMix": 0.82,
            "drive": 0.22,
            "airBoost": 0.38,
            "filterHp": 85.0,
            "filterLp": 15000.0,
            "flutter": 0.14,
            "chorusMix": 0.44,
            "stereoWidth": 1.40,
            "reverbSize": 0.74,
            "reverbDamp": 0.50,
            "reverbMix": 0.42,
            "delayMix": 0.34,
            "delayFeedback": 0.46,
            "delaySyncDiv": 2,
            "outputGain": 0.0,
        },
    },
    "clean_air": {
        "id": "clean_air",
        "name": "Clean Studio Air",
        "era_tag": "Subtle Polish",
        "keywords": ["clean", "subtle", "dry", "air", "polish", "transparent"],
        "explanation": "Transparent vocal air, subtle width, and tight room glue.",
        "params": {
            "momentMix": 0.45,
            "drive": 0.06,
            "airBoost": 0.45,
            "filterHp": 75.0,
            "filterLp": 20000.0,
            "flutter": 0.0,
            "chorusMix": 0.12,
            "stereoWidth": 1.08,
            "reverbSize": 0.30,
            "reverbDamp": 0.40,
            "reverbMix": 0.14,
            "delayMix": 0.08,
            "delayFeedback": 0.18,
            "delaySyncDiv": 1,
            "outputGain": 0.0,
        },
    },
}


def _clamp(val: float, lo: float, hi: float) -> float:
    return max(lo, min(hi, val))


def list_memories() -> List[Dict[str, Any]]:
    return [
        {
            "id": m["id"],
            "name": m["name"],
            "era_tag": m["era_tag"],
            "explanation": m["explanation"],
        }
        for m in SONIC_MEMORIES.values()
    ]


def resolve_vocal_prompt(prompt: str) -> Dict[str, Any]:
    """Match a natural-language prompt to a base Sonic Memory and apply modifier tweaks."""
    text = (prompt or "").strip().lower()
    if text in SONIC_MEMORIES:
        base = copy.deepcopy(SONIC_MEMORIES[text])
        return {
            "ok": True,
            "id": base["id"],
            "name": base["name"],
            "era_tag": base["era_tag"],
            "explanation": base["explanation"],
            "params": base["params"],
        }

    # Score each memory by keyword hits (longer phrases weigh more)
    best_id = "808s_heartbreak"
    best_score = -1
    for mem_id, mem in SONIC_MEMORIES.items():
        score = 0
        for kw in mem["keywords"]:
            if kw in text:
                score += len(kw.split()) * 3 + len(kw)
        if score > best_score:
            best_score = score
            best_id = mem_id

    chosen = copy.deepcopy(SONIC_MEMORIES[best_id])
    p = chosen["params"]
    tweaks: List[str] = []

    # Natural-language modifier adjustments on top of the matched Sonic Memory
    if any(w in text for w in ["darker", "dark", "muffled", "underwater"]):
        p["filterLp"] = _clamp(p["filterLp"] * 0.55, 1400.0, 12000.0)
        p["reverbDamp"] = _clamp(p["reverbDamp"] + 0.20, 0.05, 0.95)
        tweaks.append("darker tone")
    if any(w in text for w in ["brighter", "crisp", "airy", "sparkle"]):
        p["airBoost"] = _clamp(p["airBoost"] + 0.25, 0.0, 1.0)
        p["filterLp"] = _clamp(max(p["filterLp"], 17500.0), 800.0, 20000.0)
        tweaks.append("extra air")
    if any(w in text for w in ["wetter", "huge", "drenched", "cavern", "hall"]):
        p["reverbSize"] = _clamp(p["reverbSize"] + 0.15, 0.05, 0.99)
        p["reverbMix"] = _clamp(p["reverbMix"] + 0.18, 0.0, 0.90)
        tweaks.append("bigger space")
    if any(w in text for w in ["drier", "less reverb", "tighter", "upfront"]):
        p["reverbMix"] = _clamp(p["reverbMix"] - 0.20, 0.0, 0.90)
        p["delayMix"] = _clamp(p["delayMix"] - 0.10, 0.0, 0.85)
        tweaks.append("tighter/drier")
    if any(w in text for w in ["phone", "radio", "megaphone", "filtered"]):
        p["filterHp"] = max(p["filterHp"], 450.0)
        p["filterLp"] = min(p["filterLp"], 2900.0)
        tweaks.append("bandpass filter")
    if any(w in text for w in ["gritty", "distort", "clip", "scream", "overdrive"]):
        p["drive"] = _clamp(p["drive"] + 0.25, 0.0, 1.0)
        tweaks.append("more vocal strain")
    if any(w in text for w in ["wider", "wide", "chorus", "double"]):
        p["chorusMix"] = _clamp(p["chorusMix"] + 0.22, 0.0, 1.0)
        p["stereoWidth"] = _clamp(p["stereoWidth"] + 0.25, 0.0, 2.0)
        tweaks.append("wider texture")
    if any(w in text for w in ["delay", "echo", "throw"]):
        p["delayMix"] = _clamp(p["delayMix"] + 0.18, 0.0, 0.85)
        p["delayFeedback"] = _clamp(p["delayFeedback"] + 0.12, 0.0, 0.78)
        tweaks.append("heavier delay throw")

    explanation = chosen["explanation"]
    if tweaks:
        explanation += f" Adjusted: {', '.join(tweaks)}."

    return {
        "ok": True,
        "id": chosen["id"],
        "name": chosen["name"],
        "era_tag": chosen["era_tag"],
        "explanation": explanation,
        "params": p,
    }
