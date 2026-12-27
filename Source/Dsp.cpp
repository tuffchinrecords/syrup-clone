#include "Dsp.h"
#include <cmath>

namespace syrup
{
    namespace
    {
        void normalise (juce::AudioBuffer<float>& buffer, float targetPeak = 0.89f)
        {
            const float peak = buffer.getMagnitude (0, buffer.getNumSamples());

            if (peak > 1.0e-6f)
                buffer.applyGain (juce::jmin (8.0f, targetPeak / peak));
        }

        void fadeEdges (juce::AudioBuffer<float>& buffer, int fadeInSamples, int fadeOutSamples)
        {
            const int n = buffer.getNumSamples();

            if (n <= 1)
                return;

            fadeInSamples  = juce::jlimit (0, n / 2, fadeInSamples);
            fadeOutSamples = juce::jlimit (0, n / 2, fadeOutSamples);

            if (fadeInSamples > 0)
                buffer.applyGainRamp (0, 0, fadeInSamples, 0.0f, 1.0f);

            if (fadeOutSamples > 0)
                buffer.applyGainRamp (0, n - fadeOutSamples, fadeOutSamples, 1.0f, 0.0f);
        }
    }

    // Reverse-reverb riser: reverse the capture, run it through a long reverb, reverse
    // the result, then keep exactly the tail that ends on the first word (tempo-locked).
    juce::AudioBuffer<float> makeRiser (const juce::AudioBuffer<float>& monoSource,
                                        double sampleRate,
                                        double bpm,
                                        double lengthBeats,
                                        float reverbAmount)
    {
        const int n = monoSource.getNumSamples();
        const double lengthSeconds = lengthBeats * 60.0 / bpm;
        const int outLength = juce::jmax (1, (int) std::llround (lengthSeconds * sampleRate));

        juce::AudioBuffer<float> out (1, outLength);
        out.clear();

        if (n <= 0)
            return out;

        const float amount = juce::jlimit (0.0f, 1.0f, reverbAmount);

        // Reversed capture followed by outLength samples of silence, so the reverb
        // has room to decay for the whole riser length.
        const int silence = outLength;
        const int workLength = n + silence;

        juce::AudioBuffer<float> work (2, workLength);
        work.clear();

        for (int i = 0; i < n; ++i)
        {
            const float v = monoSource.getSample (0, n - 1 - i);
            work.setSample (0, i, v);
            work.setSample (1, i, v);
        }

        juce::Reverb reverb;
        juce::Reverb::Parameters params;
        params.roomSize   = 0.55f + 0.43f * amount;   // tail length grows with the knob
        params.damping    = 0.45f - 0.3f * amount;
        params.wetLevel   = 1.0f;
        params.dryLevel   = 0.0f;
        params.width      = 1.0f;
        params.freezeMode = 0.0f;
        reverb.setParameters (params);
        reverb.setSampleRate (sampleRate);

        reverb.processStereo (work.getWritePointer (0), work.getWritePointer (1), workLength);

        // Work was reversed, so the reverb tail decays over the silence. Reversing
        // again turns that decay into a swell that lands on the first word.
        for (int i = 0; i < outLength; ++i)
            out.setSample (0, i, work.getSample (0, workLength - 1 - i));

        fadeEdges (out, (int) (0.005 * sampleRate), (int) (0.004 * sampleRate));
        normalise (out);
        return out;
    }

    // Vocal stutter: one slice on the grid, played `repeats` times.
    juce::AudioBuffer<float> makeStutter (const juce::AudioBuffer<float>& monoSource,
                                          double sampleRate,
                                          double bpm,
                                          int gridIndex,
                                          int repeats,
                                          float startNorm)
    {
        const double beats = (gridIndex <= 0 ? 0.25 : 0.5);   // 1/16 or 1/8
        const int sliceLength = juce::jmax (1, (int) std::llround (beats * 60.0 / bpm * sampleRate));
        const int reps = juce::jmax (1, repeats);
        const int n = monoSource.getNumSamples();

        juce::AudioBuffer<float> out (1, sliceLength * reps);
        out.clear();

        if (n <= 0)
            return out;

        const int maxStart = juce::jmax (0, n - sliceLength);
        const int start = juce::jlimit (0, maxStart,
                                        (int) std::llround (juce::jlimit (0.0f, 1.0f, startNorm) * (float) maxStart));

        const int fade = juce::jlimit (1, juce::jmax (1, sliceLength / 4), (int) (0.0015 * sampleRate));

        for (int r = 0; r < reps; ++r)
        {
            const int dstBase = r * sliceLength;

            for (int i = 0; i < sliceLength; ++i)
            {
                const int srcIndex = start + i;
                out.setSample (0, dstBase + i, srcIndex < n ? monoSource.getSample (0, srcIndex) : 0.0f);
            }

            // Edges of each repeat are faded after its samples are written, so a
            // later repeat can never overwrite the fade-in of the one before it.
            if (r > 0)
                out.applyGainRamp (0, dstBase, fade, 0.0f, 1.0f);

            if (r < reps - 1)
                out.applyGainRamp (0, dstBase + sliceLength - fade, fade, 1.0f, 0.0f);
        }

        fadeEdges (out, (int) (0.002 * sampleRate), (int) (0.002 * sampleRate));
        normalise (out);
        return out;
    }

    bool writeWav24 (const juce::AudioBuffer<float>& buffer, double sampleRate, const juce::File& file)
    {
        file.deleteFile();

        std::unique_ptr<juce::FileOutputStream> stream (file.createOutputStream());

        if (stream == nullptr)
            return false;

        juce::WavAudioFormat wav;
        juce::StringPairArray metadata;
        std::unique_ptr<juce::AudioFormatWriter> writer (
            wav.createWriterFor (stream.get(), sampleRate,
                                 (unsigned int) buffer.getNumChannels(), 24, metadata, 0));

        if (writer == nullptr)
        {
            stream.reset();
            file.deleteFile();
            return false;
        }

        stream.release();   // the writer owns the stream now

        const bool ok = writer->writeFromAudioSampleBuffer (buffer, 0, buffer.getNumSamples());
        writer.reset();

        if (! ok)
            file.deleteFile();

        return ok;
    }
}
