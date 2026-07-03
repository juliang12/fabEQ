#include "EQBand.h"

EQBand::EQBand() {}

void EQBand::prepare(double sampleRate, int blockSize)
{
    currentSampleRate = sampleRate;
    juce::dsp::ProcessSpec spec;
    spec.sampleRate       = sampleRate;
    spec.maximumBlockSize = (juce::uint32)blockSize;
    spec.numChannels      = 2;
    filter.prepare(spec);
}

juce::dsp::IIR::Coefficients<float>::Ptr EQBand::makeCoefficients(
    const EQBandParams& p, double sr) const
{
    using C = juce::dsp::IIR::Coefficients<float>;

    switch (p.type)
    {
        case FilterType::Peak:
            return C::makePeakFilter((float)sr, p.frequency, p.q, juce::Decibels::decibelsToGain(p.gainDB));
        case FilterType::LowShelf:
            return C::makeLowShelf((float)sr, p.frequency, p.q, juce::Decibels::decibelsToGain(p.gainDB));
        case FilterType::HighShelf:
            return C::makeHighShelf((float)sr, p.frequency, p.q, juce::Decibels::decibelsToGain(p.gainDB));
        case FilterType::LowPass:
            return C::makeLowPass((float)sr, p.frequency, p.q);
        case FilterType::HighPass:
            return C::makeHighPass((float)sr, p.frequency, p.q);
        case FilterType::Notch:
            return C::makeNotch((float)sr, p.frequency, p.q);
        case FilterType::BandPass:
            return C::makeBandPass((float)sr, p.frequency, p.q);
        case FilterType::AllPass:
            return C::makeAllPass((float)sr, p.frequency, p.q);
        default:
            return C::makePeakFilter((float)sr, p.frequency, p.q, 1.0f);
    }
}

void EQBand::updateCoefficients(const EQBandParams& params)
{
    currentParams = params;
    *filter.state = *makeCoefficients(params, currentSampleRate);
}

void EQBand::process(juce::dsp::AudioBlock<float>& block)
{
    if (!currentParams.enabled)
        return;

    juce::dsp::ProcessContextReplacing<float> ctx(block);
    filter.process(ctx);
}

void EQBand::reset()
{
    filter.reset();
}

double EQBand::getMagnitudeForFrequency(double freq, double sr) const
{
    if (!currentParams.enabled)
        return 1.0;

    auto coeffs = makeCoefficients(currentParams, sr);
    return coeffs->getMagnitudeForFrequency(freq, sr);
}
