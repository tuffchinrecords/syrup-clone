#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>

namespace syrup
{
    juce::AudioBuffer<float> makeRiser (const juce::AudioBuffer<float>& monoSource,
                                        double sampleRate,
                                        double bpm,
                                        double lengthBeats,
                                        float reverbAmount);

    juce::AudioBuffer<float> makeStutter (const juce::AudioBuffer<float>& monoSource,
                                          double sampleRate,
                                          double bpm,
                                          int gridIndex,
                                          int repeats,
                                          float startNorm);

    bool writeWav24 (const juce::AudioBuffer<float>& buffer,
                     double sampleRate,
                     const juce::File& file);
}
