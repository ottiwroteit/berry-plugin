#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

/**
 * Authentic BeOS R5 LookAndFeel for Berry (Direction 03 · "BeOS").
 * 2px raised/sunken classic system gray bevels (#d4d0c8), yellow tab accents
 * (#ffd54a), green segmented LEDs (#38d430), zero purple.
 */
class BeOSLookAndFeel : public juce::LookAndFeel_V4
{
public:
    BeOSLookAndFeel()
    {
        setColour (juce::ResizableWindow::backgroundColourId, juce::Colour (0xffd4d0c8));
        setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xfff3f1ec));
        setColour (juce::ComboBox::textColourId,       juce::Colour (0xff1a1814));
        setColour (juce::ComboBox::outlineColourId,    juce::Colour (0xff5a574f));
        setColour (juce::ComboBox::arrowColourId,      juce::Colour (0xff1a1814));
        setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xffd4d0c8));
        setColour (juce::PopupMenu::textColourId,       juce::Colour (0xff1a1814));
        setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xffffd54a));
        setColour (juce::PopupMenu::highlightedTextColourId,       juce::Colour (0xff1a1814));
    }

    static void drawRaisedBevel (juce::Graphics& g, juce::Rectangle<int> r, bool pressed = false)
    {
        const auto hi   = pressed ? juce::Colour (0xff5a574f) : juce::Colour (0xffffffff);
        const auto hi2  = pressed ? juce::Colour (0xff808078) : juce::Colour (0xfff3f1ec);
        const auto lo   = pressed ? juce::Colour (0xffffffff) : juce::Colour (0xff5a574f);
        const auto lo2  = pressed ? juce::Colour (0xfff3f1ec) : juce::Colour (0xff808078);

        g.setColour (hi);
        g.drawHorizontalLine (r.getY(), static_cast<float> (r.getX()), static_cast<float> (r.getRight() - 1));
        g.drawVerticalLine   (r.getX(), static_cast<float> (r.getY()), static_cast<float> (r.getBottom() - 1));

        g.setColour (lo);
        g.drawHorizontalLine (r.getBottom() - 1, static_cast<float> (r.getX()), static_cast<float> (r.getRight()));
        g.drawVerticalLine   (r.getRight() - 1,  static_cast<float> (r.getY()), static_cast<float> (r.getBottom()));

        auto inner = r.reduced (1);
        g.setColour (hi2);
        g.drawHorizontalLine (inner.getY(), static_cast<float> (inner.getX()), static_cast<float> (inner.getRight() - 1));
        g.drawVerticalLine   (inner.getX(), static_cast<float> (inner.getY()), static_cast<float> (inner.getBottom() - 1));

        g.setColour (lo2);
        g.drawHorizontalLine (inner.getBottom() - 1, static_cast<float> (inner.getX()), static_cast<float> (inner.getRight()));
        g.drawVerticalLine   (inner.getRight() - 1,  static_cast<float> (inner.getY()), static_cast<float> (inner.getBottom()));
    }

    static void drawSunkenBevel (juce::Graphics& g, juce::Rectangle<int> r)
    {
        drawRaisedBevel (g, r, true);
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& button,
                               const juce::Colour& bgColour, bool isHighlighted, bool isDown) override
    {
        auto r = button.getLocalBounds();
        auto base = bgColour.isTransparent() ? juce::Colour (0xffd4d0c8) : bgColour;
        if (isHighlighted && ! isDown)
            base = base.brighter (0.06f);
        if (isDown)
            base = base.darker (0.06f);

        g.setColour (base);
        g.fillRect (r);
        drawRaisedBevel (g, r, isDown);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider& slider) override
    {
        auto bounds = juce::Rectangle<int> (x, y, width, height).reduced (4);
        const float radius = static_cast<float> (juce::jmin (bounds.getWidth(), bounds.getHeight())) * 0.48f;
        const float cx = bounds.getCentreX();
        const float cy = bounds.getCentreY();
        const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        // Recessed dark track ring
        g.setColour (juce::Colour (0xff5a574f));
        g.fillEllipse (cx - radius - 2.0f, cy - radius - 2.0f, (radius + 2.0f) * 2.0f, (radius + 2.0f) * 2.0f);

        // Classic brushed BeOS knob body
        juce::ColourGradient grad (juce::Colour (0xfff3f1ec), cx - radius * 0.4f, cy - radius * 0.5f,
                                   juce::Colour (0xffa8a49c), cx + radius * 0.5f, cy + radius * 0.6f, true);
        g.setGradientFill (grad);
        g.fillEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

        // Active arc in BeOS yellow (hero) or BeOS green LED
        juce::Path arc;
        arc.addCentredArc (cx, cy, radius + 1.5f, radius + 1.5f, 0.0f, rotaryStartAngle, angle, true);
        g.setColour (slider.findColour (juce::Slider::rotarySliderFillColourId));
        g.strokePath (arc, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::butt));

        // Crisp pointer notch
        juce::Path p;
        const float ptrLen = radius * 0.72f;
        p.addRectangle (-1.6f, -radius + 2.5f, 3.2f, ptrLen * 0.65f);
        p.applyTransform (juce::AffineTransform::rotation (angle).translated (cx, cy));
        g.setColour (juce::Colour (0xff1a1814));
        g.fillPath (p);
    }
};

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
    void drawBeOSLedMeter (juce::Graphics& g, juce::Rectangle<int> area) const;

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
    BeOSLookAndFeel beosLnf;
    int activeTab = 0; // 0 = Vocal Memory, 1 = In-Key Riffs & Solos

    float smoothedL = 0.0f;
    float smoothedR = 0.0f;
    float peakHoldL = 0.0f;
    float peakHoldR = 0.0f;

    // Header controls
    juce::TextButton vocalTabBtn  { "VOCAL MEMORY" };
    juce::TextButton riffTabBtn   { "IN-KEY RIFFS & SOLOS" };
    juce::TextButton captureBtn   { "CAPTURE / EAR" };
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
    juce::TextButton auditionBtn { "AUDITION PART" };
    DragHandleButton dragMidiBtn;
    DragHandleButton dragWavBtn;

    void setupKnob (juce::Slider& s, juce::Label& l, const juce::String& name,
                    const juce::String& paramId, bool isBig = false);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BerryAudioProcessorEditor)
};
