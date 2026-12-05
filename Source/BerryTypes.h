#pragma once
#include <JuceHeader.h>
#include <array>
#include <vector>

namespace berry
{

// Parameter IDs (all automatable in Pro Tools AAX & FL Studio VST3/AU)
namespace ParamID
{
    inline constexpr const char* momentMix     = "momentMix";     // 0..1 global morph
    inline constexpr const char* drive         = "drive";         // 0..1 vocal strain / saturation
    inline constexpr const char* airBoost      = "airBoost";      // 0..1 crisp top-end sheen
    inline constexpr const char* filterHp      = "filterHp";      // 20..2000 Hz
    inline constexpr const char* filterLp      = "filterLp";      // 800..20000 Hz
    inline constexpr const char* flutter       = "flutter";       // 0..1 tape / pitch wobble
    inline constexpr const char* chorusMix     = "chorusMix";     // 0..1 stereo doubler / formant-texture
    inline constexpr const char* stereoWidth   = "stereoWidth";   // 0..2 stereo spread
    inline constexpr const char* reverbSize    = "reverbSize";    // 0..1 room/arena size
    inline constexpr const char* reverbDamp    = "reverbDamp";    // 0..1 dark/bright damping
    inline constexpr const char* reverbMix     = "reverbMix";     // 0..1 reverb wet
    inline constexpr const char* delayMix      = "delayMix";      // 0..1 rhythmic delay throw
    inline constexpr const char* delayFeedback = "delayFeedback"; // 0..0.85
    inline constexpr const char* delaySyncDiv  = "delaySyncDiv";  // 0=1/8, 1=1/4, 2=3/8 dotted, 3=1/2
    inline constexpr const char* outputGain    = "outputGain";    // -12..+12 dB
}

struct VocalFXParams
{
    float momentMix     = 0.75f;
    float drive         = 0.20f;
    float airBoost      = 0.30f;
    float filterHp      = 80.0f;
    float filterLp      = 18000.0f;
    float flutter       = 0.05f;
    float chorusMix     = 0.25f;
    float stereoWidth   = 1.15f;
    float reverbSize    = 0.55f;
    float reverbDamp    = 0.45f;
    float reverbMix     = 0.28f;
    float delayMix      = 0.15f;
    float delayFeedback = 0.30f;
    int   delaySyncDiv  = 1;      // 1/4 note
    float outputGain    = 0.0f;
};

struct SonicMemoryPreset
{
    juce::String id;
    juce::String name;
    juce::String eraTag;
    juce::String description;
    VocalFXParams params;
};

inline std::vector<SonicMemoryPreset> getBuiltInSonicMemories()
{
    return {
        {
            "pinocchio_arena",
            "Pinocchio Arena",
            "808s Live Strain",
            "Raw live vocal strain, mid-forward bite, and massive stadium hall tail (pair after hard Auto-Tune).",
            { 0.85f, 0.58f, 0.42f, 160.0f, 11500.0f, 0.12f, 0.22f, 1.35f, 0.94f, 0.38f, 0.58f, 0.26f, 0.42f, 1, -0.5f }
        },
        {
            "blame_game_outro",
            "Blame Game Outro",
            "Lo-Fi Formant Drift",
            "Telephone band-pass sweep, swirling stereo chorus, tape flutter, and haunted outro echo.",
            { 0.90f, 0.38f, 0.10f, 420.0f, 3200.0f, 0.62f, 0.68f, 1.65f, 0.72f, 0.68f, 0.44f, 0.36f, 0.52f, 2, 0.5f }
        },
        {
            "808s_heartbreak",
            "808s Cold Hall",
            "Minimal Dark Plate",
            "Icy high-passed vocal clarity with dark cavernous plate reverb and controlled stereo width.",
            { 0.78f, 0.18f, 0.50f, 120.0f, 16000.0f, 0.08f, 0.18f, 1.25f, 0.82f, 0.62f, 0.46f, 0.20f, 0.35f, 1, 0.0f }
        },
        {
            "tpain_good_life",
            "Good Life Gloss",
            "T-Pain Bright Stack",
            "Glossy, wide chorus-doubled vocal sheen with crisp top-end air and tight slap/plate.",
            { 0.80f, 0.14f, 0.72f, 100.0f, 19500.0f, 0.06f, 0.52f, 1.50f, 0.42f, 0.25f, 0.24f, 0.18f, 0.24f, 0, 0.5f }
        },
        {
            "tpain_stripper",
            "Club Wet Throw",
            "T-Pain Moody Plate",
            "Warm low-mid body, lush wet club plate, and rhythmic dotted delay throws.",
            { 0.82f, 0.22f, 0.38f, 85.0f, 15000.0f, 0.14f, 0.44f, 1.40f, 0.74f, 0.50f, 0.42f, 0.34f, 0.46f, 2, 0.0f }
        },
        {
            "clean_air",
            "Clean Studio Air",
            "Subtle Polish",
            "Transparent vocal air, subtle width, and tight room glue.",
            { 0.45f, 0.06f, 0.45f, 75.0f, 20000.0f, 0.0f, 0.12f, 1.08f, 0.30f, 0.40f, 0.14f, 0.08f, 0.18f, 1, 0.0f }
        }
    };
}

struct SessionContext
{
    double bpm = 120.0;
    juce::String key = "F";
    juce::String scale = "minor";
    juce::StringArray chords { "Fm7", "Dbmaj7", "Abmaj7", "Eb" };
    bool detectedFromAudio = false;
};

struct GeneratedPart
{
    bool valid = false;
    juce::String title;
    juce::String prompt;
    juce::String instrument;
    juce::String keySummary;
    int bars = 8;
    juce::File midiFile;
    juce::File wavFile;
    juce::String sourceEngine; // "berry-local", "freestyle-mcp", "suno"
};

} // namespace berry
