#pragma once
#include <JuceHeader.h>
#include "BerryTypes.h"
#include <cmath>

namespace berry
{

/**
 * Real-time, allocation-free vocal FX DSP chain for Berry.
 * Designed to sit right after Antares Auto-Tune and Waves vocal inserts
 * in Pro Tools (AAX) and FL Studio (VST3/AU).
 *
 * Signal Flow:
 *   Dry Input -> [1. Strain Saturation + Air Shelf]
 *             -> [2. Lo-Fi Bandpass Filter + Tape Flutter]
 *             -> [3. Stereo Chorus / Formant-Texture Doubler + Width]
 *             -> [4. Arena/Plate Reverb + Tempo-Synced Delay Throw]
 *             -> Dry/Wet Morph (momentMix) -> Output Gain
 */
class VocalMemoryDSP
{
public:
    void prepare (double newSampleRate, int maxBlockSize, int numChannels)
    {
        sampleRate = juce::jmax (8000.0, newSampleRate);
        juce::dsp::ProcessSpec spec { sampleRate, static_cast<juce::uint32> (maxBlockSize), static_cast<juce::uint32> (juce::jmax (1, numChannels)) };

        hpFilter.prepare (spec);
        hpFilter.setType (juce::dsp::StateVariableTPTFilterType::highpass);

        lpFilter.prepare (spec);
        lpFilter.setType (juce::dsp::StateVariableTPTFilterType::lowpass);

        airFilterL.prepare (spec);
        airFilterR.prepare (spec);

        chorus.prepare (spec);
        chorus.setCentreDelay (8.0f);
        chorus.setFeedback (0.12f);

        reverb.setSampleRate (sampleRate);
        reverb.reset();

        const int maxDelaySamples = static_cast<int> (sampleRate * 2.5) + 16;
        delayLineL.setMaximumDelayInSamples (maxDelaySamples);
        delayLineR.setMaximumDelayInSamples (maxDelaySamples);
        delayLineL.prepare (spec);
        delayLineR.prepare (spec);
        delayLineL.reset();
        delayLineR.reset();

        flutterDelayL.setMaximumDelayInSamples (static_cast<int> (sampleRate * 0.05) + 16);
        flutterDelayR.setMaximumDelayInSamples (static_cast<int> (sampleRate * 0.05) + 16);
        flutterDelayL.prepare (spec);
        flutterDelayR.prepare (spec);
        flutterDelayL.reset();
        flutterDelayR.reset();

        dryBuffer.setSize (juce::jmax (2, numChannels), maxBlockSize);
        flutterPhase = 0.0;
    }

    void reset()
    {
        hpFilter.reset();
        lpFilter.reset();
        airFilterL.reset();
        airFilterR.reset();
        chorus.reset();
        reverb.reset();
        delayLineL.reset();
        delayLineR.reset();
        flutterDelayL.reset();
        flutterDelayR.reset();
    }

    void process (juce::AudioBuffer<float>& buffer, const VocalFXParams& p, double hostBpm)
    {
        const int numChannels = buffer.getNumChannels();
        const int numSamples  = buffer.getNumSamples();
        if (numChannels == 0 || numSamples == 0)
            return;

        // Keep dry copy for global MOMENT morph
        if (dryBuffer.getNumSamples() < numSamples || dryBuffer.getNumChannels() < numChannels)
            dryBuffer.setSize (numChannels, numSamples, false, false, true);

        for (int ch = 0; ch < numChannels; ++ch)
            dryBuffer.copyFrom (ch, 0, buffer, ch, 0, numSamples);

        // 1. Strain saturation + presence/air shelf
        const float driveGain = 1.0f + p.drive * 11.0f;
        const float driveNorm = 1.0f / std::tanh (driveGain);
        if (p.drive > 0.001f)
        {
            for (int ch = 0; ch < numChannels; ++ch)
            {
                auto* data = buffer.getWritePointer (ch);
                for (int i = 0; i < numSamples; ++i)
                {
                    // Asymmetric soft clip for gritty vocal strain
                    const float x = data[i] * driveGain;
                    const float sat = std::tanh (x + 0.12f * p.drive * x * x) * driveNorm;
                    data[i] = juce::jmap (p.drive, data[i], sat);
                }
            }
        }

        // High-shelf air boost (+0 to +7 dB at 8.5 kHz)
        if (p.airBoost > 0.01f)
        {
            auto coeffs = juce::dsp::IIR::Coefficients<float>::makeHighShelf (
                sampleRate, 8500.0f, 0.707f, juce::Decibels::decibelsToGain (p.airBoost * 7.0f));
            airFilterL.coefficients = coeffs;
            airFilterR.coefficients = coeffs;
            auto* l = buffer.getWritePointer (0);
            for (int i = 0; i < numSamples; ++i)
                l[i] = airFilterL.processSample (l[i]);
            if (numChannels > 1)
            {
                auto* r = buffer.getWritePointer (1);
                for (int i = 0; i < numSamples; ++i)
                    r[i] = airFilterR.processSample (r[i]);
            }
        }

        // 2. Lo-Fi / Outro Bandpass Filter
        hpFilter.setCutoffFrequency (juce::jlimit (20.0f, 2500.0f, p.filterHp));
        lpFilter.setCutoffFrequency (juce::jlimit (600.0f, 20000.0f, p.filterLp));
        {
            juce::dsp::AudioBlock<float> block (buffer);
            juce::dsp::ProcessContextReplacing<float> ctx (block);
            hpFilter.process (ctx);
            lpFilter.process (ctx);
        }

        // Tape flutter (subtle modulated micro-delay)
        if (p.flutter > 0.005f)
        {
            const double rateHz = 2.8 + p.flutter * 3.5;
            const double phaseInc = juce::MathConstants<double>::twoPi * rateHz / sampleRate;
            const float depthSamples = static_cast<float> (sampleRate * (0.0005 + p.flutter * 0.0032));
            const float baseSamples  = static_cast<float> (sampleRate * 0.004);

            auto* l = buffer.getWritePointer (0);
            auto* r = numChannels > 1 ? buffer.getWritePointer (1) : nullptr;

            for (int i = 0; i < numSamples; ++i)
            {
                const float modL = baseSamples + depthSamples * (0.5f + 0.5f * static_cast<float> (std::sin (flutterPhase)));
                const float modR = baseSamples + depthSamples * (0.5f + 0.5f * static_cast<float> (std::sin (flutterPhase + 1.1)));
                flutterPhase += phaseInc;
                if (flutterPhase > juce::MathConstants<double>::twoPi)
                    flutterPhase -= juce::MathConstants<double>::twoPi;

                flutterDelayL.pushSample (0, l[i]);
                l[i] = flutterDelayL.popSample (0, modL, true);

                if (r != nullptr)
                {
                    flutterDelayR.pushSample (0, r[i]);
                    r[i] = flutterDelayR.popSample (0, modR, true);
                }
            }
        }

        // 3. Stereo Chorus / Formant-Texture Doubler
        if (p.chorusMix > 0.005f)
        {
            chorus.setRate (0.7f + p.chorusMix * 1.4f);
            chorus.setDepth (0.18f + p.chorusMix * 0.35f);
            chorus.setMix (p.chorusMix * 0.75f);
            juce::dsp::AudioBlock<float> block (buffer);
            juce::dsp::ProcessContextReplacing<float> ctx (block);
            chorus.process (ctx);
        }

        // Mid/Side stereo width
        if (numChannels >= 2 && std::abs (p.stereoWidth - 1.0f) > 0.005f)
        {
            auto* l = buffer.getWritePointer (0);
            auto* r = buffer.getWritePointer (1);
            for (int i = 0; i < numSamples; ++i)
            {
                const float mid  = 0.5f * (l[i] + r[i]);
                const float side = 0.5f * (l[i] - r[i]) * p.stereoWidth;
                l[i] = mid + side;
                r[i] = mid - side;
            }
        }

        // 4a. Tempo-Synced Stereo Delay Throw
        if (p.delayMix > 0.005f)
        {
            const double bpm = juce::jlimit (50.0, 220.0, hostBpm > 0.0 ? hostBpm : 120.0);
            const double beatSec = 60.0 / bpm;
            double mult = 1.0;
            switch (p.delaySyncDiv)
            {
                case 0: mult = 0.5;  break; // 1/8
                case 1: mult = 1.0;  break; // 1/4
                case 2: mult = 0.75; break; // dotted 1/8
                case 3: mult = 2.0;  break; // 1/2
                default: mult = 1.0; break;
            }
            const float delaySamplesL = static_cast<float> (juce::jlimit (64.0, sampleRate * 2.2, beatSec * mult * sampleRate));
            const float delaySamplesR = static_cast<float> (juce::jlimit (64.0, sampleRate * 2.2, beatSec * mult * 1.018 * sampleRate));
            const float fb = juce::jlimit (0.0f, 0.82f, p.delayFeedback);

            auto* l = buffer.getWritePointer (0);
            auto* r = numChannels > 1 ? buffer.getWritePointer (1) : nullptr;

            for (int i = 0; i < numSamples; ++i)
            {
                const float dl = delayLineL.popSample (0, delaySamplesL, true);
                delayLineL.pushSample (0, l[i] + dl * fb);
                l[i] += dl * p.delayMix * 0.65f;

                if (r != nullptr)
                {
                    const float dr = delayLineR.popSample (0, delaySamplesR, true);
                    delayLineR.pushSample (0, r[i] + dr * fb);
                    r[i] += dr * p.delayMix * 0.65f;
                }
            }
        }

        // 4b. Space Engine (Arena Hall / Dark 808s Plate)
        if (p.reverbMix > 0.005f)
        {
            juce::Reverb::Parameters rp;
            rp.roomSize   = juce::jlimit (0.05f, 0.99f, p.reverbSize);
            rp.damping    = juce::jlimit (0.05f, 0.95f, p.reverbDamp);
            rp.wetLevel   = p.reverbMix * 0.85f;
            rp.dryLevel   = 1.0f - p.reverbMix * 0.35f;
            rp.width      = juce::jlimit (0.0f, 1.0f, p.stereoWidth * 0.65f);
            rp.freezeMode = 0.0f;
            reverb.setParameters (rp);

            if (numChannels >= 2)
                reverb.processStereo (buffer.getWritePointer (0), buffer.getWritePointer (1), numSamples);
            else
                reverb.processMono (buffer.getWritePointer (0), numSamples);
        }

        // 5. Global MOMENT dry/wet morph + Output Gain
        const float wet = juce::jlimit (0.0f, 1.0f, p.momentMix);
        const float dry = 1.0f - wet;
        const float outGain = juce::Decibels::decibelsToGain (p.outputGain);

        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto* out = buffer.getWritePointer (ch);
            const auto* dryPtr = dryBuffer.getReadPointer (ch);
            for (int i = 0; i < numSamples; ++i)
                out[i] = (dryPtr[i] * dry + out[i] * wet) * outGain;
        }
    }

private:
    double sampleRate = 48000.0;
    double flutterPhase = 0.0;

    juce::dsp::StateVariableTPTFilter<float> hpFilter;
    juce::dsp::StateVariableTPTFilter<float> lpFilter;
    juce::dsp::IIR::Filter<float> airFilterL, airFilterR;
    juce::dsp::Chorus<float> chorus;
    juce::Reverb reverb;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> delayLineL, delayLineR;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> flutterDelayL, flutterDelayR;
    juce::AudioBuffer<float> dryBuffer;
};

} // namespace berry
