#include "PluginEditor.h"

namespace
{
// Berry Station/Platinum inspired studio palette — strictly NO PURPLE
const juce::Colour kBgDark     (0xff14161a);
const juce::Colour kPanel      (0xff1c2026);
const juce::Colour kPanelEdge  (0xff2c323c);
const juce::Colour kAmber      (0xffe59a38);
const juce::Colour kTeal       (0xff2ec4b6);
const juce::Colour kTextMain   (0xfff0f2f5);
const juce::Colour kTextMuted  (0xff8e98a8);
const juce::Colour kOnlineDot  (0xff38c172);
const juce::Colour kOfflineDot (0xffd96b43);
}

BerryAudioProcessorEditor::BerryAudioProcessorEditor (BerryAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setSize (820, 560);

    // Header tabs & capture
    addAndMakeVisible (vocalTabBtn);
    addAndMakeVisible (riffTabBtn);
    addAndMakeVisible (captureBtn);
    addAndMakeVisible (statusBadge);
    addAndMakeVisible (sessionBadge);

    vocalTabBtn.onClick = [this]() { switchTab (0); };
    riffTabBtn.onClick  = [this]() { switchTab (1); };
    captureBtn.onClick  = [this]() { runCaptureAndAnalyze(); };

    captureBtn.setColour (juce::TextButton::buttonColourId, kTeal.darker (0.35f));
    captureBtn.setColour (juce::TextButton::textColourOffId, kTextMain);

    statusBadge.setJustificationType (juce::Justification::centredRight);
    statusBadge.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    sessionBadge.setJustificationType (juce::Justification::centredLeft);
    sessionBadge.setFont (juce::FontOptions (12.5f, juce::Font::bold));
    sessionBadge.setColour (juce::Label::textColourId, kTeal);

    // ── Tab 0: Vocal Memory ────────────────────────────────────────────────
    addAndMakeVisible (vocalPromptInput);
    vocalPromptInput.setTextToShowWhenEmpty (
        "Prompt a sonic memory... e.g. \"Kanye on Pinocchio Story\", \"Blame Game outro\", \"T-Pain Good Life\"",
        kTextMuted);
    vocalPromptInput.setColour (juce::TextEditor::backgroundColourId, kPanel);
    vocalPromptInput.setColour (juce::TextEditor::outlineColourId, kPanelEdge);
    vocalPromptInput.setColour (juce::TextEditor::textColourId, kTextMain);
    vocalPromptInput.onReturnKey = [this]() { runVocalPrompt(); };

    addAndMakeVisible (applyPromptBtn);
    applyPromptBtn.setColour (juce::TextButton::buttonColourId, kAmber);
    applyPromptBtn.setColour (juce::TextButton::textColourOffId, juce::Colours::black);
    applyPromptBtn.onClick = [this]() { runVocalPrompt(); };

    addAndMakeVisible (vocalStatusLabel);
    vocalStatusLabel.setFont (juce::FontOptions (12.5f));
    vocalStatusLabel.setColour (juce::Label::textColourId, kTextMuted);
    vocalStatusLabel.setText ("Insert Berry after Antares Auto-Tune / Waves. Automate MOMENT for outro drops.",
                              juce::dontSendNotification);

    const auto& presets = processor.getPresets();
    for (int i = 0; i < static_cast<int> (presets.size()); ++i)
    {
        auto* btn = presetButtons.add (new juce::TextButton (presets[static_cast<size_t> (i)].name));
        btn->setColour (juce::TextButton::buttonColourId, kPanel);
        btn->setColour (juce::TextButton::textColourOffId, kTextMain);
        btn->onClick = [this, i]()
        {
            processor.applyPresetByIndex (i);
            const auto& pr = processor.getPresets()[static_cast<size_t> (i)];
            vocalStatusLabel.setText (pr.name + " — " + pr.description, juce::dontSendNotification);
            repaint();
        };
        addAndMakeVisible (btn);
    }

    using namespace berry::ParamID;
    setupKnob (momentSlider,     momentLabel,     "MOMENT",     momentMix,  true);
    setupKnob (driveSlider,      driveLabel,      "STRAIN",     drive);
    setupKnob (airSlider,        airLabel,        "AIR",        airBoost);
    setupKnob (hpSlider,         hpLabel,         "LO-FI HP",   filterHp);
    setupKnob (lpSlider,         lpLabel,         "LO-FI LP",   filterLp);
    setupKnob (flutterSlider,    flutterLabel,    "FLUTTER",    flutter);
    setupKnob (chorusSlider,     chorusLabel,     "TEXTURE",    chorusMix);
    setupKnob (widthSlider,      widthLabel,      "WIDTH",      stereoWidth);
    setupKnob (reverbSizeSlider, reverbSizeLabel, "ARENA SIZE", reverbSize);
    setupKnob (reverbMixSlider,  reverbMixLabel,  "SPACE MIX",  reverbMix);
    setupKnob (delayMixSlider,   delayMixLabel,   "THROW DLY",  delayMix);
    setupKnob (outputSlider,     outputLabel,     "OUTPUT",     outputGain);

    // ── Tab 1: In-Key Riffs & Solos ────────────────────────────────────────
    addAndMakeVisible (riffPromptInput);
    riffPromptInput.setTextToShowWhenEmpty (
        "Prompt an in-key part... e.g. \"8-bar jazzy piano solo\" or \"8-bar soulful guitar riff\"",
        kTextMuted);
    riffPromptInput.setColour (juce::TextEditor::backgroundColourId, kPanel);
    riffPromptInput.setColour (juce::TextEditor::outlineColourId, kPanelEdge);
    riffPromptInput.setColour (juce::TextEditor::textColourId, kTextMain);
    riffPromptInput.onReturnKey = [this]() { runGenerateRiff(); };

    addAndMakeVisible (instrumentBox);
    instrumentBox.addItem ("Jazzy Piano Solo", 1);
    instrumentBox.addItem ("Soul Guitar Riff", 2);
    instrumentBox.addItem ("808s Synth Pad", 3);
    instrumentBox.addItem ("Neo-Soul Rhodes", 4);
    instrumentBox.setSelectedId (1);

    addAndMakeVisible (barsBox);
    barsBox.addItem ("4 Bars", 4);
    barsBox.addItem ("8 Bars", 8);
    barsBox.addItem ("16 Bars", 16);
    barsBox.setSelectedId (8);

    addAndMakeVisible (generateRiffBtn);
    generateRiffBtn.setColour (juce::TextButton::buttonColourId, kAmber);
    generateRiffBtn.setColour (juce::TextButton::textColourOffId, juce::Colours::black);
    generateRiffBtn.onClick = [this]() { runGenerateRiff(); };

    addAndMakeVisible (riffInfoLabel);
    riffInfoLabel.setFont (juce::FontOptions (13.0f));
    riffInfoLabel.setColour (juce::Label::textColourId, kTextMain);
    riffInfoLabel.setText (
        "Hit CAPTURE 8s while your track plays to lock Berry to your song's BPM, Key & Chords, then generate an in-key solo or riff.",
        juce::dontSendNotification);

    addAndMakeVisible (auditionBtn);
    auditionBtn.setColour (juce::TextButton::buttonColourId, kPanel);
    auditionBtn.onClick = [this]()
    {
        const bool next = ! processor.isPreviewPlaying();
        processor.setPreviewPlaying (next);
        auditionBtn.setButtonText (next ? "STOP AUDITION" : "AUDITION PART");
    };

    dragMidiBtn.setButtonText ("DRAG MIDI TO DAW");
    dragMidiBtn.setColour (juce::TextButton::buttonColourId, kTeal.darker (0.25f));
    dragMidiBtn.getFileCallback = [this]() { return processor.getLatestPart().midiFile; };
    addAndMakeVisible (dragMidiBtn);

    dragWavBtn.setButtonText ("DRAG WAV TO DAW");
    dragWavBtn.setColour (juce::TextButton::buttonColourId, kAmber.darker (0.2f));
    dragWavBtn.getFileCallback = [this]() { return processor.getLatestPart().wavFile; };
    addAndMakeVisible (dragWavBtn);

    switchTab (0);
    startTimerHz (4);
}

BerryAudioProcessorEditor::~BerryAudioProcessorEditor()
{
    stopTimer();
}

void BerryAudioProcessorEditor::setupKnob (juce::Slider& s, juce::Label& l,
                                           const juce::String& name,
                                           const juce::String& paramId, bool isBig)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, isBig ? 74 : 58, 18);
    s.setColour (juce::Slider::rotarySliderFillColourId, isBig ? kAmber : kTeal);
    s.setColour (juce::Slider::thumbColourId, kTextMain);
    s.setColour (juce::Slider::textBoxTextColourId, kTextMain);
    s.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    addAndMakeVisible (s);

    l.setText (name, juce::dontSendNotification);
    l.setJustificationType (juce::Justification::centred);
    l.setFont (juce::FontOptions (isBig ? 13.0f : 11.0f, juce::Font::bold));
    l.setColour (juce::Label::textColourId, isBig ? kAmber : kTextMuted);
    addAndMakeVisible (l);

    sliderAttachments.push_back (
        std::make_unique<SliderAttachment> (processor.getAPVTS(), paramId, s));
}

void BerryAudioProcessorEditor::switchTab (int tabIndex)
{
    activeTab = tabIndex;
    const bool isVocal = (activeTab == 0);

    vocalTabBtn.setColour (juce::TextButton::buttonColourId, isVocal ? kAmber : kPanel);
    vocalTabBtn.setColour (juce::TextButton::textColourOffId, isVocal ? juce::Colours::black : kTextMuted);
    riffTabBtn.setColour  (juce::TextButton::buttonColourId, ! isVocal ? kAmber : kPanel);
    riffTabBtn.setColour  (juce::TextButton::textColourOffId, ! isVocal ? juce::Colours::black : kTextMuted);

    vocalPromptInput.setVisible (isVocal);
    applyPromptBtn.setVisible (isVocal);
    vocalStatusLabel.setVisible (isVocal);
    for (auto* b : presetButtons) b->setVisible (isVocal);

    for (auto* c : std::initializer_list<juce::Component*> {
             &momentSlider, &driveSlider, &airSlider, &hpSlider, &lpSlider,
             &flutterSlider, &chorusSlider, &widthSlider, &reverbSizeSlider,
             &reverbMixSlider, &delayMixSlider, &outputSlider,
             &momentLabel, &driveLabel, &airLabel, &hpLabel, &lpLabel,
             &flutterLabel, &chorusLabel, &widthLabel, &reverbSizeLabel,
             &reverbMixLabel, &delayMixLabel, &outputLabel })
        c->setVisible (isVocal);

    for (auto* c : std::initializer_list<juce::Component*> {
             &riffPromptInput, &instrumentBox, &barsBox, &generateRiffBtn,
             &riffInfoLabel, &auditionBtn, &dragMidiBtn, &dragWavBtn })
        c->setVisible (! isVocal);

    resized();
    repaint();
}

void BerryAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (kBgDark);

    // Header bar
    g.setColour (kPanel);
    g.fillRect (0, 0, getWidth(), 56);
    g.setColour (kPanelEdge);
    g.drawHorizontalLine (56, 0.0f, static_cast<float> (getWidth()));

    // Brand mark
    g.setColour (kAmber);
    g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
    g.drawText ("BERRY", 18, 12, 110, 32, juce::Justification::centredLeft);

    // Companion status LED
    const bool online = processor.isCompanionOnline();
    g.setColour (online ? kOnlineDot : kOfflineDot);
    g.fillEllipse (static_cast<float> (getWidth() - 26), 22.0f, 10.0f, 10.0f);

    if (activeTab == 0)
    {
        // Framed DSP deck area
        g.setColour (kPanel);
        g.fillRoundedRectangle (18.0f, 186.0f, static_cast<float> (getWidth() - 36), 352.0f, 8.0f);
        g.setColour (kPanelEdge);
        g.drawRoundedRectangle (18.0f, 186.0f, static_cast<float> (getWidth() - 36), 352.0f, 8.0f, 1.0f);
    }
    else
    {
        g.setColour (kPanel);
        g.fillRoundedRectangle (18.0f, 170.0f, static_cast<float> (getWidth() - 36), 368.0f, 8.0f);
        g.setColour (kPanelEdge);
        g.drawRoundedRectangle (18.0f, 170.0f, static_cast<float> (getWidth() - 36), 368.0f, 8.0f, 1.0f);
    }
}

void BerryAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();
    auto header = area.removeFromTop (56).reduced (12, 10);
    header.removeFromLeft (100); // BERRY title

    vocalTabBtn.setBounds (header.removeFromLeft (135));
    header.removeFromLeft (8);
    riffTabBtn.setBounds  (header.removeFromLeft (165));
    header.removeFromLeft (12);
    captureBtn.setBounds  (header.removeFromLeft (100));
    header.removeFromLeft (12);

    statusBadge.setBounds (header.removeFromRight (145).translated (-20, 0));
    sessionBadge.setBounds (header);

    auto body = area.reduced (18, 14);

    if (activeTab == 0)
    {
        auto promptRow = body.removeFromTop (36);
        applyPromptBtn.setBounds (promptRow.removeFromRight (130));
        promptRow.removeFromRight (8);
        vocalPromptInput.setBounds (promptRow);

        body.removeFromTop (8);
        auto pillRow = body.removeFromTop (30);
        const int n = presetButtons.size();
        const int gap = 6;
        const int w = (pillRow.getWidth() - gap * (n - 1)) / juce::jmax (1, n);
        for (int i = 0; i < n; ++i)
        {
            presetButtons[i]->setBounds (pillRow.removeFromLeft (w));
            pillRow.removeFromLeft (gap);
        }

        body.removeFromTop (8);
        vocalStatusLabel.setBounds (body.removeFromTop (24));
        body.removeFromTop (14);

        auto deck = body.reduced (12, 12);
        auto leftHero = deck.removeFromLeft (185);
        momentLabel.setBounds (leftHero.removeFromTop (24));
        momentSlider.setBounds (leftHero.reduced (6, 20));

        deck.removeFromLeft (12);
        auto topRow = deck.removeFromTop (deck.getHeight() / 2);
        auto botRow = deck;

        auto layoutRow = [] (juce::Rectangle<int> row,
                             std::initializer_list<std::pair<juce::Slider*, juce::Label*>> items)
        {
            const int count = static_cast<int> (items.size());
            const int cw = row.getWidth() / count;
            for (auto& [slider, label] : items)
            {
                auto cell = row.removeFromLeft (cw).reduced (4, 2);
                label->setBounds (cell.removeFromTop (18));
                slider->setBounds (cell);
            }
        };

        layoutRow (topRow, { { &driveSlider, &driveLabel },
                             { &airSlider, &airLabel },
                             { &hpSlider, &hpLabel },
                             { &lpSlider, &lpLabel },
                             { &flutterSlider, &flutterLabel },
                             { &chorusSlider, &chorusLabel } });

        layoutRow (botRow, { { &widthSlider, &widthLabel },
                             { &reverbSizeSlider, &reverbSizeLabel },
                             { &reverbMixSlider, &reverbMixLabel },
                             { &delayMixSlider, &delayMixLabel },
                             { &outputSlider, &outputLabel } });
    }
    else
    {
        auto promptRow = body.removeFromTop (36);
        generateRiffBtn.setBounds (promptRow.removeFromRight (150));
        promptRow.removeFromRight (8);
        riffPromptInput.setBounds (promptRow);

        body.removeFromTop (10);
        auto optRow = body.removeFromTop (32);
        instrumentBox.setBounds (optRow.removeFromLeft (200));
        optRow.removeFromLeft (10);
        barsBox.setBounds (optRow.removeFromLeft (110));

        body.removeFromTop (28);
        auto panel = body.reduced (18, 18);
        riffInfoLabel.setBounds (panel.removeFromTop (90));
        panel.removeFromTop (24);

        auto actionRow = panel.removeFromTop (44);
        auditionBtn.setBounds (actionRow.removeFromLeft (160));
        actionRow.removeFromLeft (12);
        dragMidiBtn.setBounds (actionRow.removeFromLeft (190));
        actionRow.removeFromLeft (12);
        dragWavBtn.setBounds  (actionRow.removeFromLeft (190));
    }
}

void BerryAudioProcessorEditor::timerCallback()
{
    const bool online = processor.isCompanionOnline();
    statusBadge.setText (online ? "BERRY MCP: LIVE" : "COMPANION: OFFLINE", juce::dontSendNotification);
    statusBadge.setColour (juce::Label::textColourId, online ? kOnlineDot : kOfflineDot);

    const auto ctx = processor.getSessionContext();
    const auto chordStr = ctx.chords.isEmpty() ? "" : (" | " + ctx.chords.joinIntoString (" - "));
    sessionBadge.setText (juce::String (juce::roundToInt (ctx.bpm)) + " BPM  " + ctx.key + " " + ctx.scale + chordStr,
                          juce::dontSendNotification);
    repaint (getWidth() - 36, 0, 36, 56);
}

void BerryAudioProcessorEditor::runVocalPrompt()
{
    const auto prompt = vocalPromptInput.getText().trim();
    if (prompt.isEmpty())
        return;

    vocalStatusLabel.setText ("Summoning \"" + prompt + "\" via Berry Companion...", juce::dontSendNotification);
    const auto ctx = processor.getSessionContext();

    juce::Thread::launch ([this, prompt, ctx]()
    {
        auto res = processor.getCompanionClient().promptVocalSync (prompt, ctx);
        juce::MessageManager::callAsync ([this, res, prompt]()
        {
            if (res.ok)
            {
                processor.applyVocalParams (res.params, res.presetName);
                vocalStatusLabel.setText (res.presetName + " — " + res.explanation, juce::dontSendNotification);
            }
            else
            {
                // Graceful offline fallback using built-in keyword matching
                const auto lower = prompt.toLowerCase();
                int idx = 0;
                if (lower.contains ("blame")) idx = 1;
                else if (lower.contains ("808") || lower.contains ("heartbreak")) idx = 2;
                else if (lower.contains ("good life")) idx = 3;
                else if (lower.contains ("stripper") || lower.contains ("t-pain") || lower.contains ("tpain")) idx = 4;
                else if (lower.contains ("clean")) idx = 5;

                processor.applyPresetByIndex (idx);
                vocalStatusLabel.setText ("Offline match: " + processor.getPresets()[static_cast<size_t> (idx)].name
                                          + " (start companion for full prompt & MCP control)",
                                          juce::dontSendNotification);
            }
        });
    });
}

void BerryAudioProcessorEditor::runCaptureAndAnalyze()
{
    vocalStatusLabel.setText ("Capturing last 8s of track audio for Key / BPM / Chord lock...", juce::dontSendNotification);
    riffInfoLabel.setText ("Analyzing captured audio with Berry Companion...", juce::dontSendNotification);

    const auto tmpWav = juce::File::getSpecialLocation (juce::File::tempDirectory)
                            .getChildFile ("berry_live_tap.wav");
    if (! processor.exportRecentTapWav (tmpWav, 8.0))
    {
        riffInfoLabel.setText ("Play your track for at least 1 second, then click CAPTURE 8s.", juce::dontSendNotification);
        return;
    }

    const double bpm = processor.getSessionContext().bpm;
    juce::Thread::launch ([this, tmpWav, bpm]()
    {
        auto res = processor.getCompanionClient().analyzeWavSync (tmpWav, bpm);
        juce::MessageManager::callAsync ([this, res]()
        {
            if (res.ok)
            {
                processor.setSessionContext (res.context);
                riffInfoLabel.setText ("Locked to track: " + res.summary, juce::dontSendNotification);
                vocalStatusLabel.setText ("Locked to track: " + res.summary, juce::dontSendNotification);
            }
            else
            {
                riffInfoLabel.setText (res.error, juce::dontSendNotification);
            }
        });
    });
}

void BerryAudioProcessorEditor::runGenerateRiff()
{
    const auto prompt = riffPromptInput.getText().trim().isNotEmpty()
                            ? riffPromptInput.getText().trim()
                            : instrumentBox.getText();
    const auto instrument = instrumentBox.getText();
    const int bars = barsBox.getSelectedId() > 0 ? barsBox.getSelectedId() : 8;
    const auto ctx = processor.getSessionContext();

    riffInfoLabel.setText ("Generating " + juce::String (bars) + "-bar " + instrument
                           + " in " + ctx.key + " " + ctx.scale + "...",
                           juce::dontSendNotification);

    juce::Thread::launch ([this, prompt, instrument, bars, ctx]()
    {
        auto res = processor.getCompanionClient().generateRiffSync (prompt, instrument, bars, ctx);
        juce::MessageManager::callAsync ([this, res]()
        {
            if (res.ok)
            {
                processor.setLatestPart (res.part);
                processor.loadPreviewWav (res.part.wavFile);
                riffInfoLabel.setText ("Ready: " + res.part.title + " (" + res.part.keySummary
                                       + ") via " + res.part.sourceEngine
                                       + " — hit AUDITION or drag MIDI/WAV straight into Pro Tools / FL Studio!",
                                       juce::dontSendNotification);
            }
            else
            {
                riffInfoLabel.setText (res.error, juce::dontSendNotification);
            }
        });
    });
}
