#pragma once
#include <JuceHeader.h>
#include "BerryTypes.h"
#include <functional>

namespace berry
{

/**
 * Lightweight background HTTP client communicating with Berry Plugin Companion
 * running locally on http://127.0.0.1:8788 (keeps ports 8080/8081/8082/31416
 * free for Berry mcp-hub, Berry Ear, and Pro Tools PTSL).
 */
class BerryCompanionClient : private juce::Thread
{
public:
    static constexpr const char* kBaseUrl = "http://127.0.0.1:8788";

    BerryCompanionClient() : juce::Thread ("BerryCompanionClient") {}
    ~BerryCompanionClient() override { stopThread (1500); }

    bool checkHealthSync() const
    {
        juce::URL url (juce::String (kBaseUrl) + "/health");
        auto opts = juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress)
                        .withConnectionTimeoutMs (700);
        auto stream = url.createInputStream (opts);
        return stream != nullptr;
    }

    struct PromptVocalResult
    {
        bool ok = false;
        juce::String presetName;
        juce::String explanation;
        VocalFXParams params;
        juce::String error;
    };

    PromptVocalResult promptVocalSync (const juce::String& prompt, const SessionContext& ctx) const
    {
        PromptVocalResult res;
        auto body = new juce::DynamicObject();
        body->setProperty ("prompt", prompt);
        body->setProperty ("bpm", ctx.bpm);
        body->setProperty ("key", ctx.key);
        body->setProperty ("scale", ctx.scale);

        auto json = postJson ("/api/prompt-vocal", juce::var (body), 6000);
        if (! json.isObject() || ! static_cast<bool> (json.getProperty ("ok", false)))
        {
            res.error = json.isObject()
                ? json.getProperty ("error", "Companion offline — using built-in preset").toString()
                : "Berry Companion not running on 127.0.0.1:8788";
            return res;
        }

        res.ok = true;
        res.presetName = json.getProperty ("name", "Berry Memory").toString();
        res.explanation = json.getProperty ("explanation", "").toString();
        res.params = parseParams (json.getProperty ("params", juce::var()));
        return res;
    }

    struct AnalyzeResult
    {
        bool ok = false;
        SessionContext context;
        juce::String summary;
        juce::String error;
    };

    AnalyzeResult analyzeWavSync (const juce::File& wavFile, double hostBpm) const
    {
        AnalyzeResult res;
        auto body = new juce::DynamicObject();
        body->setProperty ("wav_path", wavFile.getFullPathName());
        body->setProperty ("host_bpm", hostBpm);

        auto json = postJson ("/api/analyze-tap", juce::var (body), 12000);
        if (! json.isObject() || ! static_cast<bool> (json.getProperty ("ok", false)))
        {
            res.error = "Could not analyze captured audio (is Berry Companion running?)";
            return res;
        }

        res.ok = true;
        res.context.bpm   = static_cast<double> (json.getProperty ("bpm", hostBpm));
        res.context.key   = json.getProperty ("key", "F").toString();
        res.context.scale = json.getProperty ("scale", "minor").toString();
        res.context.detectedFromAudio = true;
        res.summary = json.getProperty ("summary", "").toString();

        res.context.chords.clear();
        if (auto* arr = json.getProperty ("chords", juce::var()).getArray())
        {
            for (const auto& c : *arr)
                res.context.chords.add (c.toString());
        }
        return res;
    }

    struct RiffResult
    {
        bool ok = false;
        GeneratedPart part;
        juce::String error;
    };

    RiffResult generateRiffSync (const juce::String& prompt,
                                 const juce::String& instrument,
                                 int bars,
                                 const SessionContext& ctx) const
    {
        RiffResult res;
        auto body = new juce::DynamicObject();
        body->setProperty ("prompt", prompt);
        body->setProperty ("instrument", instrument);
        body->setProperty ("bars", bars);
        body->setProperty ("bpm", ctx.bpm);
        body->setProperty ("key", ctx.key);
        body->setProperty ("scale", ctx.scale);

        juce::Array<juce::var> chordArr;
        for (const auto& c : ctx.chords)
            chordArr.add (c);
        body->setProperty ("chords", chordArr);

        auto json = postJson ("/api/generate-riff", juce::var (body), 20000);
        if (! json.isObject() || ! static_cast<bool> (json.getProperty ("ok", false)))
        {
            res.error = json.isObject()
                ? json.getProperty ("error", "Riff generation failed").toString()
                : "Berry Companion offline on 127.0.0.1:8788";
            return res;
        }

        res.ok = true;
        res.part.valid = true;
        res.part.title = json.getProperty ("title", "Berry Part").toString();
        res.part.prompt = prompt;
        res.part.instrument = instrument;
        res.part.bars = bars;
        res.part.keySummary = ctx.key + " " + ctx.scale + " @ " + juce::String (juce::roundToInt (ctx.bpm)) + " BPM";
        res.part.midiFile = juce::File (json.getProperty ("midi_path", "").toString());
        res.part.wavFile  = juce::File (json.getProperty ("wav_path", "").toString());
        res.part.sourceEngine = json.getProperty ("engine", "berry-local").toString();
        return res;
    }

    struct LiveStatePoll
    {
        bool hasUpdate = false;
        int64_t revision = 0;
        juce::String presetName;
        VocalFXParams params;
    };

    LiveStatePoll pollLiveStateSync (int64_t lastRevision) const
    {
        LiveStatePoll out;
        juce::URL url (juce::String (kBaseUrl) + "/api/live-state?since=" + juce::String (lastRevision));
        auto opts = juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress)
                        .withConnectionTimeoutMs (500);
        auto stream = url.createInputStream (opts);
        if (stream == nullptr)
            return out;

        auto json = juce::JSON::parse (stream->readEntireStreamAsString());
        if (! json.isObject())
            return out;

        const int64_t rev = static_cast<int64_t> (json.getProperty ("revision", 0));
        if (rev > lastRevision)
        {
            out.hasUpdate = true;
            out.revision = rev;
            out.presetName = json.getProperty ("preset_name", "").toString();
            out.params = parseParams (json.getProperty ("params", juce::var()));
        }
        return out;
    }

    static VocalFXParams parseParams (const juce::var& v)
    {
        VocalFXParams p;
        if (! v.isObject())
            return p;
        p.momentMix     = static_cast<float> (v.getProperty ("momentMix", p.momentMix));
        p.drive         = static_cast<float> (v.getProperty ("drive", p.drive));
        p.airBoost      = static_cast<float> (v.getProperty ("airBoost", p.airBoost));
        p.filterHp      = static_cast<float> (v.getProperty ("filterHp", p.filterHp));
        p.filterLp      = static_cast<float> (v.getProperty ("filterLp", p.filterLp));
        p.flutter       = static_cast<float> (v.getProperty ("flutter", p.flutter));
        p.chorusMix     = static_cast<float> (v.getProperty ("chorusMix", p.chorusMix));
        p.stereoWidth   = static_cast<float> (v.getProperty ("stereoWidth", p.stereoWidth));
        p.reverbSize    = static_cast<float> (v.getProperty ("reverbSize", p.reverbSize));
        p.reverbDamp    = static_cast<float> (v.getProperty ("reverbDamp", p.reverbDamp));
        p.reverbMix     = static_cast<float> (v.getProperty ("reverbMix", p.reverbMix));
        p.delayMix      = static_cast<float> (v.getProperty ("delayMix", p.delayMix));
        p.delayFeedback = static_cast<float> (v.getProperty ("delayFeedback", p.delayFeedback));
        p.delaySyncDiv  = static_cast<int>   (v.getProperty ("delaySyncDiv", p.delaySyncDiv));
        p.outputGain    = static_cast<float> (v.getProperty ("outputGain", p.outputGain));
        return p;
    }

private:
    void run() override {}

    juce::var postJson (const juce::String& endpoint, const juce::var& payload, int timeoutMs) const
    {
        juce::URL url (juce::String (kBaseUrl) + endpoint);
        url = url.withPOSTData (juce::JSON::toString (payload));

        auto opts = juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inPostData)
                        .withExtraHeaders ("Content-Type: application/json\r\n")
                        .withConnectionTimeoutMs (timeoutMs);

        auto stream = url.createInputStream (opts);
        if (stream == nullptr)
            return {};

        return juce::JSON::parse (stream->readEntireStreamAsString());
    }
};

} // namespace berry
