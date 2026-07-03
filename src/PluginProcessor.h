#pragma once
#include <JuceHeader.h>
#include "EQBand.h"

static constexpr int NUM_BANDS    = 8;
static constexpr int FFT_ORDER    = 11;          // 2048 points
static constexpr int FFT_SIZE     = 1 << FFT_ORDER;
static constexpr int SPECTRUM_BINS = FFT_SIZE / 2;

class FabEQProcessor : public juce::AudioProcessor
{
public:
    FabEQProcessor();
    ~FabEQProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "FabEQ"; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int  getNumPrograms() override { return 1; }
    int  getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& dest) override;
    void setStateInformation(const void* data, int size) override;

    juce::AudioProcessorValueTreeState apvts;

    // Returns combined magnitude at a frequency (product of all active bands)
    double getMagnitudeForFrequency(double freq) const;

    // Returns magnitude for a single band
    double getMagnitudeForBand(int bandIndex, double freq) const;

    // Access band params for UI
    EQBandParams getBandParams(int bandIndex) const;
    void         setBandParams(int bandIndex, const EQBandParams& p);

    // Spectrum analyser – safe to call from UI thread
    void getSpectrumData(std::vector<float>& out) const;

    double getCurrentSampleRate() const { return currentSampleRate; }

private:
    EQBand bands[NUM_BANDS];

    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    void syncBandsFromAPVTS();
    void pushSampleToFifo(float sample);

    double currentSampleRate  = 44100.0;
    int    currentBlockSize   = 512;

    static const float defaultFrequencies[NUM_BANDS];

    // ── FFT Spectrum Analyser ──────────────────────────
    juce::dsp::FFT                        forwardFFT { FFT_ORDER };
    juce::dsp::WindowingFunction<float>   window     { FFT_SIZE, juce::dsp::WindowingFunction<float>::hann };

    std::array<float, FFT_SIZE>  fifo    {};
    std::array<float, FFT_SIZE * 2> fftData {};
    int  fifoIndex    = 0;
    bool nextFFTBlockReady = false;

    // Smoothed spectrum visible to the UI (lock-free copy)
    mutable juce::CriticalSection spectrumLock;
    std::array<float, SPECTRUM_BINS> smoothedSpectrum {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FabEQProcessor)
};
