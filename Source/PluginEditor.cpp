#include "PluginEditor.h"

namespace
{
// Berry Direction 03 — Authentic BeOS R5 tokens (tokens.css) — ZERO PURPLE
const juce::Colour kBeDesktop     (0xff5d7d9a); // teal/steel workspace
const juce::Colour kBeDesktop2    (0xff4f6e8a);
const juce::Colour kBePanel       (0xffd4d0c8); // classic system gray
const juce::Colour kBePanel2      (0xffcac6bd);
const juce::Colour kBeSunken      (0xffbdb9b0);
const juce::Colour kBeLight       (0xffffffff);
const juce::Colour kBeShadow      (0xff808078);
const juce::Colour kBeShadowDeep  (0xff5a574f);

const juce::Colour kBeTabYellow   (0xffffd54a); // iconic BeOS yellow tab
const juce::Colour kBeTabHi       (0xffffe487);
const juce::Colour kBeTabLo       (0xffe6b829);
const juce::Colour kBeTabEdge     (0xffa87f12);

const juce::Colour kBeLedBg       (0xff061206); // meter black-green well
const juce::Colour kBeLedOff      (0xff103a16);
const juce::Colour kBeLedGreen    (0xff38d430);
const juce::Colour kBeLedGreenHi  (0xff7dff6e);
const juce::Colour kBeLedRed      (0xffff3b30);

const juce::Colour kBeRed         (0xffd6281f);
const juce::Colour kBeBlue        (0xff1d3f8c);
const juce::Colour kBeInk         (0xff1a1814);
const juce::Colour kBeInkSoft     (0xff46423a);
}

BerryAudioProcessorEditor::BerryAudioProcessorEditor (BerryAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&beosLnf);
    setSize (860, 580);

    addAndMakeVisible (vocalTabBtn);
    addAndMakeVisible (riffTabBtn);
    addAndMakeVisible (captureBtn);
    addAndMakeVisible (statusBadge);
    addAndMakeVisible (sessionBadge);

    vocalTabBtn.onClick = [this]() { switchTab (0); };
    riffTabBtn.onClick  = [this]() { switchTab (1); };
    captureBtn.onClick  = [this]() { runCaptureAndAnalyze(); };

    captureBtn.setColour (juce::TextButton::buttonColourId, kBeTabYellow);
    captureBtn.setColour (juce::TextButton::textColourOffId, kBeInk);

    statusBadge.setJustificationType (juce::Justification::centredRight);
    statusBadge.setFont (juce::FontOptions (11.5f, juce::Font::bold));
    sessionBadge.setJustificationType (juce::Justification::centredLeft);
    sessionBadge.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    sessionBadge.setColour (juce::Label::textColourId, kBeLedGreenHi);

    // ── Tab 0: Vocal Memory ────────────────────────────────────────────────
    addAndMakeVisible (vocalPromptInput);
    vocalPromptInput.setTextToShowWhenEmpty (
        "Summon a sonic memory... e.g. \"Kanye on Pinocchio Story\", \"Blame Game outro\", \"T-Pain Good Life\"",
        kBeInkSoft);
    vocalPromptInput.setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xfff3f1ec));
    vocalPromptInput.setColour (juce::TextEditor::outlineColourId, kBeShadowDeep);
    vocalPromptInput.setColour (juce::TextEditor::textColourId, kBeInk);
    vocalPromptInput.onReturnKey = [this]() { runVocalPrompt(); };

    addAndMakeVisible (applyPromptBtn);
    applyPromptBtn.setColour (juce::TextButton::buttonColourId, kBeTabYellow);
    applyPromptBtn.setColour (juce::TextButton::textColourOffId, kBeInk);
    applyPromptBtn.onClick = [this]() { runVocalPrompt(); };

    addAndMakeVisible (vocalStatusLabel);
    vocalStatusLabel.setFont (juce::FontOptions (12.0f));
    vocalStatusLabel.setColour (juce::Label::textColourId, kBeInkSoft);
    vocalStatusLabel.setText ("Insert Berry after Antares Auto-Tune / Waves. Automate MOMENT for outro breakdowns.",
                              juce::dontSendNotification);

    const auto& presets = processor.getPresets();
    for (int i = 0; i < static_cast<int> (presets.size()); ++i)
    {
        auto* btn = presetButtons.add (new juce::TextButton (presets[static_cast<size_t> (i)].name));
        btn->setColour (juce::TextButton::buttonColourId, kBePanel2);
        btn->setColour (juce::TextButton::textColourOffId, kBeInk);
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
        kBeInkSoft);
    riffPromptInput.setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xfff3f1ec));
    riffPromptInput.setColour (juce::TextEditor::outlineColourId, kBeShadowDeep);
    riffPromptInput.setColour (juce::TextEditor::textColourId, kBeInk);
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
    generateRiffBtn.setColour (juce::TextButton::buttonColourId, kBeTabYellow);
    generateRiffBtn.setColour (juce::TextButton::textColourOffId, kBeInk);
    generateRiffBtn.onClick = [this]() { runGenerateRiff(); };

    addAndMakeVisible (riffInfoLabel);
    riffInfoLabel.setFont (juce::FontOptions (12.5f));
    riffInfoLabel.setColour (juce::Label::textColourId, kBeLedGreenHi);
    riffInfoLabel.setText (
        "Hit CAPTURE / EAR while your track plays to lock Berry to your song's BPM, Key & Chords (via Berry Ear 8082 or live tap).",
        juce::dontSendNotification);

    addAndMakeVisible (auditionBtn);
    auditionBtn.setColour (juce::TextButton::buttonColourId, kBePanel2);
    auditionBtn.setColour (juce::TextButton::textColourOffId, kBeInk);
    auditionBtn.onClick = [this]()
    {
        const bool next = ! processor.isPreviewPlaying();
        processor.setPreviewPlaying (next);
        auditionBtn.setButtonText (next ? "STOP AUDITION" : "AUDITION PART");
    };

    dragMidiBtn.setButtonText ("DRAG MIDI TO DAW");
    dragMidiBtn.setColour (juce::TextButton::buttonColourId, kBeTabYellow);
    dragMidiBtn.setColour (juce::TextButton::textColourOffId, kBeInk);
    dragMidiBtn.getFileCallback = [this]() { return processor.getLatestPart().midiFile; };
    addAndMakeVisible (dragMidiBtn);

    dragWavBtn.setButtonText ("DRAG WAV TO DAW");
    dragWavBtn.setColour (juce::TextButton::buttonColourId, kBePanel2);
    dragWavBtn.setColour (juce::TextButton::textColourOffId, kBeInk);
    dragWavBtn.getFileCallback = [this]() { return processor.getLatestPart().wavFile; };
    addAndMakeVisible (dragWavBtn);

    switchTab (0);
    startTimerHz (24); // Smooth 24 fps BeOS green segmented LED meter
}

BerryAudioProcessorEditor::~BerryAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void BerryAudioProcessorEditor::setupKnob (juce::Slider& s, juce::Label& l,
                                           const juce::String& name,
                                           const juce::String& paramId, bool isBig)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, isBig ? 74 : 56, 17);
    s.setColour (juce::Slider::rotarySliderFillColourId, isBig ? kBeTabYellow : kBeLedGreen);
    s.setColour (juce::Slider::textBoxTextColourId, kBeInk);
    s.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xfff3f1ec));
    s.setColour (juce::Slider::textBoxOutlineColourId, kBeShadow);
    addAndMakeVisible (s);

    l.setText (name, juce::dontSendNotification);
    l.setJustificationType (juce::Justification::centred);
    l.setFont (juce::FontOptions (isBig ? 12.5f : 10.5f, juce::Font::bold));
    l.setColour (juce::Label::textColourId, isBig ? kBeBlue : kBeInk);
    addAndMakeVisible (l);

    sliderAttachments.push_back (
        std::make_unique<SliderAttachment> (processor.getAPVTS(), paramId, s));
}

void BerryAudioProcessorEditor::switchTab (int tabIndex)
{
    activeTab = tabIndex;
    const bool isVocal = (activeTab == 0);

    vocalTabBtn.setColour (juce::TextButton::buttonColourId, isVocal ? kBeTabYellow : kBePanel2);
    vocalTabBtn.setColour (juce::TextButton::textColourOffId, kBeInk);
    riffTabBtn.setColour  (juce::TextButton::buttonColourId, ! isVocal ? kBeTabYellow : kBePanel2);
    riffTabBtn.setColour  (juce::TextButton::textColourOffId, kBeInk);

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

void BerryAudioProcessorEditor::drawBeOSLedMeter (juce::Graphics& g, juce::Rectangle<int> area) const
{
    // Recessed black-green LED meter well
    g.setColour (kBeLedBg);
    g.fillRect (area);
    BeOSLookAndFeel::drawSunkenBevel (g, area);

    auto inner = area.reduced (6, 8);
    auto labelRow = inner.removeFromBottom (16);
    g.setColour (kBeLedGreenHi);
    g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
    g.drawText ("L    R", labelRow, juce::Justification::centred);

    const int numSegs = 22;
    const int gap = 2;
    const int segH = juce::jmax (3, (inner.getHeight() - gap * (numSegs - 1)) / numSegs);
    const int colW = (inner.getWidth() - 6) / 2;

    auto drawColumn = [&] (int colX, float level, float peak)
    {
        const float db = juce::Decibels::gainToDecibels (juce::jmax (level, 1.0e-5f), -60.0f);
        const float norm = juce::jlimit (0.0f, 1.0f, (db + 54.0f) / 54.0f);
        const float pkDb = juce::Decibels::gainToDecibels (juce::jmax (peak, 1.0e-5f), -60.0f);
        const int pkSeg  = juce::jlimit (0, numSegs - 1, static_cast<int> (((pkDb + 54.0f) / 54.0f) * numSegs));

        for (int s = 0; s < numSegs; ++s)
        {
            const int y = inner.getBottom() - (s + 1) * segH - s * gap;
            const float thresh = static_cast<float> (s + 1) / static_cast<float> (numSegs);
            const bool lit = (norm >= thresh) || (s == pkSeg && pkDb > -50.0f);

            juce::Colour segCol = kBeLedOff;
            if (lit)
            {
                if (s >= numSegs - 2)      segCol = kBeLedRed;
                else if (s >= numSegs - 6) segCol = kBeTabYellow;
                else                       segCol = (s == pkSeg) ? kBeLedGreenHi : kBeLedGreen;
            }
            g.setColour (segCol);
            g.fillRect (colX, y, colW, segH);
        }
    };

    drawColumn (inner.getX(), smoothedL, peakHoldL);
    drawColumn (inner.getX() + colW + 6, smoothedR, peakHoldR);
}

void BerryAudioProcessorEditor::paint (juce::Graphics& g)
{
    // 1. BeOS steel-blue desktop ground
    juce::ColourGradient bgGrad (kBeDesktop, 0.0f, 0.0f, kBeDesktop2, 0.0f, static_cast<float> (getHeight()), false);
    g.setGradientFill (bgGrad);
    g.fillAll();

    // 2. Iconic BeOS R5 YELLOW window tab (top-left)
    auto tabRect = juce::Rectangle<int> (12, 8, 285, 26);
    juce::ColourGradient tabGrad (kBeTabHi, 0.0f, 8.0f, kBeTabLo, 0.0f, 34.0f, false);
    g.setGradientFill (tabGrad);
    g.fillRect (tabRect);
    g.setColour (kBeTabEdge);
    g.drawRect (tabRect, 1);
    g.setColour (kBeLight.withAlpha (0.7f));
    g.drawHorizontalLine (9, 13.0f, static_cast<float> (tabRect.getRight() - 2));

    // Classic BeOS square close box inside the yellow tab
    auto closeBox = juce::Rectangle<int> (19, 14, 13, 13);
    g.setColour (kBeTabYellow);
    g.fillRect (closeBox);
    BeOSLookAndFeel::drawRaisedBevel (g, closeBox, false);

    g.setColour (kBeInk);
    g.setFont (juce::FontOptions (13.5f, juce::Font::bold));
    g.drawText ("Berry  //  Vocal & Riff Engine", 38, 9, 250, 24, juce::Justification::centredLeft);

    // Mini BeOS status strip on top-right of desktop ground
    auto statusPill = juce::Rectangle<int> (getWidth() - 190, 10, 178, 22);
    g.setColour (kBePanel);
    g.fillRect (statusPill);
    BeOSLookAndFeel::drawRaisedBevel (g, statusPill, false);
    g.setColour (processor.isCompanionOnline() ? kBeLedGreen : kBeRed);
    g.fillEllipse (static_cast<float> (statusPill.getRight() - 16), 16.0f, 9.0f, 9.0f);

    // 3. Main BeOS R5 beveled system-gray window
    auto winRect = juce::Rectangle<int> (12, 34, getWidth() - 24, getHeight() - 46);
    g.setColour (kBePanel);
    g.fillRect (winRect);
    BeOSLookAndFeel::drawRaisedBevel (g, winRect, false);

    // Recessed LCD well for session BPM / Key / Chords readout
    auto lcdRect = juce::Rectangle<int> (456, 46, getWidth() - 548, 28);
    g.setColour (kBeLedBg);
    g.fillRect (lcdRect);
    BeOSLookAndFeel::drawSunkenBevel (g, lcdRect);

    // 4. Right-side signature BeOS Green Segmented LED Master Meter
    auto meterRect = juce::Rectangle<int> (getWidth() - 80, 46, 56, getHeight() - 70);
    drawBeOSLedMeter (g, meterRect);

    // 5. Recessed inner deck frame
    auto deckRect = juce::Rectangle<int> (24, activeTab == 0 ? 186 : 168, getWidth() - 116, getHeight() - (activeTab == 0 ? 210 : 192));
    if (activeTab == 0)
    {
        g.setColour (kBePanel2);
        g.fillRect (deckRect);
        BeOSLookAndFeel::drawSunkenBevel (g, deckRect);
    }
    else
    {
        g.setColour (kBeLedBg);
        g.fillRect (deckRect.withHeight (110));
        BeOSLookAndFeel::drawSunkenBevel (g, deckRect.withHeight (110));
    }
}

void BerryAudioProcessorEditor::resized()
{
    statusBadge.setBounds (getWidth() - 186, 11, 150, 20);

    // Top control bar inside the BeOS window
    vocalTabBtn.setBounds (24, 46, 130, 28);
    riffTabBtn.setBounds  (160, 46, 162, 28);
    captureBtn.setBounds  (328, 46, 120, 28);
    sessionBadge.setBounds (462, 48, getWidth() - 560, 24);

    const int contentW = getWidth() - 116;

    if (activeTab == 0)
    {
        vocalPromptInput.setBounds (24, 86, contentW - 134, 32);
        applyPromptBtn.setBounds   (24 + contentW - 126, 86, 126, 32);

        const int n = presetButtons.size();
        const int gap = 5;
        const int pw = (contentW - gap * (n - 1)) / juce::jmax (1, n);
        int px = 24;
        for (int i = 0; i < n; ++i)
        {
            presetButtons[i]->setBounds (px, 126, pw, 28);
            px += pw + gap;
        }

        vocalStatusLabel.setBounds (24, 158, contentW, 22);

        auto deck = juce::Rectangle<int> (24, 186, contentW, getHeight() - 210).reduced (12, 10);
        auto leftHero = deck.removeFromLeft (168);
        momentLabel.setBounds (leftHero.removeFromTop (22));
        momentSlider.setBounds (leftHero.reduced (6, 22));

        deck.removeFromLeft (10);
        auto topRow = deck.removeFromTop (deck.getHeight() / 2);
        auto botRow = deck;

        auto layoutRow = [] (juce::Rectangle<int> row,
                             std::initializer_list<std::pair<juce::Slider*, juce::Label*>> items)
        {
            const int count = static_cast<int> (items.size());
            const int cw = row.getWidth() / count;
            for (auto& [slider, label] : items)
            {
                auto cell = row.removeFromLeft (cw).reduced (3, 2);
                label->setBounds (cell.removeFromTop (16));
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
        riffPromptInput.setBounds (24, 86, contentW - 148, 32);
        generateRiffBtn.setBounds (24 + contentW - 140, 86, 140, 32);

        instrumentBox.setBounds (24, 126, 210, 28);
        barsBox.setBounds       (242, 126, 110, 28);

        riffInfoLabel.setBounds (34, 178, contentW - 20, 90);

        auditionBtn.setBounds (24, 296, 165, 38);
        dragMidiBtn.setBounds (200, 296, 185, 38);
        dragWavBtn.setBounds  (396, 296, 185, 38);
    }
}

void BerryAudioProcessorEditor::timerCallback()
{
    // Update BeOS segmented LED meter with smooth falloff + peak hold
    const float rawL = processor.getMeterLevelL();
    const float rawR = processor.getMeterLevelR();
    smoothedL = (rawL > smoothedL) ? rawL : smoothedL * 0.84f;
    smoothedR = (rawR > smoothedR) ? rawR : smoothedR * 0.84f;
    peakHoldL = (rawL > peakHoldL) ? rawL : peakHoldL * 0.96f;
    peakHoldR = (rawR > peakHoldR) ? rawR : peakHoldR * 0.96f;

    const bool online = processor.isCompanionOnline();
    statusBadge.setText (online ? "BERRY MCP: LIVE" : "COMPANION: OFF", juce::dontSendNotification);
    statusBadge.setColour (juce::Label::textColourId, online ? kBeBlue : kBeRed);

    const auto ctx = processor.getSessionContext();
    const auto chordStr = ctx.chords.isEmpty() ? "" : (" | " + ctx.chords.joinIntoString (" - "));
    sessionBadge.setText (juce::String (juce::roundToInt (ctx.bpm)) + " BPM  " + ctx.key + " " + ctx.scale + chordStr,
                          juce::dontSendNotification);

    repaint (getWidth() - 86, 40, 66, getHeight() - 56);
    repaint (getWidth() - 194, 8, 184, 26);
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
    vocalStatusLabel.setText ("Checking Berry Ear (8082) / capturing 8s tap for Key & Chords...", juce::dontSendNotification);
    riffInfoLabel.setText ("Syncing Key / BPM / Chords from Berry Ear (8082) or live tap...", juce::dontSendNotification);

    const auto tmpWav = juce::File::getSpecialLocation (juce::File::tempDirectory)
                            .getChildFile ("berry_live_tap.wav");
    processor.exportRecentTapWav (tmpWav, 8.0);

    const double bpm = processor.getSessionContext().bpm;
    juce::Thread::launch ([this, tmpWav, bpm]()
    {
        auto res = processor.getCompanionClient().analyzeWavSync (tmpWav, bpm);
        juce::MessageManager::callAsync ([this, res]()
        {
            if (res.ok)
            {
                processor.setSessionContext (res.context);
                riffInfoLabel.setText ("Locked: " + res.summary, juce::dontSendNotification);
                vocalStatusLabel.setText ("Locked: " + res.summary, juce::dontSendNotification);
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
                                       + " — hit AUDITION PART or drag MIDI/WAV straight into Pro Tools / FL Studio!",
                                       juce::dontSendNotification);
            }
            else
            {
                riffInfoLabel.setText (res.error, juce::dontSendNotification);
            }
        });
    });
}
