#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>
#include <atomic>
#include <cstdint>
#include <vector>

class PedalKickAudioProcessor final : public juce::AudioProcessor
{
public:
    PedalKickAudioProcessor();
    ~PedalKickAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void reset() override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int) override;
    void changeProgramName(int, const juce::String&) override;

    void getStateInformation(juce::MemoryBlock& destinationData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState parameters;

private:
    struct PendingNoteOff
    {
        std::int64_t sampleTime;
        int channel;
        int note;
    };

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void flushPendingNotes(juce::MidiBuffer& midiMessages);
    bool transportHasStopped();

    juce::MidiBuffer inputMidiBuffer;
    std::vector<PendingNoteOff> pendingNoteOffs;
    std::array<bool, 16> pedalIsDown {};
    std::array<std::array<unsigned int, 128>, 16> activeNoteCounts {};
    std::int64_t nextBlockSample = 0;
    double currentSampleRate = 44100.0;
    bool wasTransportPlaying = false;
    std::atomic<bool> panicRequested { false };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PedalKickAudioProcessor)
};
