#pragma once
#include <JuceHeader.h>

enum class FilterType
{
    Peak = 0,
    LowShelf,
    HighShelf,
    LowPass,
    HighPass,
    Notch,
    BandPass,
    AllPass
};

struct EQBandParams
{
    float frequency  = 1000.0f;
    float gainDB     = 0.0f;
    float q          = 0.707f;
    FilterType type  = FilterType::Peak;
    bool  enabled    = true;
};

class EQBand
{
public:
    EQBand();

    void prepare(double sampleRate, int blockSize);
    void updateCoefficients(const EQBandParams& params);
    void process(juce::dsp::AudioBlock<float>& block);
    void reset();

    // Returns magnitude response (linear) at given frequency
    double getMagnitudeForFrequency(double freq, double sr) const;

private:
    juce::dsp::ProcessorDuplicator<
        juce::dsp::IIR::Filter<float>,
        juce::dsp::IIR::Coefficients<float>> filter;

    double currentSampleRate = 44100.0;
    EQBandParams currentParams;

    juce::dsp::IIR::Coefficients<float>::Ptr makeCoefficients(
        const EQBandParams& p, double sr) const;
};
