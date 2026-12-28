#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Dsp.h"
#include <cmath>

SyrupCloneAudioProcessor::SyrupCloneAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
}

void SyrupCloneAudioProcessor::prepareToPlay (double sampleRate, int)
{
    if (std::abs (sampleRate - workingSampleRate) > 1.0)
    {
        capturedAudio.setSize (1, 0);   // a capture made at another rate would play back at the wrong pitch

        previewPlaying.store (false);
        previewPos.store (0);
        previewLength.store (0);
    }

    workingSampleRate = sampleRate;

    const int maxLength = (int) (sampleRate * syrup::kMaxCaptureSeconds) + 1;
    captureBuffer.setSize (1, maxLength, false, true, false);
    captureBuffer.clear();
    captureWritePos.store (0);
    capturing.store (false);
    captureFull.store (false);
}

bool SyrupCloneAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in  = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();

    if (in != out)
        return false;

    return in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo();
}

void SyrupCloneAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    // Keep the host tempo up to date for the grid-locked render.
    bool hostIsPlaying = false;

    if (auto* playHead = getPlayHead())
    {
        if (auto position = playHead->getPosition())
        {
            hostIsPlaying = position->getIsPlaying();

            if (auto bpm = position->getBpm())
            {
                const float value = (float) *bpm;

                if (value > 20.0f && value < 400.0f)
                    currentBpm.store (value);
            }
        }
    }

    if (capturing.load())
    {
        const int numSamples = buffer.getNumSamples();
        const int numChannels = juce::jmax (1, buffer.getNumChannels());
        const int maxLength = captureBuffer.getNumSamples();
        int pos = captureWritePos.load();

        if (maxLength <= 0)
        {
            capturing.store (false);
        }
        else
        {
            for (int i = 0; i < numSamples; ++i)
            {
                if (pos >= maxLength)
                {
                    capturing.store (false);
                    captureFull.store (true);
                    break;
                }

                float sum = 0.0f;

                for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                    sum += buffer.getSample (ch, i);

                captureBuffer.setSample (0, pos, sum / (float) numChannels);
                ++pos;
            }

            captureWritePos.store (pos);

            if (pos >= maxLength)
            {
                capturing.store (false);
                captureFull.store (true);
            }
        }
    }

    // Audition: play the last render over the output while the host transport is
    // stopped. It is muted the moment the transport starts.
    if (previewPlaying.load())
    {
        if (hostIsPlaying)
        {
            previewPlaying.store (false);
            previewPos.store (0);
        }
        else
        {
            const int length = previewLength.load();
            int pos = previewPos.load();

            if (length <= 0)
            {
                previewPlaying.store (false);
                previewPos.store (0);
            }
            else
            {
                const int numSamples = buffer.getNumSamples();
                const int numChannels = buffer.getNumChannels();

                for (int i = 0; i < numSamples && pos < length; ++i, ++pos)
                {
                    const float value = previewBuffer.getSample (0, pos);

                    for (int ch = 0; ch < numChannels; ++ch)
                        buffer.addSample (ch, i, value);
                }

                if (pos >= length)
                {
                    previewPlaying.store (false);
                    previewPos.store (0);
                }
                else
                {
                    previewPos.store (pos);
                }
            }
        }
    }

    audioBlocks.fetch_add (1);
}

void SyrupCloneAudioProcessor::startPreview()
{
    if (previewLength.load() <= 0)
        return;

    // Mixing in happens after the capture block, so the preview is never recorded.
    previewPos.store (0);
    previewPlaying.store (true);
}

void SyrupCloneAudioProcessor::stopPreview()
{
    previewPlaying.store (false);
    previewPos.store (0);
}

double SyrupCloneAudioProcessor::getPreviewElapsedSeconds() const noexcept
{
    return (double) previewPos.load() / juce::jmax (1.0, workingSampleRate);
}

double SyrupCloneAudioProcessor::getPreviewLengthSeconds() const noexcept
{
    return (double) previewLength.load() / juce::jmax (1.0, workingSampleRate);
}

void SyrupCloneAudioProcessor::startCapture()
{
    if (captureBuffer.getNumSamples() <= 0)
        return;   // nothing prepared to record into yet

    captureFull.store (false);
    captureWritePos.store (0);
    capturing.store (true);
}

void SyrupCloneAudioProcessor::stopCapture()
{
    const bool wasCapturing = capturing.exchange (false);
    captureFull.store (false);

    if (wasCapturing)
    {
        // Give the audio thread time to pass through a block or two so nothing is
        // half-written while we take the snapshot.
        const int blocksAtStop = audioBlocks.load();

        for (int i = 0; i < 40 && audioBlocks.load() < blocksAtStop + 2; ++i)
            juce::Thread::sleep (10);
    }

    // Only take a new snapshot when there is something that was not snapshotted
    // yet, so pressing Stop twice never wipes the phrase already captured.
    if (captureWritePos.load() > 0)
        snapshotCapture();
}

void SyrupCloneAudioProcessor::pollCaptureFinished()
{
    if (! captureFull.exchange (false))
        return;

    if (captureWritePos.load() > 0)
    {
        // The audio thread stopped writing the moment the buffer filled, so the
        // data is complete; snapshot it so the render button has something to use.
        juce::Thread::sleep (5);
        snapshotCapture();
    }
}

double SyrupCloneAudioProcessor::getCapturedSeconds() const noexcept
{
    return (double) capturedAudio.getNumSamples() / juce::jmax (1.0, workingSampleRate);
}

int SyrupCloneAudioProcessor::getSliceLengthSamples() const noexcept
{
#if SYRUP_MODE == 1
    const double beats = (choiceA.load() <= 0 ? 0.25 : 0.5);   // 1/16 or 1/8, same as makeStutter
    const double bpm = juce::jlimit (40.0, 240.0, (double) currentBpm.load());
    return juce::jmax (1, (int) std::llround (beats * 60.0 / bpm * workingSampleRate));
#else
    return 0;
#endif
}

void SyrupCloneAudioProcessor::snapshotCapture()
{
    const int length = juce::jlimit (0, captureBuffer.getNumSamples(), captureWritePos.load());
    capturedAudio.setSize (1, length);
    capturedAudio.clear();

    if (length > 0)
        capturedAudio.copyFrom (0, 0, captureBuffer, 0, 0, length);

    captureWritePos.store (0);
    captureFull.store (false);

    // Trim leading and trailing silence so the phrase starts clean.
    if (length > 0)
    {
        const float threshold = juce::jmax (1.0e-4f, capturedAudio.getMagnitude (0, length) * 0.01f);
        const int margin = (int) (0.005 * workingSampleRate);
        int first = 0;
        int last = length - 1;

        while (first < last && std::abs (capturedAudio.getSample (0, first)) < threshold)
            ++first;

        while (last > first && std::abs (capturedAudio.getSample (0, last)) < threshold)
            --last;

        if (last > first)
        {
            first = juce::jmax (0, first - margin);
            last  = juce::jmin (length - 1, last + margin);
            capturedAudio = juce::AudioBuffer<float> (1, last - first + 1);
            capturedAudio.copyFrom (0, 0, captureBuffer, 0, first, last - first + 1);
        }
    }

    if (capturedAudio.getNumSamples() > 0)
        autoPlaceStutterStart();

    captureGeneration.fetch_add (1);
}

void SyrupCloneAudioProcessor::autoPlaceStutterStart()
{
#if SYRUP_MODE == 1
    const int n = capturedAudio.getNumSamples();
    const double beats = (choiceA.load() <= 0 ? 0.25 : 0.5);
    const int slice = juce::jmax (1, (int) std::llround (beats * 60.0 / juce::jlimit (40.0, 240.0, (double) currentBpm.load()) * workingSampleRate));

    if (n <= slice)
    {
        rotary.store (0.0f);
        return;
    }

    const int maxStart = n - slice;
    const int step = juce::jmax (1, slice / 4);
    int bestStart = 0;
    double bestEnergy = -1.0;

    for (int start = 0; start <= maxStart; start += step)
    {
        double sum = 0.0;

        for (int i = 0; i < slice; ++i)
        {
            const double v = capturedAudio.getSample (0, start + i);
            sum += v * v;
        }

        if (sum > bestEnergy)
        {
            bestEnergy = sum;
            bestStart = start;
        }
    }

    rotary.store ((float) bestStart / (float) maxStart);
#else
    juce::ignoreUnused (workingSampleRate);
#endif
}

juce::File SyrupCloneAudioProcessor::getOutputFolder() const
{
    if (outputFolder != juce::File())
        return outputFolder;

    // Logic runs inside the Mac App Store sandbox, so ~/Music can be refused.
    // Take the friendliest folder that actually accepts a file.
    juce::Array<juce::File> candidates;
    candidates.add (juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Syrup Clone"));
    candidates.add (juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Syrup Clone"));
    candidates.add (juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Syrup Clone"));
    candidates.add (juce::File ("/Users/Shared/Syrup Clone"));
    candidates.add (juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("Syrup Clone"));

    for (auto& candidate : candidates)
    {
        const auto created = candidate.createDirectory();

        if (! created.wasOk() && ! candidate.isDirectory())
            continue;

        // Real write test: Logic's sandbox can say a folder is writable and then
        // refuse the file, so try to make and remove a probe file.
        auto probe = candidate.getChildFile (".syrup_write_test");

        {
            std::unique_ptr<juce::FileOutputStream> stream (probe.createOutputStream());

            if (stream == nullptr)
                continue;

            const bool wrote = stream->write ("ok", 2) == 2;
            stream->flush();
            stream.reset();
            probe.deleteFile();

            if (! wrote)
                continue;
        }

        outputFolder = candidate;
        return outputFolder;
    }

    outputFolder = candidates.getLast();
    return outputFolder;
}

juce::String SyrupCloneAudioProcessor::renderToWavFile()
{
    if (capturedAudio.getNumSamples() < (int) (0.05 * workingSampleRate))
        return "Nothing captured yet. Press Capture, play your vocal, then press Stop.";

    const double bpm = juce::jlimit (40.0, 240.0, (double) currentBpm.load());
    const int bpmRounded = (int) std::llround (bpm);

    juce::AudioBuffer<float> rendered;
    juce::String fileName;

#if SYRUP_MODE == 0
    const int lengthIndex = juce::jlimit (0, 6, choiceA.load());
    rendered = syrup::makeRiser (capturedAudio, workingSampleRate, bpm,
                                 syrup::riserLengthBeats[lengthIndex], rotary.load());
    fileName = "SyrupRiser_" + juce::String (bpmRounded) + "bpm_"
                 + juce::String (syrup::riserLengthNames[lengthIndex]).replaceCharacter ('/', '-') + ".wav";
#else
    const int gridIndex = juce::jlimit (0, 1, choiceA.load());
    const int repeatIndex = juce::jlimit (0, 3, choiceB.load());
    rendered = syrup::makeStutter (capturedAudio, workingSampleRate, bpm,
                                   gridIndex, syrup::stutterRepeatValues[repeatIndex], rotary.load());
    fileName = "SyrupStutter_" + juce::String (bpmRounded) + "bpm_"
                 + juce::String (syrup::stutterGridNames[gridIndex]).replaceCharacter ('/', '-') + "_x"
                 + syrup::stutterRepeatNames[repeatIndex] + ".wav";
#endif

    if (rendered.getNumSamples() <= 0)
        return "The capture was too short to render.";

    auto folder = getOutputFolder();
    folder.createDirectory();

    auto file = folder.getChildFile (fileName);

    if (! syrup::writeWav24 (rendered, workingSampleRate, file))
        return "Could not write the WAV to " + folder.getFullPathName();

    lastRenderedPath = file.getFullPathName();

    // Hand the fresh render to the audition player. Wait for a couple of blocks
    // after stopping so the audio thread is not reading the old buffer.
    previewPlaying.store (false);
    previewPos.store (0);
    previewLength.store (0);

    const int blocksAtRender = audioBlocks.load();

    for (int i = 0; i < 40 && audioBlocks.load() < blocksAtRender + 2; ++i)
        juce::Thread::sleep (5);

    previewBuffer.makeCopyOf (rendered, true);
    previewLength.store (previewBuffer.getNumSamples());

    return {};
}

void SyrupCloneAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::XmlElement xml ("SyrupCloneState");
    xml.setAttribute ("choiceA", choiceA.load());
    xml.setAttribute ("choiceB", choiceB.load());
    xml.setAttribute ("rotary", (double) rotary.load());

    juce::MemoryOutputStream stream (destData, false);
    xml.writeTo (stream);
}

void SyrupCloneAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = juce::parseXML (juce::String::fromUTF8 ((const char*) data, sizeInBytes));

    if (xml == nullptr || ! xml->hasTagName ("SyrupCloneState"))
        return;

    choiceA.store (juce::jlimit (0, 6, xml->getIntAttribute ("choiceA", choiceA.load())));
    choiceB.store (juce::jlimit (0, 3, xml->getIntAttribute ("choiceB", choiceB.load())));
    rotary.store (juce::jlimit (0.0f, 1.0f, (float) xml->getDoubleAttribute ("rotary", rotary.load())));

    stateGeneration.fetch_add (1);
}

juce::AudioProcessorEditor* SyrupCloneAudioProcessor::createEditor()
{
    return new SyrupCloneAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SyrupCloneAudioProcessor();
}
