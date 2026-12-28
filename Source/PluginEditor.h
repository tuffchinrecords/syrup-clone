#pragma once

#include "PluginProcessor.h"

class SyrupLNF final : public juce::LookAndFeel_V4
{
public:
    SyrupLNF();

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider& slider) override;
};

class SyrupCloneAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                             private juce::Timer
{
public:
    explicit SyrupCloneAudioProcessorEditor (SyrupCloneAudioProcessor&);
    ~SyrupCloneAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    class FileChip final : public juce::Component
    {
    public:
        explicit FileChip (SyrupCloneAudioProcessorEditor& ownerRef) : owner (ownerRef) {}

        void paint (juce::Graphics&) override;
        void mouseDrag (const juce::MouseEvent&) override;

    private:
        SyrupCloneAudioProcessorEditor& owner;
    };

#if SYRUP_MODE == 1
    class Waveform final : public juce::Component
    {
    public:
        explicit Waveform (SyrupCloneAudioProcessorEditor& ownerRef) : owner (ownerRef) {}

        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;

    private:
        void moveSlice (const juce::MouseEvent&, bool isMouseDown);

        SyrupCloneAudioProcessorEditor& owner;
        float grabOffsetSamples = 0.0f;
    };
#endif

    void timerCallback() override;
    void updateStatusText();
    void syncControlsFromProcessor();
    void capturePressed();
    void renderPressed();
    void revealPressed();
    void playPressed();
    void refreshPlayButton();
    void setStartNormFromWaveform (float norm);

    SyrupCloneAudioProcessor& proc;
    SyrupLNF lnf;

    juce::TextButton captureButton { "Capture" };
    juce::TextButton renderButton { "Render WAV" };
    juce::TextButton playButton { "Play" };
    juce::TextButton revealButton { "Show folder" };
    juce::Label statusLabel;
    juce::ComboBox boxA, boxB;
    juce::Slider rotaryA;
    std::unique_ptr<FileChip> chip;
#if SYRUP_MODE == 1
    std::unique_ptr<Waveform> waveform;
#endif

    juce::Rectangle<int> headerArea, captionA, captionB, captionRotary, progressArea;
    int seenCaptureGeneration = 0;
    int seenStateGeneration = 0;
    bool wasCapturing = false;
    bool previewWasPlaying = false;
    juce::String notice;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SyrupCloneAudioProcessorEditor)
};
