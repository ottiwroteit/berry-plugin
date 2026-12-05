#pragma once
#include <JuceHeader.h>
#include <atomic>

namespace berry
{

/**
 * Lock-free ring buffer that continuously taps the last ~10 seconds of live
 * DAW track audio so Berry Companion can analyze BPM, Key, Chords, and loudness
 * without interrupting your Pro Tools or FL Studio session.
 */
class LiveAudioTap
{
public:
    void prepare (double newSampleRate, int maxSeconds = 10)
    {
        sampleRate = juce::jmax (8000.0, newSampleRate);
        capacitySamples = static_cast<int> (sampleRate * maxSeconds);
        ringBuffer.setSize (2, capacitySamples);
        ringBuffer.clear();
        writePos.store (0, std::memory_order_relaxed);
        totalWritten.store (0, std::memory_order_relaxed);
    }

    // Called on the audio thread — strictly lock-free, no allocations.
    void pushBlock (const juce::AudioBuffer<float>& input) noexcept
    {
        const int numSamples = input.getNumSamples();
        const int numCh = input.getNumChannels();
        if (numSamples <= 0 || numCh <= 0 || capacitySamples <= 0)
            return;

        int pos = writePos.load (std::memory_order_relaxed);
        const float* inL = input.getReadPointer (0);
        const float* inR = numCh > 1 ? input.getReadPointer (1) : inL;
        float* dstL = ringBuffer.getWritePointer (0);
        float* dstR = ringBuffer.getWritePointer (1);

        for (int i = 0; i < numSamples; ++i)
        {
            dstL[pos] = inL[i];
            dstR[pos] = inR[i];
            if (++pos >= capacitySamples)
                pos = 0;
        }

        writePos.store (pos, std::memory_order_release);
        totalWritten.fetch_add (numSamples, std::memory_order_relaxed);
    }

    // Called on a background thread to dump the last `seconds` into a WAV file.
    bool writeRecentWav (const juce::File& targetFile, double seconds = 8.0) const
    {
        if (capacitySamples <= 0)
            return false;

        const int available = static_cast<int> (juce::jmin<int64_t> (totalWritten.load (std::memory_order_relaxed), capacitySamples));
        const int count = juce::jmin (available, static_cast<int> (sampleRate * seconds));
        if (count < static_cast<int> (sampleRate * 0.5))
            return false;

        const int endPos = writePos.load (std::memory_order_acquire);
        int startPos = endPos - count;
        if (startPos < 0)
            startPos += capacitySamples;

        juce::AudioBuffer<float> snapshot (2, count);
        for (int ch = 0; ch < 2; ++ch)
        {
            const float* src = ringBuffer.getReadPointer (ch);
            float* dst = snapshot.getWritePointer (ch);
            const int firstChunk = juce::jmin (count, capacitySamples - startPos);
            juce::FloatVectorOperations::copy (dst, src + startPos, firstChunk);
            if (firstChunk < count)
                juce::FloatVectorOperations::copy (dst + firstChunk, src, count - firstChunk);
        }

        targetFile.getParentDirectory().createDirectory();
        if (targetFile.existsAsFile())
            targetFile.deleteFile();

        juce::WavAudioFormat wav;
        std::unique_ptr<juce::FileOutputStream> stream (targetFile.createOutputStream());
        if (stream == nullptr)
            return false;

        std::unique_ptr<juce::AudioFormatWriter> writer (
            wav.createWriterFor (stream.get(), sampleRate, 2, 16, {}, 0));
        if (writer == nullptr)
            return false;

        stream.release(); // owned by writer
        return writer->writeFromAudioSampleBuffer (snapshot, 0, count);
    }

    double getSampleRate() const noexcept { return sampleRate; }

private:
    double sampleRate = 48000.0;
    int capacitySamples = 0;
    juce::AudioBuffer<float> ringBuffer;
    std::atomic<int> writePos { 0 };
    std::atomic<int64_t> totalWritten { 0 };
};

} // namespace berry
