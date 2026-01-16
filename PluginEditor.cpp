// PluginEditor.cpp
#include "PluginEditor.h"

//==============================================================================
PluginEditor::PluginEditor(PluginProcessor& p)
    : AudioProcessorEditor(&p)
    , audioProcessor(p)
{
    // Set the size of the plugin window (JSF++ standard: 400x300 for simple plugins)
    setSize(400, 300);
    setResizable(false, false);

    // Set up custom LookAndFeel
    saturationSlider.setLookAndFeel(&blackMetalLNF);

    // Configure saturation slider
    saturationSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    saturationSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);  // Hide default text box
    saturationSlider.setRange(0.0, 100.0, 1.0);

    // Add slider listener
    saturationSlider.addListener(this);

    addAndMakeVisible(saturationSlider);

    // Attach slider to the processor's parameter
    saturationAttachment.reset(
        new juce::AudioProcessorValueTreeState::SliderAttachment(
            audioProcessor.parameters,
            "saturation",
            saturationSlider
        )
    );

    // Configure title label
    titleLabel.setText("SATURATION TWO", juce::dontSendNotification);
    titleLabel.setFont(juce::Font(24.0f, juce::Font::bold));
    titleLabel.setColour(juce::Label::textColourId, juce::Colour(220, 220, 220));
    titleLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(titleLabel);

    // Configure LCD display
    lcdDisplay.setLabel("SATv2");
    lcdDisplay.setValue("50%");
    addAndMakeVisible(lcdDisplay);

    // Initial LCD update
    updateLcdDisplay();
}

PluginEditor::~PluginEditor()
{
    saturationSlider.setLookAndFeel(nullptr);
}

//==============================================================================
void PluginEditor::sliderValueChanged(juce::Slider* slider)
{
    if (slider == &saturationSlider)
    {
        updateLcdDisplay();
    }
}

//==============================================================================
void PluginEditor::updateLcdDisplay()
{
    const float value = saturationSlider.getValue();

    // Create formatted string (e.g., "75%" or "100%")
    juce::String valueStr;
    valueStr << juce::String(value, 0) << "%";

    // Determine saturation type based on value
    juce::String typeStr;
    juce::String labelStr;

    if (value < 33.0f)
    {
        typeStr = "POLY";
        labelStr = "SOFT";
    }
    else if (value < 66.0f)
    {
        typeStr = "TANH";
        labelStr = "ANALOG";
    }
    else
    {
        typeStr = "TAPE";
        labelStr = "HARD";
    }

    // Update LCD
    lcdDisplay.setLabel(typeStr);
    lcdDisplay.setValue(valueStr + " " + labelStr);
}

//==============================================================================
void PluginEditor::paint(juce::Graphics& g)
{
    // Fill background with dark gradient
    juce::ColourGradient grad(
        juce::Colour(20, 20, 25), 0.0f, 0.0f,
        juce::Colour(10, 10, 15), 0.0f, static_cast<float>(getHeight()),
        false
    );
    g.setGradientFill(grad);
    g.fillAll();

    // Draw subtle grid pattern
    g.setColour(juce::Colour(40, 40, 45));
    for (int x = 0; x < getWidth(); x += 20)
        g.drawLine(static_cast<float>(x), 0.0f, static_cast<float>(x), static_cast<float>(getHeight()), 0.5f);

    for (int y = 0; y < getHeight(); y += 20)
        g.drawLine(0.0f, static_cast<float>(y), static_cast<float>(getWidth()), static_cast<float>(y), 0.5f);

    // Draw border
    g.setColour(juce::Colour(50, 50, 55));
    g.drawRect(getLocalBounds(), 2);

    // Draw footer
    g.setColour(juce::Colour(100, 100, 105));
    g.setFont(12.0f);
    g.drawFittedText("WXYZ",
        getLocalBounds().removeFromBottom(30),
        juce::Justification::centred, 1);

    // Draw subtle glow around LCD for better visibility
    g.setColour(juce::Colour(150, 160, 130).withAlpha(0.3f));
    g.drawRoundedRectangle(lcdDisplay.getBounds().toFloat().expanded(2.0f), 3.0f, 1.0f);

    // ========== ADD THIS SECTION ==========
    // Draw saturation type indicator (optional visual feedback)
    g.setColour(juce::Colour(150, 160, 130).withAlpha(0.5f));
    g.setFont(10.0f);

    juce::String typeIndicator;
    if (saturationSlider.getValue() < 33.0f)
        typeIndicator = "Smooth";
    else if (saturationSlider.getValue() < 66.0f)
        typeIndicator = "Smooth";
    else
        typeIndicator = "Heavy";

    g.drawText(typeIndicator + " Saturation",
        lcdDisplay.getX(),
        lcdDisplay.getBottom() + 5,
        lcdDisplay.getWidth(),
        15,
        juce::Justification::centred);
}

//==============================================================================
void PluginEditor::resized()
{
    // Title area
    titleLabel.setBounds(0, 20, getWidth(), 40);

    // Slider area
    const int sliderSize = 120;
    const int sliderX = (getWidth() - sliderSize) / 2;
    const int sliderY = 80;  // Adjusted for LCD display

    saturationSlider.setBounds(sliderX, sliderY, sliderSize, sliderSize);

    // LCD display positioned below the knob
    const int lcdWidth = 100;
    const int lcdHeight = 40;
    const int lcdX = (getWidth() - lcdWidth) / 2;
    const int lcdY = sliderY + sliderSize + 10;  // 10 pixels below knob

    lcdDisplay.setBounds(lcdX, lcdY, lcdWidth, lcdHeight);
}