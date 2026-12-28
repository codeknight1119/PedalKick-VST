#pragma once

#include "PluginProcessor.h"

class PedalKickAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit PedalKickAudioProcessorEditor(PedalKickAudioProcessor&);
    ~PedalKickAudioProcessorEditor() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    PedalKickAudioProcessor& processor;
    juce::Label kickNoteLabel;
    juce::Label velocityLabel;
    juce::Label durationLabel;
    juce::Slider kickNoteSlider;
    juce::Slider velocitySlider;
    juce::Slider durationSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> kickNoteAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> velocityAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> durationAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PedalKickAudioProcessorEditor)
};
