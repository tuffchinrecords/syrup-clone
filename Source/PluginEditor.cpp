#include "PluginEditor.h"
#include <cmath>

namespace
{
    const juce::Colour kBgTop      { 0xff1a0b26 };
    const juce::Colour kBgBottom   { 0xff2d1140 };
    const juce::Colour kAccent     { 0xffc084fc };
    const juce::Colour kAccentHot  { 0xffd946ef };
    const juce::Colour kTextSoft   { 0xffd8b4fe };

    juce::Font titleFont()  { return juce::Font (juce::FontOptions (24.0f)).boldened(); }
    juce::Font bodyFont()   { return juce::Font (juce::FontOptions (14.0f)); }
    juce::Font captionFont(){ return juce::Font (juce::FontOptions (11.0f)); }
}

//==============================================================================
SyrupLNF::SyrupLNF()
{
    setColour (juce::Slider::rotarySliderFillColourId,    kAccent);
    setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0x33ffffff));
    setColour (juce::Slider::textBoxTextColourId,         kTextSoft);
    setColour (juce::Slider::textBoxOutlineColourId,      juce::Colours::transparentBlack);
    setColour (juce::ComboBox::backgroundColourId,        juce::Colour (0xff34184a));
    setColour (juce::ComboBox::textColourId,              juce::Colour (0xfff3e8ff));
    setColour (juce::ComboBox::outlineColourId,           juce::Colour (0x44ffffff));
    setColour (juce::ComboBox::arrowColourId,             kAccent);
    setColour (juce::PopupMenu::backgroundColourId,       juce::Colour (0xff241030));
    setColour (juce::PopupMenu::textColourId,             juce::Colours::white);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff7c3aed));
    setColour (juce::PopupMenu::highlightedTextColourId,  juce::Colours::white);
    setColour (juce::TextButton::buttonColourId,          juce::Colour (0xff3b1c55));
    setColour (juce::TextButton::buttonOnColourId,        kAccentHot);
    setColour (juce::TextButton::textColourOffId,         juce::Colour (0xfff3e8ff));
    setColour (juce::TextButton::textColourOnId,          juce::Colours::white);
    setColour (juce::Label::textColourId,                 kTextSoft);
}

void SyrupLNF::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                 float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                 juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (6.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    const float line = juce::jmax (3.0f, radius * 0.13f);

    juce::Path track;
    track.addCentredArc (centre.x, centre.y, radius - line, radius - line, 0.0f,
                         rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (slider.findColour (juce::Slider::rotarySliderOutlineColourId));
    g.strokePath (track, juce::PathStrokeType (line, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));

    juce::Path value;
    value.addCentredArc (centre.x, centre.y, radius - line, radius - line, 0.0f,
                         rotaryStartAngle, angle, true);
    g.setColour (slider.findColour (juce::Slider::rotarySliderFillColourId));
    g.strokePath (value, juce::PathStrokeType (line, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));

    const float knobRadius = radius * 0.42f;
    g.setColour (juce::Colour (0xff1d0f2b));
    g.fillEllipse (centre.x - knobRadius, centre.y - knobRadius, knobRadius * 2.0f, knobRadius * 2.0f);
    g.setColour (kAccent);
    g.drawEllipse (centre.x - knobRadius, centre.y - knobRadius, knobRadius * 2.0f, knobRadius * 2.0f, 1.2f);

    const juce::Point<float> from (centre.x + radius * 0.26f * std::sin (angle),
                                   centre.y - radius * 0.26f * std::cos (angle));
    const juce::Point<float> to   (centre.x + radius * 0.70f * std::sin (angle),
                                   centre.y - radius * 0.70f * std::cos (angle));
    g.drawLine (juce::Line<float> (from, to), line * 0.6f);
}

//==============================================================================
void SyrupCloneAudioProcessorEditor::FileChip::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const auto path = owner.proc.getLastRenderedPath();
    const bool hasFile = path.isNotEmpty() && juce::File (path).existsAsFile();

    juce::ColourGradient gradient (juce::Colour (0xff3b1c55), bounds.getTopLeft(),
                                   juce::Colour (0xff22102f), bounds.getBottomRight(), false);
    g.setGradientFill (gradient);
    g.fillRoundedRectangle (bounds, 10.0f);
    g.setColour (hasFile ? kAccentHot.withAlpha (0.85f) : juce::Colour (0x22ffffff));
    g.drawRoundedRectangle (bounds.reduced (0.75f), 10.0f, 1.5f);

    if (hasFile)
    {
        g.setColour (kTextSoft);
        g.setFont (captionFont());
        g.drawText ("DRAG INTO LOGIC OR YOUR DAW", getLocalBounds().reduced (12, 0).removeFromTop (16),
                    juce::Justification::centredLeft, true);

        g.setColour (juce::Colours::white);
        g.setFont (bodyFont());
        g.drawText (juce::File (path).getFileName(),
                    getLocalBounds().reduced (12, 0).withTrimmedTop (16),
                    juce::Justification::centredLeft, true);
    }
    else
    {
        g.setColour (kTextSoft.withAlpha (0.7f));
        g.setFont (bodyFont());
        g.drawText ("Render a WAV, then drag it into Logic",
                    getLocalBounds(), juce::Justification::centred);
    }
}

void SyrupCloneAudioProcessorEditor::FileChip::mouseDrag (const juce::MouseEvent&)
{
    const auto path = owner.proc.getLastRenderedPath();

    if (path.isNotEmpty() && juce::File (path).existsAsFile())
    {
        juce::StringArray files;
        files.add (path);
        juce::DragAndDropContainer::performExternalDragDropOfFiles (files, false, this);
    }
}

#if SYRUP_MODE == 1
//==============================================================================
void SyrupCloneAudioProcessorEditor::Waveform::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff22102f));
    g.fillRoundedRectangle (bounds, 8.0f);
    g.setColour (juce::Colour (0x22ffffff));
    g.drawRoundedRectangle (bounds.reduced (0.5f), 8.0f, 1.0f);

    const auto& audio = owner.proc.getCapturedAudio();
    const int n = audio.getNumSamples();

    if (n <= 0)
    {
        g.setColour (kTextSoft.withAlpha (0.6f));
        g.setFont (captionFont());
        g.drawText ("Capture a vocal to see its waveform here",
                    getLocalBounds(), juce::Justification::centred, true);
        return;
    }

    const auto inner = bounds.reduced (6.0f, 8.0f);
    const int slice = owner.proc.getSliceLengthSamples();
    const int maxStart = juce::jmax (0, n - slice);
    const float startNorm = juce::jlimit (0.0f, 1.0f, owner.proc.rotary.load());
    const int startSample = (int) std::lround (startNorm * (float) maxStart);
    const int endSample = juce::jmin (startSample + slice, n);

    // waveform: one min/max column per pixel
    const int columns = juce::jmax (1, (int) inner.getWidth());
    const float midY = inner.getCentreY();
    const float halfHeight = inner.getHeight() * 0.5f;
    const float columnWidth = inner.getWidth() / (float) columns;

    g.setColour (juce::Colour (0x18ffffff));
    g.fillRect (inner.getX(), midY - 0.5f, inner.getWidth(), 1.0f);

    g.setColour (kAccent.withAlpha (0.9f));

    for (int c = 0; c < columns; ++c)
    {
        const int s0 = (int) ((juce::int64) c * n / columns);
        const int s1 = juce::jmax (s0 + 1, (int) ((juce::int64) (c + 1) * n / columns));
        float lo = 0.0f, hi = 0.0f;

        for (int s = s0; s < s1 && s < n; ++s)
        {
            const float v = audio.getSample (0, s);
            lo = juce::jmin (lo, v);
            hi = juce::jmax (hi, v);
        }

        const float top = midY - hi * halfHeight;
        const float bottom = midY - lo * halfHeight;
        g.fillRect (juce::Rectangle<float> (inner.getX() + (float) c * columnWidth, top,
                                            juce::jmax (1.0f, columnWidth),
                                            juce::jmax (1.0f, bottom - top)));
    }

    // highlighted slice on top of the waveform
    const float x0 = inner.getX() + inner.getWidth() * (float) startSample / (float) n;
    const float x1 = inner.getX() + inner.getWidth() * (float) endSample / (float) n;
    const juce::Rectangle<float> sliceRect (x0, inner.getY() - 3.0f,
                                            juce::jmax (4.0f, x1 - x0), inner.getHeight() + 6.0f);

    g.setColour (kAccentHot.withAlpha (0.24f));
    g.fillRect (sliceRect);
    g.setColour (kAccentHot);
    g.drawRect (sliceRect, 1.5f);
    g.fillRect (juce::Rectangle<float> (sliceRect.getX() - 1.0f, sliceRect.getY(), 2.5f, sliceRect.getHeight()));
    g.fillRect (juce::Rectangle<float> (sliceRect.getRight() - 1.5f, sliceRect.getY(), 2.5f, sliceRect.getHeight()));
}

void SyrupCloneAudioProcessorEditor::Waveform::mouseDown (const juce::MouseEvent& e)
{
    moveSlice (e, true);
}

void SyrupCloneAudioProcessorEditor::Waveform::mouseDrag (const juce::MouseEvent& e)
{
    moveSlice (e, false);
}

void SyrupCloneAudioProcessorEditor::Waveform::moveSlice (const juce::MouseEvent& e, bool isMouseDown)
{
    const int n = owner.proc.getCapturedAudio().getNumSamples();
    const int slice = owner.proc.getSliceLengthSamples();
    const int maxStart = juce::jmax (0, n - slice);

    if (n <= 0 || maxStart <= 0)
        return;

    const auto inner = getLocalBounds().toFloat().reduced (6.0f, 8.0f);
    const float fraction = juce::jlimit (0.0f, 1.0f,
                                         (e.position.x - inner.getX()) / juce::jmax (1.0f, inner.getWidth()));
    const float mouseSample = fraction * (float) n;

    const float startNorm = juce::jlimit (0.0f, 1.0f, owner.proc.rotary.load());
    const float startSample = startNorm * (float) maxStart;

    if (isMouseDown)
    {
        // Keep the slice where it was grabbed; a click outside it centres it there.
        if (mouseSample >= startSample && mouseSample <= startSample + (float) slice)
            grabOffsetSamples = juce::jlimit (0.0f, (float) slice, mouseSample - startSample);
        else
            grabOffsetSamples = juce::jmin ((float) slice * 0.5f, (float) maxStart);
    }

    const float newStart = juce::jlimit (0.0f, (float) maxStart, mouseSample - grabOffsetSamples);
    owner.setStartNormFromWaveform (newStart / (float) maxStart);
}
#endif

//==============================================================================
SyrupCloneAudioProcessorEditor::SyrupCloneAudioProcessorEditor (SyrupCloneAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);
    setOpaque (true);
    setResizable (false, false);

    captureButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff5b21b6));
    captureButton.onClick = [this] { capturePressed(); };
    addAndMakeVisible (captureButton);

    renderButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xffa855f7));
    renderButton.onClick = [this] { renderPressed(); };
    addAndMakeVisible (renderButton);

    playButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff2b1638));
    playButton.onClick = [this] { playPressed(); };
    addAndMakeVisible (playButton);

    revealButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff2b1638));
    revealButton.onClick = [this] { revealPressed(); };
    addAndMakeVisible (revealButton);

    statusLabel.setFont (bodyFont());
    statusLabel.setMinimumHorizontalScale (0.75f);
    statusLabel.setJustificationType (juce::Justification::centredLeft);
    statusLabel.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (statusLabel);

    boxA.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (boxA);

    boxB.setJustificationType (juce::Justification::centredLeft);
    addChildComponent (boxB);

    rotaryA.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    rotaryA.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 74, 18);
    rotaryA.setRange (0.0, 1.0, 0.001);
    rotaryA.textFromValueFunction = [] (double v) { return juce::String ((int) std::lround (v * 100.0)) + "%"; };
    rotaryA.valueFromTextFunction = [] (const juce::String& t) { return t.getDoubleValue() / 100.0; };
    rotaryA.setValue (proc.rotary.load(), juce::dontSendNotification);
    rotaryA.onValueChange = [this]
    {
        proc.rotary.store ((float) rotaryA.getValue());
#if SYRUP_MODE == 1
        if (waveform != nullptr)
            waveform->repaint();
#endif
    };
    addAndMakeVisible (rotaryA);

#if SYRUP_MODE == 0
    boxA.addItemList (syrup::riserLengthNames, 1);
    boxB.setVisible (false);
#else
    boxA.addItemList (syrup::stutterGridNames, 1);
    boxB.addItemList (syrup::stutterRepeatNames, 1);
    boxB.setVisible (true);
#endif

    boxA.onChange = [this]
    {
        proc.choiceA.store (boxA.getSelectedItemIndex());
        notice.clear();
#if SYRUP_MODE == 1
        if (waveform != nullptr)
            waveform->repaint();   // the slice length follows the grid
#endif
    };

    boxB.onChange = [this]
    {
        proc.choiceB.store (boxB.getSelectedItemIndex());
        notice.clear();
    };

    chip = std::make_unique<FileChip> (*this);
    addAndMakeVisible (*chip);

#if SYRUP_MODE == 1
    waveform = std::make_unique<Waveform> (*this);
    addAndMakeVisible (*waveform);
#endif

    syncControlsFromProcessor();
    updateStatusText();

    setSize (400, SYRUP_MODE == 1 ? 558 : 488);
    startTimerHz (20);
}

SyrupCloneAudioProcessorEditor::~SyrupCloneAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void SyrupCloneAudioProcessorEditor::syncControlsFromProcessor()
{
    boxA.setSelectedItemIndex (juce::jlimit (0, boxA.getNumItems() - 1, proc.choiceA.load()),
                               juce::dontSendNotification);

    if (boxB.getNumItems() > 0)
        boxB.setSelectedItemIndex (juce::jlimit (0, boxB.getNumItems() - 1, proc.choiceB.load()),
                                   juce::dontSendNotification);

    rotaryA.setValue (proc.rotary.load(), juce::dontSendNotification);

#if SYRUP_MODE == 1
    if (waveform != nullptr)
        waveform->repaint();
#endif
}

void SyrupCloneAudioProcessorEditor::paint (juce::Graphics& g)
{
    juce::ColourGradient background (kBgTop, 0.0f, 0.0f, kBgBottom, 0.0f, (float) getHeight(), false);
    g.setGradientFill (background);
    g.fillAll();

    // soft glow behind the header
    g.setColour (kAccentHot.withAlpha (0.10f));
    g.fillEllipse ((float) getWidth() * 0.55f, -90.0f, 260.0f, 180.0f);

    g.setColour (juce::Colours::white);
    g.setFont (titleFont());
    g.drawText (SYRUP_MODE == 0 ? "SYRUP RISER" : "SYRUP STUTTER",
                headerArea.withTrimmedTop (2), juce::Justification::centredLeft, true);

    g.setColour (kTextSoft.withAlpha (0.75f));
    g.setFont (captionFont());
    g.drawText (SYRUP_MODE == 0 ? "REVERSE-REVERB RISER  -  CLONE" : "GRID STUTTER  -  CLONE",
                headerArea.withTrimmedTop (28), juce::Justification::centredLeft, true);

    g.setColour (kTextSoft.withAlpha (0.85f));
    g.setFont (captionFont());
    g.drawText (SYRUP_MODE == 0 ? "LENGTH" : "GRID", captionA, juce::Justification::centredLeft, true);
    g.drawText (SYRUP_MODE == 0 ? "REVERB" : "WORD", captionRotary, juce::Justification::centredLeft, true);

    if (SYRUP_MODE == 1)
        g.drawText ("REPEATS", captionB, juce::Justification::centredLeft, true);

    // audition progress: thin bar plus the current position
    {
        auto area = progressArea;
        auto bar = area.removeFromTop (6);

        g.setColour (juce::Colour (0x33ffffff));
        g.fillRoundedRectangle (bar.toFloat(), 3.0f);

        const double elapsed = proc.getPreviewElapsedSeconds();
        const double total = proc.getPreviewLengthSeconds();

        if (proc.hasPreview() && total > 0.0)
        {
            const float fraction = (float) juce::jlimit (0.0, 1.0, elapsed / total);

            if (fraction > 0.0f)
            {
                const float width = juce::jmax (6.0f, bar.toFloat().getWidth() * fraction);
                g.setColour (kAccentHot);
                g.fillRoundedRectangle (bar.toFloat().withWidth (width), 3.0f);
            }
        }

        g.setColour (kTextSoft.withAlpha (0.85f));
        g.setFont (captionFont());
        g.drawText (proc.hasPreview()
                        ? juce::String (elapsed, 2) + " s  /  " + juce::String (total, 2) + " s"
                        : juce::String ("No render yet"),
                    area.withTrimmedTop (3), juce::Justification::centredLeft, true);
    }

    g.setColour (juce::Colour (0x22ffffff));
    g.drawRoundedRectangle (juce::Rectangle<float> (0.75f, 0.75f, (float) getWidth() - 1.5f, (float) getHeight() - 1.5f),
                            14.0f, 1.0f);
}

void SyrupCloneAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (22);

    headerArea = area.removeFromTop (44);
    area.removeFromTop (14);

    captureButton.setBounds (area.removeFromTop (42));
    area.removeFromTop (8);

    statusLabel.setBounds (area.removeFromTop (20));
    area.removeFromTop (14);

    auto controls = area.removeFromTop (128);
    auto left = controls.removeFromLeft (150);

    captionA = left.removeFromTop (20);
    boxA.setBounds (left.removeFromTop (30));
    left.removeFromTop (10);

    if (SYRUP_MODE == 1)
    {
        captionB = left.removeFromTop (20);
        boxB.setBounds (left.removeFromTop (30));
    }

    captionRotary = controls.removeFromTop (20).withTrimmedLeft (16);
    rotaryA.setBounds (controls.withTrimmedLeft (16).withTrimmedRight (24).withTrimmedBottom (22));

#if SYRUP_MODE == 1
    area.removeFromTop (4);
    waveform->setBounds (area.removeFromTop (66));
    area.removeFromTop (8);
#else
    area.removeFromTop (10);
#endif

    renderButton.setBounds (area.removeFromTop (42));
    area.removeFromTop (8);

    playButton.setBounds (area.removeFromTop (34));
    area.removeFromTop (6);

    progressArea = area.removeFromTop (24);
    area.removeFromTop (6);

    auto bottom = area.removeFromTop (46);
    revealButton.setBounds (bottom.removeFromRight (92).withTrimmedTop (6).withTrimmedBottom (6));
    bottom.removeFromRight (10);
    chip->setBounds (bottom);
}

void SyrupCloneAudioProcessorEditor::timerCallback()
{
    proc.pollCaptureFinished();

    updateStatusText();

    const int captureGen = proc.captureGeneration.load();

    if (captureGen != seenCaptureGeneration)
    {
        seenCaptureGeneration = captureGen;

#if SYRUP_MODE == 1
        rotaryA.setValue (proc.rotary.load(), juce::dontSendNotification);

        if (waveform != nullptr)
            waveform->repaint();
#endif
        chip->repaint();
    }

    const int stateGen = proc.stateGeneration.load();

    if (stateGen != seenStateGeneration)
    {
        seenStateGeneration = stateGen;
        syncControlsFromProcessor();
        updateStatusText();
    }

    const bool capturingNow = proc.isCapturing();

    if (capturingNow != wasCapturing)
    {
        wasCapturing = capturingNow;

        if (capturingNow)
        {
            notice.clear();
            captureButton.setButtonText ("Stop capture  -  recording input");
            captureButton.setColour (juce::TextButton::buttonColourId, kAccentHot);
        }
        else
        {
            captureButton.setButtonText ("Capture");
            captureButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff5b21b6));
        }

        updateStatusText();
    }

    if (proc.isPreviewPlaying() != previewWasPlaying)
        refreshPlayButton();
    else if (proc.isPreviewPlaying())
        repaint (progressArea);
}

void SyrupCloneAudioProcessorEditor::updateStatusText()
{
    if (notice.isNotEmpty())
    {
        statusLabel.setColour (juce::Label::textColourId, juce::Colour (0xffffb4c8));
        statusLabel.setText (notice, juce::dontSendNotification);
        return;
    }

    statusLabel.setColour (juce::Label::textColourId, kTextSoft);

    const int bpm = (int) std::lround (proc.getTempoBpm());

    if (proc.isCapturing())
    {
        statusLabel.setText ("Capturing input... play the vocal, then press Stop",
                             juce::dontSendNotification);
        return;
    }

    const double seconds = proc.getCapturedSeconds();

    if (seconds > 0.05)
        statusLabel.setText ("Captured " + juce::String (seconds, 1) + " s  -  " + juce::String (bpm) + " BPM",
                             juce::dontSendNotification);
    else
        statusLabel.setText ("Ready  -  " + juce::String (bpm) + " BPM  -  Capture, play the vocal, Stop",
                             juce::dontSendNotification);
}

void SyrupCloneAudioProcessorEditor::capturePressed()
{
    proc.pollCaptureFinished();
    notice.clear();

    if (proc.isCapturing())
    {
        proc.stopCapture();
    }
    else
    {
        proc.startCapture();

        if (! proc.isCapturing())
            notice = "Audio is not running yet - start Logic's playback, then press Capture.";
    }

    wasCapturing = proc.isCapturing();

    if (wasCapturing)
    {
        captureButton.setButtonText ("Stop capture  -  recording input");
        captureButton.setColour (juce::TextButton::buttonColourId, kAccentHot);
    }
    else
    {
        captureButton.setButtonText ("Capture");
        captureButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff5b21b6));
    }

    updateStatusText();
    repaint();
}

void SyrupCloneAudioProcessorEditor::renderPressed()
{
    proc.pollCaptureFinished();
    notice = proc.renderToWavFile();
    refreshPlayButton();
    updateStatusText();
    chip->repaint();
    repaint();
}

void SyrupCloneAudioProcessorEditor::playPressed()
{
    if (proc.isPreviewPlaying())
    {
        proc.stopPreview();
    }
    else
    {
        if (! proc.hasPreview())
        {
            notice = "Press Render WAV first, then Play.";
            updateStatusText();
            return;
        }

        notice.clear();
        proc.startPreview();
    }

    refreshPlayButton();
    updateStatusText();
}

void SyrupCloneAudioProcessorEditor::refreshPlayButton()
{
    const bool playing = proc.isPreviewPlaying();
    previewWasPlaying = playing;

    if (playing)
    {
        playButton.setButtonText ("Stop");
        playButton.setColour (juce::TextButton::buttonColourId, kAccentHot);
    }
    else
    {
        playButton.setButtonText ("Play");
        playButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff2b1638));
    }

    repaint (progressArea);
}

void SyrupCloneAudioProcessorEditor::setStartNormFromWaveform (float norm)
{
    const float clamped = juce::jlimit (0.0f, 1.0f, norm);
    proc.rotary.store (clamped);
    rotaryA.setValue (clamped, juce::dontSendNotification);

#if SYRUP_MODE == 1
    if (waveform != nullptr)
        waveform->repaint();
#endif
}

void SyrupCloneAudioProcessorEditor::revealPressed()
{
    auto folder = proc.getOutputFolder();
    folder.createDirectory();

    const auto path = proc.getLastRenderedPath();

    if (path.isNotEmpty() && juce::File (path).existsAsFile())
        juce::File (path).revealToUser();
    else
        folder.revealToUser();
}
