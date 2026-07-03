#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

// ─────────────────────────────────────────────
//  EQ Curve display + interactive drag nodes
// ─────────────────────────────────────────────
class EQDisplay : public juce::Component,
                  public juce::Timer
{
public:
    explicit EQDisplay(FabEQProcessor& p);
    ~EQDisplay() override = default;

    void paint(juce::Graphics& g) override;
    void resized() override;

    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseDoubleClick(const juce::MouseEvent& e) override;
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override;

    void timerCallback() override { repaint(); }

    static const juce::Colour bandColours[NUM_BANDS];

    void mouseMove(const juce::MouseEvent& e) override;
    void mouseExit(const juce::MouseEvent& e) override;

    // Spectrum data (written by FabEQEditor timer, read in paint)
    std::vector<float> spectrumData;

private:
    FabEQProcessor& processor;

    int  dragBand   = -1;
    bool dragging   = false;
    int  hoverBand  = -1;

    // Convert frequency ↔ x pixel (log scale)
    float freqToX(float freq) const;
    float xToFreq(float x)    const;

    // Convert gain ↔ y pixel
    float gainToY(float gainDB) const;
    float yToGain(float y)      const;

    // Map spectrum dB (-100..0) to y pixel
    float specDbToY(float db) const;

    // Draw the combined EQ magnitude curve
    juce::Path buildCurvePath() const;
    juce::Path buildBandCurvePath(int bandIndex) const;

    // Returns band index whose node is closest to point (or -1)
    int hitTestNode(juce::Point<float> pt) const;

    void drawSpectrum(juce::Graphics& g);
    void drawTooltip(juce::Graphics& g, int band);

    static constexpr float freqMin    = 20.0f;
    static constexpr float freqMax    = 20000.0f;
    static constexpr float gainMin    = -24.0f;
    static constexpr float gainMax    = 24.0f;
    static constexpr float nodeRadius = 8.0f;
    static constexpr float specDbMin  = -80.0f;
    static constexpr float specDbMax  =  0.0f;
};

// ─────────────────────────────────────────────
//  Per-band control strip (type selector + Q)
// ─────────────────────────────────────────────
class BandControl : public juce::Component,
                    public juce::ComboBox::Listener,
                    public juce::Slider::Listener,
                    public juce::Button::Listener
{
public:
    BandControl(int bandIndex, FabEQProcessor& p);
    ~BandControl() override;

    void resized() override;
    void paint(juce::Graphics& g) override;

    void comboBoxChanged(juce::ComboBox*) override;
    void sliderValueChanged(juce::Slider*) override;
    void buttonClicked(juce::Button*) override;

    void syncFromProcessor();

private:
    int bandIndex;
    FabEQProcessor& processor;

    juce::ComboBox typeBox;
    juce::Slider   qSlider;
    juce::Label    qLabel;
    juce::TextButton enableButton;
    juce::Label    freqLabel;

    bool ignoreCallbacks = false;
};

// ─────────────────────────────────────────────
//  Main Editor
// ─────────────────────────────────────────────
class FabEQEditor : public juce::AudioProcessorEditor,
                    public juce::Timer
{
public:
    explicit FabEQEditor(FabEQProcessor&);
    ~FabEQEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

private:
    FabEQProcessor& audioProcessor;

    EQDisplay eqDisplay;

    juce::OwnedArray<BandControl> bandControls;

    juce::Label      titleLabel;
    juce::TextButton bypassButton;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FabEQEditor)
};
