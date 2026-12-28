#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <atomic>

#ifndef SYRUP_MODE
 #define SYRUP_MODE 0      // 0 = riser, 1 = stutter
#endif

namespace syrup
{
    inline constexpr double kMaxCaptureSeconds = 14.0;

    // Grid / length choices shared by processor and editor.
    inline const juce::StringArray riserLengthNames { "1/16", "1/8", "1/4", "1/2", "1 bar", "2 bars", "4 bars" };
    inline const double riserLengthBeats[] = { 0.25, 0.5, 1.0, 2.0, 4.0, 8.0, 16.0 };

    inline const juce::StringArray stutterGridNames { "1/16", "1/8" };
    inline const juce::StringArray stutterRepeatNames { "1", "2", "4", "8" };
    inline const int stutterRepeatValues[] = { 1, 2, 4, 8 };
}

class SyrupCloneAudioProcessor final : public juce::AudioProcessor
{
public:
    SyrupCloneAudioProcessor();
    ~SyrupCloneAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // --- capture -------------------------------------------------------------
    void startCapture();
    void stopCapture();
    // Called from the message thread (editor timer): snapshots a capture that
    // stopped by itself because the capture buffer filled up.
    void pollCaptureFinished();
    bool isCapturing() const noexcept { return capturing.load(); }
    double getCapturedSeconds() const noexcept;
    double getTempoBpm() const noexcept { return currentBpm.load(); }

    // --- render --------------------------------------------------------------
    // Returns an empty string on success, otherwise the message to show.
    juce::String renderToWavFile();
    juce::File getOutputFolder() const;
    juce::String getLastRenderedPath() const { return lastRenderedPath; }

    // --- waveform / slice (message thread) ------------------------------------
    const juce::AudioBuffer<float>& getCapturedAudio() const noexcept { return capturedAudio; }
    int getSliceLengthSamples() const noexcept;

    // --- audition ------------------------------------------------------------
    // Plays the last rendered clip out through the plug-in's output.
    void startPreview();
    void stopPreview();
    bool isPreviewPlaying() const noexcept { return previewPlaying.load(); }
    bool hasPreview() const noexcept { return previewLength.load() > 0; }
    double getPreviewElapsedSeconds() const noexcept;
    double getPreviewLengthSeconds() const noexcept;

    // --- parameters (message thread) ----------------------------------------
    std::atomic<int>   choiceA { SYRUP_MODE == 0 ? 4 : 0 };   // riser: length, stutter: grid
    std::atomic<int>   choiceB { 2 };                         // stutter: repeats
    std::atomic<float> rotary  { SYRUP_MODE == 0 ? 0.8f : 0.0f }; // riser: reverb, stutter: start
    std::atomic<int>   captureGeneration { 0 };
    std::atomic<int>   stateGeneration { 0 };

private:
    juce::AudioBuffer<float> captureBuffer;   // written by the audio thread
    juce::AudioBuffer<float> capturedAudio;   // snapshot used for rendering
    juce::AudioBuffer<float> previewBuffer;   // last render, played for audition

    std::atomic<bool> capturing { false };
    std::atomic<bool> captureFull { false };
    std::atomic<int>  captureWritePos { 0 };
    std::atomic<int>  audioBlocks { 0 };
    std::atomic<float> currentBpm { 120.0f };

    std::atomic<bool> previewPlaying { false };
    std::atomic<int>  previewPos { 0 };
    std::atomic<int>  previewLength { 0 };

    double workingSampleRate = 44100.0;
    juce::String lastRenderedPath;
    mutable juce::File outputFolder;

    void snapshotCapture();
    void autoPlaceStutterStart();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SyrupCloneAudioProcessor)
};
