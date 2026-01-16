// PluginEditor.h
#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "BlackMetalKnobLNF.h"

//==============================================================================
// Small LCD Display (Per-Parameter Value)
//==============================================================================
class SmallLcdDisplay final : public juce::Component
{
public:
    SmallLcdDisplay() { setSize(100, 40); }

    void paint(juce::Graphics& g) override {
        // LCD background
        g.fillAll(juce::Colour(120, 140, 100));
        g.setColour(juce::Colour(60, 70, 50));
        g.drawRect(getLocalBounds(), 2);

        // Label text
        g.setColour(juce::Colour(20, 25, 15));
        g.setFont(juce::Font(juce::Font::getDefaultMonospacedFontName(), 12.0f, juce::Font::bold));
        g.drawText(label, 2, 2, getWidth() - 4, 16, juce::Justification::centred, false);

        // Value text
        g.setFont(juce::Font(juce::Font::getDefaultMonospacedFontName(), 14.0f, juce::Font::plain));
        g.drawText(valueText, 2, 20, getWidth() - 4, 16, juce::Justification::centred, false);
    }

    void setLabel(const juce::String& text) { label = text; repaint(); }
    void setValue(const juce::String& text) { if (valueText != text) { valueText = text; repaint(); } }

private:
    juce::String label, valueText;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SmallLcdDisplay)
};

//==============================================================================
// Main Plugin Editor
//==============================================================================
class PluginEditor : public juce::AudioProcessorEditor,
    public juce::Slider::Listener  // Need this to update LCD
{
public:
    explicit PluginEditor(PluginProcessor&);
    ~PluginEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

    // Slider listener callback
    void sliderValueChanged(juce::Slider* slider) override;

private:
    PluginProcessor& audioProcessor;

    // GUI Components
    juce::Slider saturationSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> saturationAttachment;

    juce::Label titleLabel;
    SmallLcdDisplay lcdDisplay;  // Our new LCD!

    // Custom LookAndFeel
    BlackMetalKnobLNF blackMetalLNF;

    // Helper to update LCD display
    void updateLcdDisplay();

    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PluginEditor)
};