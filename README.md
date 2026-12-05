# Berry — In-Session Vocal Sonic Memory FX & In-Key Riff Companion (`AAX` + `VST3` + `AU`)

The native DAW plugin & local MCP companion extension for the **Berry** ecosystem — built with **C++ / JUCE 8** to run directly inside **Pro Tools Developer (`AAX`)** and **FL Studio (`VST3` / `AU`)** right alongside your **Antares Auto-Tune** and **Waves** chains.

---

## What Berry Plugin Adds to Your Session

### 1. Vocal Sonic Memory FX (`VOCAL MEMORY` tab)
Insert **Berry** directly after Antares Auto-Tune and Waves on your vocal track. Prompt a musical reference or energy in plain English — either inside the plugin or from Claude/ChatGPT/Antigravity via Berry MCP:
- **Pinocchio Arena** (*Kanye — "Pinocchio Story"*): raw live vocal strain saturation, mid-forward bite, and massive stadium hall reverb.
- **Blame Game Outro** (*Kanye — "Blame Game" feat. John Legend*): telephone band-pass sweep, swirling stereo chorus, tape flutter, and haunted outro echo.
- **808s Cold Hall** (*"808s & Heartbreak"*): icy clarity with dark cavernous plate reverb.
- **Good Life Gloss** (*T-Pain — "Good Life"*): glossy, wide chorus-doubled sheen with crisp top-end air.
- **Club Wet Throw** (*T-Pain — "I'm in Love with a Stripper"*): warm body, lush club plate, and rhythmic dotted delay throws.
- **Automatable `MOMENT` Morph Knob**: ride 0–100% in Pro Tools Touch/Latch or FL Studio Automation Clips for seamless outro breakdowns.

### 2. In-Key Riffs & Solos (`IN-KEY RIFFS & SOLOS` tab)
Never leave your DAW or break creative flow when a track needs an extra musical layer:
- Hit **CAPTURE 8s** while your song plays — Berry's lock-free `LiveAudioTap` analyzes your track's **BPM, Key, Scale, and Chord Progression**.
- Prompt an **8-bar jazzy piano solo**, **8-bar soulful guitar riff**, **808s synth pad**, or **Neo-Soul Rhodes** locked to your exact song key and chords.
- Hit **AUDITION** right inside your session, then **DRAG MIDI TO DAW** or **DRAG WAV TO DAW** straight onto your Pro Tools timeline or FL Studio Playlist/Piano Roll.

### 3. Seamless Fit With Your Existing Berry Stack
Port layout is strictly isolated so every Berry service runs cleanly side-by-side:
| Service | Port / Protocol |
|---|---|
| Berry `mcp-hub` | `8080` (WS) / `8081` (TCP) |
| Berry `ear.py` | `8082` |
| Pro Tools `pro-tools-ptsl` | `31416` (gRPC) |
| **Berry Plugin Companion** | **`8788` (HTTP)** + **`mcp_server.py` (stdio MCP)** |

---

## Building the Plugin

### macOS (Pro Tools Developer AAX + FL Studio VST3 / AU)
```bash
# With your Avid AAX SDK (builds Berry.aaxplugin + Berry.vst3 + Berry.component):
export AAX_SDK_PATH="/path/to/AAX_SDK"
./build_macos.sh

# Without AAX SDK (builds VST3 + AU + Standalone):
./build_macos.sh
```

### Windows (Pro Tools Developer AAX + FL Studio VST3)
```powershell
.\build_windows.ps1 -AaxSdkPath "C:\Path\To\AAX_SDK"
```

---

## Running the Local Companion & Connecting Berry MCP

```bash
cd companion
./setup.sh   # one-time venv install
./run.sh     # starts http://127.0.0.1:8788
```

Add `berry-plugin` to your `berry-mcp-config.json` or `claude_desktop_config.json` alongside `mcp-hub` and `pro-tools-ptsl`:
```json
{
  "mcpServers": {
    "berry-plugin": {
      "command": "/path/to/berry-plugin/companion/.venv/bin/python",
      "args": ["/path/to/berry-plugin/companion/mcp_server.py"]
    }
  }
}
```

Then ask your assistant while Pro Tools or FL Studio is open:
> *"Make my vocal sound like the end of Pinocchio Story"*  
> *"Give me an 8-bar jazzy piano solo in the same key as this track"*
