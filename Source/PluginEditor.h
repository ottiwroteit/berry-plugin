#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class BerryAudioProcessorEditor : public juce::AudioProcessorEditor,
                                  public juce::DragAndDropContainer,
                                  private juce::Timer
{
public:
    explicit BerryAudioProcessorEditor (BerryAudioProcessor&);
    ~BerryAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void switchTab (int tabIndex);
    void runVocalPrompt();
    void runCaptureAndAnalyze();
    void runGenerateRiff();

    struct DragHandleButton : public juce::TextButton
    {
        std::function<juce::File()> getFileCallback;
        void mouseDrag (const juce::MouseEvent& e) override
        {
            if (e.getDistanceFromDragStart() > 4 && getFileCallback)
            {
                auto f = getFileCallback();
                if (f.existsAsFile())
                {
                    juce::StringArray files;
                    files.add (f.getFullPathName());
                    juce::DragAndDropContainer::performExternalDragDropOfFiles (files, false, this);
                }
            }
        }
    };

    BerryAudioProcessor& processor;
    int activeTab = 0; // 0 = Vocal Memory, 1 = In-Key Riffs & Solos

    // Header controls
    juce::TextButton vocalTabBtn  { "VOCAL MEMORY" };
    juce::TextButton riffTabBtn   { "IN-KEY RIFFS & SOLOS" };
    juce::TextButton captureBtn   { "CAPTURE 8s" };
    juce::Label statusBadge;
    juce::Label sessionBadge;

    // ── Tab 0: Vocal Memory ────────────────────────────────────────────────
    juce::TextEditor vocalPromptInput;
    juce::TextButton applyPromptBtn { "SUMMON VIBE" };
    juce::Label vocalStatusLabel;
    juce::OwnedArray<juce::TextButton> presetButtons;

    juce::Slider momentSlider, driveSlider, airSlider, hpSlider, lpSlider,
                 flutterSlider, chorusSlider, widthSlider, reverbSizeSlider,
                 reverbMixSlider, delayMixSlider, outputSlider;
    juce::Label  momentLabel, driveLabel, airLabel, hpLabel, lpLabel,
                 flutterLabel, chorusLabel, widthLabel, reverbSizeLabel,
                 reverbMixLabel, delayMixLabel, outputLabel;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::vector<std::unique_ptr<SliderAttachment>> sliderAttachments;

    // ── Tab 1: In-Key Riffs & Solos ────────────────────────────────────────
    juce::TextEditor riffPromptInput;
    juce::ComboBox instrumentBox;
    juce::ComboBox barsBox;
    juce::TextButton generateRiffBtn { "GENERATE IN KEY" };
    juce::Label riffInfoLabel;
    juce::TextButton auditionBtn { "AUDITION" };
    DragHandleButton dragMidiBtn;
    DragHandleButton dragWavBtn;

    void setupKnob (juce::Slider& s, juce::Label& l, const juce::String& name,
                    const juce::String& paramId, bool isBig = false);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BerryAudioProcessorEditor)
};
