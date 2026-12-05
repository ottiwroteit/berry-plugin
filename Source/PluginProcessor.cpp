#include "PluginProcessor.h"
#include "PluginEditor.h"

BerryAudioProcessor::BerryAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "BerryState", createParameterLayout()),
      presets (berry::getBuiltInSonicMemories())
{
    formatManager.registerBasicFormats();
    applyPresetByIndex (0);
    startTimer (850); // Lightweight poll for Berry Companion health + MCP live pushes
}

BerryAudioProcessor::~BerryAudioProcessor()
{
    stopTimer();
}

juce::AudioProcessorValueTreeState::ParameterLayout BerryAudioProcessor::createParameterLayout()
{
    using namespace berry::ParamID;
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { momentMix, 1 }, "Moment Mix",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.75f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { drive, 1 }, "Vocal Strain",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.25f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { airBoost, 1 }, "Air Sheen",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.35f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { filterHp, 1 }, "Lo-Fi HP",
        juce::NormalisableRange<float> (20.0f, 2000.0f, 1.0f, 0.35f), 85.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { filterLp, 1 }, "Lo-Fi LP",
        juce::NormalisableRange<float> (800.0f, 20000.0f, 1.0f, 0.35f), 16000.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { flutter, 1 }, "Tape Flutter",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.08f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { chorusMix, 1 }, "Texture / Doubler",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.25f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { stereoWidth, 1 }, "Stereo Width",
        juce::NormalisableRange<float> (0.0f, 2.0f, 0.01f), 1.20f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { reverbSize, 1 }, "Space Size",
        juce::NormalisableRange<float> (0.05f, 0.99f, 0.001f), 0.65f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { reverbDamp, 1 }, "Space Damp",
        juce::NormalisableRange<float> (0.05f, 0.95f, 0.001f), 0.45f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { reverbMix, 1 }, "Space Mix",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.35f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { delayMix, 1 }, "Throw Delay",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.18f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { delayFeedback, 1 }, "Throw Feedback",
        juce::NormalisableRange<float> (0.0f, 0.82f, 0.001f), 0.32f));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { delaySyncDiv, 1 }, "Throw Sync",
        juce::StringArray { "1/8", "1/4", "1/8 Dotted", "1/2" }, 1));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { outputGain, 1 }, "Output Gain",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f));

    return { params.begin(), params.end() };
}

void BerryAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    vocalDsp.prepare (sampleRate, samplesPerBlock, getTotalNumOutputChannels());
    audioTap.prepare (sampleRate, 10);
}

void BerryAudioProcessor::releaseResources()
{
    vocalDsp.reset();
}

bool BerryAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void BerryAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    // Pull host BPM if available (Pro Tools & FL Studio both provide this)
    if (auto* playHead = getPlayHead())
    {
        if (auto pos = playHead->getPosition())
        {
            if (auto bpm = pos->getBpm())
            {
                if (*bpm > 30.0 && *bpm < 300.0)
                    lastHostBpm.store (*bpm, std::memory_order_relaxed);
            }
        }
    }

    // Tap dry input audio before FX so Berry Companion can analyze key/chords/BPM
    audioTap.pushBlock (buffer);

    // Run real-time Vocal Sonic Memory DSP
    const auto p = readCurrentParams();
    vocalDsp.process (buffer, p, lastHostBpm.load (std::memory_order_relaxed));

    // Mix in generated Riff/Solo WAV preview when auditioning
    if (previewPlaying.load (std::memory_order_relaxed))
    {
        const juce::ScopedTryLock sl (previewLock);
        if (sl.isLocked() && previewBuffer.getNumSamples() > 0)
        {
            const int totalPreview = previewBuffer.getNumSamples();
            const int numSamples = buffer.getNumSamples();
            const int numCh = juce::jmin (buffer.getNumChannels(), previewBuffer.getNumChannels());
            int pos = previewReadPos.load (std::memory_order_relaxed);

            for (int i = 0; i < numSamples; ++i)
            {
                for (int ch = 0; ch < numCh; ++ch)
                    buffer.addSample (ch, i, previewBuffer.getSample (ch, pos) * 0.78f);

                if (++pos >= totalPreview)
                    pos = 0; // loop preview smoothly
            }
            previewReadPos.store (pos, std::memory_order_relaxed);
        }
    }

    // Publish live stereo peak levels for BeOS segmented LED meter
    const int nSamp = buffer.getNumSamples();
    if (nSamp > 0 && buffer.getNumChannels() > 0)
    {
        const float pkL = buffer.getMagnitude (0, 0, nSamp);
        const float pkR = buffer.getNumChannels() > 1 ? buffer.getMagnitude (1, 0, nSamp) : pkL;
        meterLevelL.store (juce::jmax (pkL, meterLevelL.load (std::memory_order_relaxed) * 0.82f), std::memory_order_relaxed);
        meterLevelR.store (juce::jmax (pkR, meterLevelR.load (std::memory_order_relaxed) * 0.82f), std::memory_order_relaxed);
    }
}

berry::VocalFXParams BerryAudioProcessor::readCurrentParams() const
{
    using namespace berry::ParamID;
    berry::VocalFXParams p;
    p.momentMix     = apvts.getRawParameterValue (momentMix)->load();
    p.drive         = apvts.getRawParameterValue (drive)->load();
    p.airBoost      = apvts.getRawParameterValue (airBoost)->load();
    p.filterHp      = apvts.getRawParameterValue (filterHp)->load();
    p.filterLp      = apvts.getRawParameterValue (filterLp)->load();
    p.flutter       = apvts.getRawParameterValue (flutter)->load();
    p.chorusMix     = apvts.getRawParameterValue (chorusMix)->load();
    p.stereoWidth   = apvts.getRawParameterValue (stereoWidth)->load();
    p.reverbSize    = apvts.getRawParameterValue (reverbSize)->load();
    p.reverbDamp    = apvts.getRawParameterValue (reverbDamp)->load();
    p.reverbMix     = apvts.getRawParameterValue (reverbMix)->load();
    p.delayMix      = apvts.getRawParameterValue (delayMix)->load();
    p.delayFeedback = apvts.getRawParameterValue (delayFeedback)->load();
    p.delaySyncDiv  = static_cast<int> (apvts.getRawParameterValue (delaySyncDiv)->load());
    p.outputGain    = apvts.getRawParameterValue (outputGain)->load();
    return p;
}

void BerryAudioProcessor::setParamNormalized (const juce::String& paramId, float plainValue)
{
    if (auto* param = apvts.getParameter (paramId))
        param->setValueNotifyingHost (param->convertTo0to1 (plainValue));
}

void BerryAudioProcessor::applyVocalParams (const berry::VocalFXParams& p, const juce::String& label)
{
    using namespace berry::ParamID;
    setParamNormalized (momentMix,     p.momentMix);
    setParamNormalized (drive,         p.drive);
    setParamNormalized (airBoost,      p.airBoost);
    setParamNormalized (filterHp,      p.filterHp);
    setParamNormalized (filterLp,      p.filterLp);
    setParamNormalized (flutter,       p.flutter);
    setParamNormalized (chorusMix,     p.chorusMix);
    setParamNormalized (stereoWidth,   p.stereoWidth);
    setParamNormalized (reverbSize,    p.reverbSize);
    setParamNormalized (reverbDamp,    p.reverbDamp);
    setParamNormalized (reverbMix,     p.reverbMix);
    setParamNormalized (delayMix,      p.delayMix);
    setParamNormalized (delayFeedback, p.delayFeedback);
    setParamNormalized (delaySyncDiv,  static_cast<float> (p.delaySyncDiv));
    setParamNormalized (outputGain,    p.outputGain);

    if (label.isNotEmpty())
        setActiveMemoryLabel (label);
}

void BerryAudioProcessor::applyPresetByIndex (int index)
{
    if (index >= 0 && index < static_cast<int> (presets.size()))
    {
        currentPresetIndex = index;
        applyVocalParams (presets[static_cast<size_t> (index)].params,
                          presets[static_cast<size_t> (index)].name);
    }
}

int BerryAudioProcessor::getNumPrograms() { return static_cast<int> (presets.size()); }
int BerryAudioProcessor::getCurrentProgram() { return currentPresetIndex; }
void BerryAudioProcessor::setCurrentProgram (int index) { applyPresetByIndex (index); }

const juce::String BerryAudioProcessor::getProgramName (int index)
{
    if (index >= 0 && index < static_cast<int> (presets.size()))
        return presets[static_cast<size_t> (index)].name;
    return {};
}

void BerryAudioProcessor::changeProgramName (int, const juce::String&) {}

void BerryAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void BerryAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

berry::SessionContext BerryAudioProcessor::getSessionContext() const
{
    const juce::ScopedLock sl (stateLock);
    auto ctx = sessionContext;
    if (! ctx.detectedFromAudio)
        ctx.bpm = lastHostBpm.load (std::memory_order_relaxed);
    return ctx;
}

void BerryAudioProcessor::setSessionContext (const berry::SessionContext& ctx)
{
    const juce::ScopedLock sl (stateLock);
    sessionContext = ctx;
}

berry::GeneratedPart BerryAudioProcessor::getLatestPart() const
{
    const juce::ScopedLock sl (stateLock);
    return latestPart;
}

void BerryAudioProcessor::setLatestPart (const berry::GeneratedPart& part)
{
    const juce::ScopedLock sl (stateLock);
    latestPart = part;
}

void BerryAudioProcessor::loadPreviewWav (const juce::File& wavFile)
{
    if (! wavFile.existsAsFile())
        return;

    std::unique_ptr<juce::AudioFormatReader> reader (formatManager.createReaderFor (wavFile));
    if (reader == nullptr)
        return;

    juce::AudioBuffer<float> loaded (static_cast<int> (reader->numChannels),
                                     static_cast<int> (reader->lengthInSamples));
    reader->read (&loaded, 0, loaded.getNumSamples(), 0, true, true);

    const juce::ScopedLock sl (previewLock);
    previewBuffer = std::move (loaded);
    previewReadPos.store (0, std::memory_order_relaxed);
}

void BerryAudioProcessor::setPreviewPlaying (bool shouldPlay)
{
    if (shouldPlay)
        previewReadPos.store (0, std::memory_order_relaxed);
    previewPlaying.store (shouldPlay, std::memory_order_relaxed);
}

bool BerryAudioProcessor::exportRecentTapWav (const juce::File& targetFile, double seconds) const
{
    return audioTap.writeRecentWav (targetFile, seconds);
}

juce::String BerryAudioProcessor::getActiveMemoryLabel() const
{
    const juce::ScopedLock sl (stateLock);
    return activeMemoryLabel;
}

void BerryAudioProcessor::setActiveMemoryLabel (const juce::String& label)
{
    const juce::ScopedLock sl (stateLock);
    activeMemoryLabel = label;
}

void BerryAudioProcessor::timerCallback()
{
    // Offload lightweight companion poll so we never stall the UI message thread
    const int64_t rev = lastLiveRevision.load (std::memory_order_relaxed);
    juce::Thread::launch ([this, rev]()
    {
        const bool online = companion.checkHealthSync();
        companionOnline.store (online, std::memory_order_relaxed);

        if (online)
        {
            auto poll = companion.pollLiveStateSync (rev);
            if (poll.hasUpdate)
            {
                lastLiveRevision.store (poll.revision, std::memory_order_relaxed);
                juce::MessageManager::callAsync ([this, poll]()
                {
                    applyVocalParams (poll.params, poll.presetName);
                });
            }
        }
    });
}

juce::AudioProcessorEditor* BerryAudioProcessor::createEditor()
{
    return new BerryAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BerryAudioProcessor();
}
