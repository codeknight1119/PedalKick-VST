#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <algorithm>
#include <cmath>

namespace
{
constexpr auto kickNoteParameter = "kickNote";
constexpr auto velocityParameter = "velocity";
constexpr auto durationParameter = "duration";
}

PedalKickAudioProcessor::PedalKickAudioProcessor()
    : AudioProcessor(BusesProperties()),
      parameters(*this, nullptr, "PedalKickState", createParameterLayout())
{
    pendingNoteOffs.reserve(128);
}

juce::AudioProcessorValueTreeState::ParameterLayout PedalKickAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID { kickNoteParameter, 1 }, "Kick MIDI Note", 0, 127, 36));
    layout.add(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID { velocityParameter, 1 }, "Velocity", 1, 127, 110));
    layout.add(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID { durationParameter, 1 }, "Trigger Duration", 10, 500, 100, "ms"));
    return layout;
}

void PedalKickAudioProcessor::prepareToPlay(double sampleRate, int)
{
    currentSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;
    nextBlockSample = 0;
    wasTransportPlaying = false;
    panicRequested.store(true, std::memory_order_release);
}

void PedalKickAudioProcessor::releaseResources()
{
    panicRequested.store(true, std::memory_order_release);
}

bool PedalKickAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return layouts.inputBuses.isEmpty() && layouts.outputBuses.isEmpty();
}

bool PedalKickAudioProcessor::transportHasStopped()
{
    const auto* audioPlayHead = getPlayHead();
    if (audioPlayHead == nullptr)
        return false;

    const auto position = audioPlayHead->getPosition();
    if (! position)
        return false;

    const auto isPlaying = position->getIsPlaying();
    const auto hasStopped = wasTransportPlaying && ! isPlaying;
    wasTransportPlaying = isPlaying;
    return hasStopped;
}

void PedalKickAudioProcessor::flushPendingNotes(juce::MidiBuffer& midiMessages)
{
    for (int channel = 0; channel < 16; ++channel)
    {
        for (int note = 0; note < 128; ++note)
        {
            if (activeNoteCounts[static_cast<std::size_t>(channel)][static_cast<std::size_t>(note)] > 0)
                midiMessages.addEvent(juce::MidiMessage::noteOff(channel + 1, note), 0);
        }
    }

    pendingNoteOffs.clear();
    for (auto& channel : activeNoteCounts)
        channel.fill(0);
    pedalIsDown.fill(false);
}

void PedalKickAudioProcessor::processBlock(juce::AudioBuffer<float>& audioBuffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    inputMidiBuffer.swapWith(midiMessages);
    midiMessages.clear();

    if (panicRequested.exchange(false, std::memory_order_acq_rel) || transportHasStopped())
        flushPendingNotes(midiMessages);

    const auto blockStart = nextBlockSample;
    const auto blockEnd = blockStart + audioBuffer.getNumSamples();
    const auto emitDueNoteOffs = [&](std::int64_t exclusiveEnd)
    {
        auto pending = pendingNoteOffs.begin();
        while (pending != pendingNoteOffs.end())
        {
            if (pending->sampleTime < exclusiveEnd)
            {
                const auto eventPosition = static_cast<int>(
                    juce::jmax<std::int64_t>(0, pending->sampleTime - blockStart));
                auto& activeCount = activeNoteCounts[static_cast<std::size_t>(pending->channel - 1)]
                                                    [static_cast<std::size_t>(pending->note)];
                if (activeCount > 0 && --activeCount == 0)
                    midiMessages.addEvent(juce::MidiMessage::noteOff(pending->channel, pending->note),
                                          eventPosition);
                pending = pendingNoteOffs.erase(pending);
            }
            else
            {
                ++pending;
            }
        }
    };

    for (const auto metadata : inputMidiBuffer)
    {
        const auto message = metadata.getMessage();
        const auto samplePosition = metadata.samplePosition;
        const auto eventTime = blockStart + samplePosition;
        emitDueNoteOffs(eventTime + 1);

        if (! message.isController() || message.getControllerNumber() != 64)
        {
            midiMessages.addEvent(message, samplePosition);
            continue;
        }

        const auto channel = message.getChannel();
        const auto channelIndex = static_cast<std::size_t>(channel - 1);
        const auto isDown = message.getControllerValue() >= 64;
        if (isDown && ! pedalIsDown[channelIndex])
        {
            const auto note = juce::jlimit(0, 127, static_cast<int>(
                parameters.getRawParameterValue(kickNoteParameter)->load()));
            const auto velocity = juce::jlimit(1, 127, static_cast<int>(
                parameters.getRawParameterValue(velocityParameter)->load()));
            const auto durationMs = juce::jlimit(10, 500, static_cast<int>(
                parameters.getRawParameterValue(durationParameter)->load()));
            const auto durationSamples = std::max<std::int64_t>(
                1, static_cast<std::int64_t>(std::llround(
                       currentSampleRate * static_cast<double>(durationMs) / 1000.0)));
            const auto noteIndex = static_cast<std::size_t>(note);

            midiMessages.addEvent(juce::MidiMessage::noteOn(channel, note, static_cast<juce::uint8>(velocity)),
                                  samplePosition);
            ++activeNoteCounts[channelIndex][noteIndex];
            pendingNoteOffs.push_back({ eventTime + durationSamples, channel, note });
        }
        pedalIsDown[channelIndex] = isDown;
    }

    inputMidiBuffer.clear();
    emitDueNoteOffs(blockEnd);

    nextBlockSample = blockEnd;
}

void PedalKickAudioProcessor::reset()
{
    panicRequested.store(true, std::memory_order_release);
}

juce::AudioProcessorEditor* PedalKickAudioProcessor::createEditor()
{
    return new PedalKickAudioProcessorEditor(*this);
}

bool PedalKickAudioProcessor::hasEditor() const { return true; }
const juce::String PedalKickAudioProcessor::getName() const { return JucePlugin_Name; }
bool PedalKickAudioProcessor::acceptsMidi() const { return true; }
bool PedalKickAudioProcessor::producesMidi() const { return true; }
bool PedalKickAudioProcessor::isMidiEffect() const { return true; }
double PedalKickAudioProcessor::getTailLengthSeconds() const { return 0.0; }
int PedalKickAudioProcessor::getNumPrograms() { return 1; }
int PedalKickAudioProcessor::getCurrentProgram() { return 0; }
void PedalKickAudioProcessor::setCurrentProgram(int) {}
const juce::String PedalKickAudioProcessor::getProgramName(int) { return {}; }
void PedalKickAudioProcessor::changeProgramName(int, const juce::String&) {}

void PedalKickAudioProcessor::getStateInformation(juce::MemoryBlock& destinationData)
{
    if (const auto state = parameters.copyState(); auto xml = state.createXml())
        copyXmlToBinary(*xml, destinationData);
}

void PedalKickAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (const auto xml = getXmlFromBinary(data, sizeInBytes))
    {
        if (xml->hasTagName(parameters.state.getType()))
            parameters.replaceState(juce::ValueTree::fromXml(*xml));
        panicRequested.store(true, std::memory_order_release);
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PedalKickAudioProcessor();
}
