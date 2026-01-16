// SaturationEngine.h
#pragma once

#include <JuceHeader.h>

class SaturationEngine
{
public:
    SaturationEngine() = default;

    void prepare(double sampleRate)
    {
        // Initialize oversampling (4x for anti-aliasing)
        juce::dsp::ProcessSpec spec;
        spec.sampleRate = sampleRate;
        spec.maximumBlockSize = 1024;
        spec.numChannels = 2;

        oversampling = std::make_unique<juce::dsp::Oversampling<float>>(
            2, 4, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR);
        oversampling->initProcessing(spec.maximumBlockSize);

        // DC blocker to remove offset from asymmetrical saturation
        dcBlocker.coefficients = juce::dsp::IIR::Coefficients<float>::makeHighPass(
            sampleRate * 4.0f,  // Oversampled rate
            20.0f);
        juce::dsp::ProcessSpec oversampledSpec;
        oversampledSpec.sampleRate = sampleRate * 4.0f;
        oversampledSpec.maximumBlockSize = 1024 * 4;
        oversampledSpec.numChannels = 2;
        dcBlocker.prepare(oversampledSpec);

        // Parameter smoothing
        saturationSmoothed.reset(sampleRate, 0.05);  // 50ms smoothing
    }

    void reset()
    {
        saturationSmoothed.setCurrentAndTargetValue(0.5f);
    }

    void setSaturation(float newSaturation)
    {
        saturationSmoothed.setTargetValue(juce::jlimit(0.0f, 1.0f, newSaturation));
    }

    float processSample(float inputSample) noexcept
    {
        // For single-sample processing (keeping compatibility)
        // This is less optimal but maintains the interface
        float sat = saturationSmoothed.getNextValue();

        // Map saturation to drive (1x to 10x)
        float drive = 1.0f + sat * 9.0f;

        // Apply saturation with multiple algorithms
        float processed = hybridSaturation(inputSample * drive, sat);

        // Apply makeup gain
        float makeup = 1.0f / std::sqrt(drive);

        return processed * makeup;
    }

    void processBlock(juce::AudioBuffer<float>& buffer)
    {
        if (!oversampling) return;

        // Process with oversampling for best quality
        auto block = juce::dsp::AudioBlock<float>(buffer);
        auto context = oversampling->processSamplesUp(block);

        const int numChannels = context.getNumChannels();
        const int numSamples = context.getNumSamples();

        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto* data = context.getChannelPointer(ch);

            for (int i = 0; i < numSamples; ++i)
            {
                float sat = saturationSmoothed.getNextValue();
                float drive = 1.0f + sat * 9.0f;

                // Process at oversampled rate
                float processed = hybridSaturation(data[i] * drive, sat);
                float makeup = 1.0f / std::sqrt(drive);

                data[i] = processed * makeup;
            }
        }

        oversampling->processSamplesDown(block);

        // Apply DC blocker
        dcBlocker.process(juce::dsp::ProcessContextReplacing<float>(block));
    }

private:
    // Hybrid saturation: switches between algorithms based on intensity
    float hybridSaturation(float x, float saturation) noexcept
    {
        // Soft saturation for subtle effects
        if (saturation < 0.33f)
        {
            return polynomialSaturation(x);
        }
        // Medium saturation
        else if (saturation < 0.66f)
        {
            return tanhSaturation(x);
        }
        // Heavy saturation
        else
        {
            return tapeSaturation(x);
        }
    }

    // Smooth polynomial saturation (subtle harmonics)
    float polynomialSaturation(float x) noexcept
    {
        float x2 = x * x;
        float x4 = x2 * x2;
        return x * (1.0f - x2 / 6.0f + x4 / 120.0f);
    }

    // Standard tanh saturation (analog-style)
    float tanhSaturation(float x) noexcept
    {
        return std::tanh(x);
    }

    // Tape-style saturation with soft clipping
    float tapeSaturation(float x) noexcept
    {
        // Soft clipping like analog tape
        if (x > 1.0f) return 1.0f - std::exp(-x);
        if (x < -1.0f) return -1.0f + std::exp(x);

        // Cubic soft clipping
        return x - (x * x * x) / 3.0f;
    }

    // Add harmonic content (optional)
    float addHarmonics(float x, float drive) noexcept
    {
        // Add subtle even harmonics (like tube saturation)
        float evenHarmonics = 0.05f * drive * (x * x);
        // Add odd harmonics (like transformer saturation)
        float oddHarmonics = 0.03f * drive * (x * x * x);

        return x + evenHarmonics + oddHarmonics;
    }

    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;
    juce::dsp::IIR::Filter<float> dcBlocker;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> saturationSmoothed{ 0.5f };
};