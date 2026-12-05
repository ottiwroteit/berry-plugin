#pragma once
#include <JuceHeader.h>
#include "BerryTypes.h"
#include "VocalMemoryDSP.h"
#include "LiveAudioTap.h"
#include "BerryCompanionClient.h"
#include <atomic>

class BerryAudioProcessor : public juce::AudioProcessor,
                            private juce::Timer
{
public:
    BerryAudioProcessor();
    ~BerryAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ── Berry Domain API ───────────────────────────────────────────────────
    juce::AudioProcessorValueTreeState& getAPVTS() { return apvts; }
    const std::vector<berry::SonicMemoryPreset>& getPresets() const { return presets; }

    void applyVocalParams (const berry::VocalFXParams& p, const juce::String& label = {});
    void applyPresetByIndex (int index);
    berry::VocalFXParams readCurrentParams() const;

    berry::SessionContext getSessionContext() const;
    void setSessionContext (const berry::SessionContext& ctx);

    berry::GeneratedPart getLatestPart() const;
    void setLatestPart (const berry::GeneratedPart& part);

    // Audition generated WAV inside the plugin
    void loadPreviewWav (const juce::File& wavFile);
    void setPreviewPlaying (bool shouldPlay);
    bool isPreviewPlaying() const noexcept { return previewPlaying.load(); }

    // Live audio capture to WAV for Berry Companion analysis
    bool exportRecentTapWav (const juce::File& targetFile, double seconds = 8.0) const;

    bool isCompanionOnline() const noexcept { return companionOnline.load(); }
    juce::String getActiveMemoryLabel() const;
    void setActiveMemoryLabel (const juce::String& label);

    berry::BerryCompanionClient& getCompanionClient() { return companion; }

    float getMeterLevelL() const noexcept { return meterLevelL.load (std::memory_order_relaxed); }
    float getMeterLevelR() const noexcept { return meterLevelR.load (std::memory_order_relaxed); }

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    void timerCallback() override;
    void setParamNormalized (const juce::String& paramId, float plainValue);

    juce::AudioProcessorValueTreeState apvts;
    std::vector<berry::SonicMemoryPreset> presets;
    int currentPresetIndex = 0;

    berry::VocalMemoryDSP vocalDsp;
    berry::LiveAudioTap audioTap;
    berry::BerryCompanionClient companion;

    mutable juce::CriticalSection stateLock;
    berry::SessionContext sessionContext;
    berry::GeneratedPart latestPart;
    juce::String activeMemoryLabel { "Pinocchio Arena" };

    // Preview WAV buffer (thread-safe handoff)
    juce::AudioFormatManager formatManager;
    juce::AudioBuffer<float> previewBuffer;
    juce::CriticalSection previewLock;
    std::atomic<bool> previewPlaying { false };
    std::atomic<int> previewReadPos { 0 };

    // Companion MCP live-sync state
    std::atomic<bool> companionOnline { false };
    std::atomic<int64_t> lastLiveRevision { 0 };
    std::atomic<double> lastHostBpm { 120.0 };

    // Live stereo meter levels (0..1+) for the BeOS green segmented LED meter
    std::atomic<float> meterLevelL { 0.0f };
    std::atomic<float> meterLevelR { 0.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BerryAudioProcessor)
};
