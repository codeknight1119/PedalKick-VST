#include "PluginEditor.h"

PedalKickAudioProcessorEditor::PedalKickAudioProcessorEditor(PedalKickAudioProcessor& audioProcessor)
    : AudioProcessorEditor(&audioProcessor), processor(audioProcessor)
{
    const auto configureRow = [this](juce::Label& label, juce::Slider& slider, const juce::String& text)
    {
        label.setText(text, juce::dontSendNotification);
        label.setJustificationType(juce::Justification::centredLeft);
        addAndMakeVisible(label);

        slider.setSliderStyle(juce::Slider::LinearHorizontal);
        slider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 72, 24);
        addAndMakeVisible(slider);
    };

    configureRow(kickNoteLabel, kickNoteSlider, "Kick MIDI Note");
    configureRow(velocityLabel, velocitySlider, "Velocity");
    configureRow(durationLabel, durationSlider, "Trigger Duration");
    durationSlider.setTextValueSuffix(" ms");

    kickNoteAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.parameters, "kickNote", kickNoteSlider);
    velocityAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.parameters, "velocity", velocitySlider);
    durationAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.parameters, "duration", durationSlider);

    setSize(420, 156);
}

void PedalKickAudioProcessorEditor::paint(juce::Graphics& graphics)
{
    graphics.fillAll(getLookAndFeel().findColour(juce::ResizableWindow::backgroundColourId));
}

void PedalKickAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(16, 10);
    constexpr int rowHeight = 42;
    constexpr int labelWidth = 140;
    for (auto* row : { &kickNoteLabel, &velocityLabel, &durationLabel })
    {
        auto bounds = area.removeFromTop(rowHeight);
        row->setBounds(bounds.removeFromLeft(labelWidth));
    }

    auto sliderArea = getLocalBounds().reduced(16, 10);
    for (auto* slider : { &kickNoteSlider, &velocitySlider, &durationSlider })
    {
        auto bounds = sliderArea.removeFromTop(rowHeight);
        bounds.removeFromLeft(labelWidth);
        slider->setBounds(bounds);
    }
}
