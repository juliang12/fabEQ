#include "PluginProcessor.h"
#include "PluginEditor.h"

static juce::String bandParamID(int band, const char* param)
{
    return juce::String("band") + juce::String(band) + "_" + param;
}

juce::AudioProcessorValueTreeState::ParameterLayout FabEQProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    for (int i = 0; i < NUM_BANDS; ++i)
    {
        // Frequency: 20 Hz – 20 kHz (logarithmic)
        layout.add(std::make_unique<juce::AudioParameterFloat>(
            bandParamID(i, "freq"),
            "Band " + juce::String(i + 1) + " Freq",
            juce::NormalisableRange<float>(20.0f, 20000.0f, 0.1f, 0.25f),
            defaultFrequencies[i]));

        // Gain: -24 dB to +24 dB
        layout.add(std::make_unique<juce::AudioParameterFloat>(
            bandParamID(i, "gain"),
            "Band " + juce::String(i + 1) + " Gain",
            juce::NormalisableRange<float>(-24.0f, 24.0f, 0.1f),
            0.0f));

        // Q: 0.1 to 10
        layout.add(std::make_unique<juce::AudioParameterFloat>(
            bandParamID(i, "q"),
            "Band " + juce::String(i + 1) + " Q",
            juce::NormalisableRange<float>(0.1f, 10.0f, 0.01f, 0.5f),
            0.707f));

        // Filter type
        layout.add(std::make_unique<juce::AudioParameterChoice>(
            bandParamID(i, "type"),
            "Band " + juce::String(i + 1) + " Type",
            juce::StringArray{ "Peak", "LowShelf", "HighShelf", "LowPass", "HighPass", "Notch", "BandPass", "AllPass" },
            0));

        // Enabled
        layout.add(std::make_unique<juce::AudioParameterBool>(
            bandParamID(i, "enabled"),
            "Band " + juce::String(i + 1) + " Enable",
            i < 2)); // first 2 bands enabled by default
    }

    layout.add(std::make_unique<juce::AudioParameterBool>(
        "bypass", "Bypass", false));

    return layout;
}

// Default frequencies for 8 bands (spread logarithmically)
const float FabEQProcessor::defaultFrequencies[NUM_BANDS] =
    { 60.0f, 150.0f, 300.0f, 700.0f, 1500.0f, 4000.0f, 8000.0f, 16000.0f };

FabEQProcessor::FabEQProcessor()
    : AudioProcessor(BusesProperties()
          .withInput ("Input",  juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "Parameters", createParameterLayout())
{
}

FabEQProcessor::~FabEQProcessor() {}

void FabEQProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    currentBlockSize  = samplesPerBlock;

    for (int i = 0; i < NUM_BANDS; ++i)
        bands[i].prepare(sampleRate, samplesPerBlock);

    syncBandsFromAPVTS();
}

void FabEQProcessor::releaseResources()
{
    for (auto& b : bands)
        b.reset();
}

void FabEQProcessor::syncBandsFromAPVTS()
{
    for (int i = 0; i < NUM_BANDS; ++i)
    {
        EQBandParams p;
        p.frequency = apvts.getRawParameterValue(bandParamID(i, "freq"))->load();
        p.gainDB    = apvts.getRawParameterValue(bandParamID(i, "gain"))->load();
        p.q         = apvts.getRawParameterValue(bandParamID(i, "q"))->load();
        p.type      = static_cast<FilterType>(
            (int)apvts.getRawParameterValue(bandParamID(i, "type"))->load());
        p.enabled   = apvts.getRawParameterValue(bandParamID(i, "enabled"))->load() > 0.5f;
        bands[i].updateCoefficients(p);
    }
}

void FabEQProcessor::pushSampleToFifo(float sample)
{
    if (fifoIndex == FFT_SIZE)
    {
        if (!nextFFTBlockReady)
        {
            std::copy(fifo.begin(), fifo.end(), fftData.begin());
            std::fill(fftData.begin() + FFT_SIZE, fftData.end(), 0.0f);
            nextFFTBlockReady = true;
        }
        fifoIndex = 0;
    }
    fifo[(size_t)fifoIndex++] = sample;
}

void FabEQProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    syncBandsFromAPVTS();

    const bool bypassed = apvts.getRawParameterValue("bypass")->load() > 0.5f;

    // Apply EQ first
    if (!bypassed)
    {
        juce::dsp::AudioBlock<float> block(buffer);
        for (int i = 0; i < NUM_BANDS; ++i)
            bands[i].process(block);
    }

    // Push post-EQ samples into FFT fifo (mono mix) so spectrum reflects EQ changes
    for (int s = 0; s < buffer.getNumSamples(); ++s)
    {
        float mono = 0.0f;
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            mono += buffer.getSample(ch, s);
        pushSampleToFifo(mono / (float)juce::jmax(1, buffer.getNumChannels()));
    }

    // Process FFT if a full block is ready
    if (nextFFTBlockReady)
    {
        window.multiplyWithWindowingTable(fftData.data(), FFT_SIZE);
        forwardFFT.performFrequencyOnlyForwardTransform(fftData.data());

        juce::ScopedLock sl(spectrumLock);
        constexpr float alpha = 0.2f;
        for (int i = 0; i < SPECTRUM_BINS; ++i)
        {
            float db = juce::Decibels::gainToDecibels(fftData[(size_t)i] / (float)FFT_SIZE, -100.0f);
            smoothedSpectrum[(size_t)i] += alpha * (db - smoothedSpectrum[(size_t)i]);
        }
        nextFFTBlockReady = false;
    }
}

double FabEQProcessor::getMagnitudeForFrequency(double freq) const
{
    double mag = 1.0;
    for (int i = 0; i < NUM_BANDS; ++i)
        mag *= bands[i].getMagnitudeForFrequency(freq, currentSampleRate);
    return mag;
}

double FabEQProcessor::getMagnitudeForBand(int bandIndex, double freq) const
{
    return bands[bandIndex].getMagnitudeForFrequency(freq, currentSampleRate);
}

void FabEQProcessor::getSpectrumData(std::vector<float>& out) const
{
    juce::ScopedLock sl(spectrumLock);
    out.assign(smoothedSpectrum.begin(), smoothedSpectrum.end());
}

EQBandParams FabEQProcessor::getBandParams(int idx) const
{
    EQBandParams p;
    p.frequency = apvts.getRawParameterValue(bandParamID(idx, "freq"))->load();
    p.gainDB    = apvts.getRawParameterValue(bandParamID(idx, "gain"))->load();
    p.q         = apvts.getRawParameterValue(bandParamID(idx, "q"))->load();
    p.type      = static_cast<FilterType>(
        (int)apvts.getRawParameterValue(bandParamID(idx, "type"))->load());
    p.enabled   = apvts.getRawParameterValue(bandParamID(idx, "enabled"))->load() > 0.5f;
    return p;
}

void FabEQProcessor::setBandParams(int idx, const EQBandParams& p)
{
    if (auto* param = apvts.getParameter(bandParamID(idx, "freq")))
        param->setValueNotifyingHost(param->convertTo0to1(p.frequency));
    if (auto* param = apvts.getParameter(bandParamID(idx, "gain")))
        param->setValueNotifyingHost(param->convertTo0to1(p.gainDB));
    if (auto* param = apvts.getParameter(bandParamID(idx, "q")))
        param->setValueNotifyingHost(param->convertTo0to1(p.q));
    if (auto* param = apvts.getParameter(bandParamID(idx, "type")))
        param->setValueNotifyingHost((float)(int)p.type / 7.0f);
    if (auto* param = apvts.getParameter(bandParamID(idx, "enabled")))
        param->setValueNotifyingHost(p.enabled ? 1.0f : 0.0f);
}

juce::AudioProcessorEditor* FabEQProcessor::createEditor()
{
    return new FabEQEditor(*this);
}

void FabEQProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, dest);
}

void FabEQProcessor::setStateInformation(const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, size));
    if (xml != nullptr && xml->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new FabEQProcessor();
}
