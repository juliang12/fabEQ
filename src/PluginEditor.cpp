#include "PluginEditor.h"

// ═══════════════════════════════════════════════════
//  Colour palette (one per band)
// ═══════════════════════════════════════════════════
const juce::Colour EQDisplay::bandColours[NUM_BANDS] =
{
    juce::Colour(0xFF4FC3F7), // light blue
    juce::Colour(0xFF81C784), // green
    juce::Colour(0xFFFFD54F), // amber
    juce::Colour(0xFFFF8A65), // orange
    juce::Colour(0xFFCE93D8), // purple
    juce::Colour(0xFF80CBC4), // teal
    juce::Colour(0xFFF48FB1), // pink
    juce::Colour(0xFFA5D6A7), // light green
};

// ═══════════════════════════════════════════════════
//  EQDisplay
// ═══════════════════════════════════════════════════
EQDisplay::EQDisplay(FabEQProcessor& p) : processor(p)
{
    startTimerHz(30);
    setOpaque(false);
    setMouseCursor(juce::MouseCursor::CrosshairCursor);
}

float EQDisplay::freqToX(float freq) const
{
    float w = (float)getWidth();
    return w * std::log10(freq / freqMin) / std::log10(freqMax / freqMin);
}

float EQDisplay::xToFreq(float x) const
{
    float w = (float)getWidth();
    return freqMin * std::pow(freqMax / freqMin, x / w);
}

float EQDisplay::gainToY(float gainDB) const
{
    float h = (float)getHeight();
    return h * (1.0f - (gainDB - gainMin) / (gainMax - gainMin));
}

float EQDisplay::yToGain(float y) const
{
    float h = (float)getHeight();
    return gainMin + (1.0f - y / h) * (gainMax - gainMin);
}

juce::Path EQDisplay::buildCurvePath() const
{
    juce::Path path;
    float w = (float)getWidth();
    bool first = true;

    for (int px = 0; px <= (int)w; ++px)
    {
        float freq = xToFreq((float)px);
        double magLin = processor.getMagnitudeForFrequency((double)freq);
        float  magDB  = (float)juce::Decibels::gainToDecibels(magLin);
        float  y      = gainToY(juce::jlimit(gainMin, gainMax, magDB));

        if (first) { path.startNewSubPath((float)px, y); first = false; }
        else        path.lineTo((float)px, y);
    }

    return path;
}

int EQDisplay::hitTestNode(juce::Point<float> pt) const
{
    int   best  = -1;
    float bestD = nodeRadius * 2.5f;

    for (int i = 0; i < NUM_BANDS; ++i)
    {
        auto p = processor.getBandParams(i);
        float nx = freqToX(p.frequency);
        float ny = gainToY(p.gainDB);
        float d  = pt.getDistanceFrom({ nx, ny });
        if (d < bestD) { bestD = d; best = i; }
    }
    return best;
}

void EQDisplay::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    // Background gradient
    juce::ColourGradient bg(
        juce::Colour(0xFF1A1D2E), 0.0f, 0.0f,
        juce::Colour(0xFF0D0F1A), 0.0f, bounds.getHeight(),
        false);
    g.setGradientFill(bg);
    g.fillRoundedRectangle(bounds, 6.0f);

    // Grid lines – frequencies
    g.setFont(10.0f);
    const float gridFreqs[] = { 20,50,100,200,500,1000,2000,5000,10000,20000 };
    for (float f : gridFreqs)
    {
        float x = freqToX(f);
        g.setColour(juce::Colours::white.withAlpha(0.06f));
        g.drawVerticalLine((int)x, 0.0f, bounds.getHeight());
        g.setColour(juce::Colours::white.withAlpha(0.25f));
        juce::String label = f < 1000 ? juce::String((int)f) : juce::String((int)(f / 1000)) + "k";
        g.drawText(label, (int)x - 15, (int)bounds.getHeight() - 16, 30, 12,
                   juce::Justification::centred);
    }

    // Grid lines – gain
    const float gridGains[] = { -24,-18,-12,-6,0,6,12,18,24 };
    for (float dB : gridGains)
    {
        float y = gainToY(dB);
        g.setColour(dB == 0 ? juce::Colours::white.withAlpha(0.18f)
                             : juce::Colours::white.withAlpha(0.06f));
        g.drawHorizontalLine((int)y, 0.0f, bounds.getWidth());
        g.setColour(juce::Colours::white.withAlpha(0.25f));
        g.drawText(juce::String((int)dB) + " dB", 4, (int)y - 6, 36, 12,
                   juce::Justification::left);
    }

    // Spectrum analyser (drawn behind EQ curves)
    drawSpectrum(g);

    // Per-band individual curves
    for (int i = 0; i < NUM_BANDS; ++i)
    {
        auto p = processor.getBandParams(i);
        if (!p.enabled) continue;

        juce::Path bandCurve = buildBandCurvePath(i);
        juce::Colour col = bandColours[i];

        juce::Path bandFill = bandCurve;
        bandFill.lineTo(bounds.getWidth(), gainToY(0));
        bandFill.lineTo(0.0f, gainToY(0));
        bandFill.closeSubPath();
        g.setColour(col.withAlpha(0.07f));
        g.fillPath(bandFill);

        g.setColour(col.withAlpha(i == hoverBand ? 0.9f : 0.45f));
        g.strokePath(bandCurve, juce::PathStrokeType(i == hoverBand ? 1.8f : 1.0f));
    }

    // Main combined EQ curve – filled area
    {
        juce::Path curve  = buildCurvePath();
        juce::Path filled = curve;
        filled.lineTo(bounds.getWidth(), gainToY(0));
        filled.lineTo(0, gainToY(0));
        filled.closeSubPath();

        juce::ColourGradient fillGrad(
            juce::Colour(0xFF4FC3F7).withAlpha(0.18f), 0.0f, 0.0f,
            juce::Colour(0xFF4FC3F7).withAlpha(0.04f), 0.0f, bounds.getHeight(),
            false);
        g.setGradientFill(fillGrad);
        g.fillPath(filled);

        g.setColour(juce::Colour(0xFF4FC3F7).withAlpha(0.85f));
        g.strokePath(curve, juce::PathStrokeType(2.0f));
    }

    // Band nodes
    for (int i = 0; i < NUM_BANDS; ++i)
    {
        auto p = processor.getBandParams(i);
        float nx = freqToX(p.frequency);
        float ny = gainToY(p.gainDB);

        juce::Colour col = bandColours[i];

        if (p.enabled)
        {
            float glow = (i == hoverBand || i == dragBand) ? 2.2f : 1.6f;
            g.setColour(col.withAlpha(0.25f));
            g.fillEllipse(nx - nodeRadius * glow, ny - nodeRadius * glow,
                          nodeRadius * glow * 2, nodeRadius * glow * 2);

            g.setColour(col);
            g.fillEllipse(nx - nodeRadius, ny - nodeRadius, nodeRadius * 2, nodeRadius * 2);
            g.setColour(juce::Colours::white.withAlpha(0.8f));
            g.drawEllipse(nx - nodeRadius, ny - nodeRadius, nodeRadius * 2, nodeRadius * 2, 1.5f);

            g.setColour(juce::Colours::black);
            g.setFont(juce::Font(juce::FontOptions().withHeight(9.0f).withStyle("Bold")));
            g.drawText(juce::String(i + 1),
                       (int)(nx - nodeRadius), (int)(ny - nodeRadius),
                       (int)(nodeRadius * 2), (int)(nodeRadius * 2),
                       juce::Justification::centred);
        }
        else
        {
            g.setColour(col.withAlpha(0.3f));
            g.drawEllipse(nx - nodeRadius, ny - nodeRadius, nodeRadius * 2, nodeRadius * 2, 1.0f);
        }
    }

    // Tooltip for hovered band
    if (hoverBand >= 0)
        drawTooltip(g, hoverBand);

    // Border
    g.setColour(juce::Colour(0xFF4FC3F7).withAlpha(0.3f));
    g.drawRoundedRectangle(bounds.reduced(0.5f), 6.0f, 1.0f);
}

float EQDisplay::specDbToY(float db) const
{
    float h = (float)getHeight();
    float t = (db - specDbMin) / (specDbMax - specDbMin);
    return h * (1.0f - juce::jlimit(0.0f, 1.0f, t));
}

juce::Path EQDisplay::buildBandCurvePath(int bandIndex) const
{
    juce::Path path;
    float w = (float)getWidth();
    bool first = true;
    for (int px = 0; px <= (int)w; ++px)
    {
        float freq   = xToFreq((float)px);
        double magLin = processor.getMagnitudeForBand(bandIndex, (double)freq);
        float  magDB  = (float)juce::Decibels::gainToDecibels(magLin);
        float  y      = gainToY(juce::jlimit(gainMin, gainMax, magDB));
        if (first) { path.startNewSubPath((float)px, y); first = false; }
        else        path.lineTo((float)px, y);
    }
    return path;
}

void EQDisplay::drawSpectrum(juce::Graphics& g)
{
    if (spectrumData.empty()) return;

    double sr   = processor.getCurrentSampleRate();
    float  w    = (float)getWidth();
    float  h    = (float)getHeight();
    int    bins = (int)spectrumData.size();

    juce::Path specPath;
    bool first = true;

    for (int px = 0; px < (int)w; ++px)
    {
        float freq = xToFreq((float)px);
        // Map freq to FFT bin
        float binF = freq / (float)(sr / 2.0) * (float)(bins - 1);
        int   bin0 = juce::jlimit(0, bins - 2, (int)binF);
        float frac = binF - (float)bin0;
        float db   = spectrumData[(size_t)bin0] * (1.0f - frac)
                   + spectrumData[(size_t)(bin0 + 1)] * frac;
        float y    = specDbToY(db);

        if (first) { specPath.startNewSubPath((float)px, y); first = false; }
        else        specPath.lineTo((float)px, y);
    }

    // Filled area
    juce::Path specFill = specPath;
    specFill.lineTo(w, h);
    specFill.lineTo(0.0f, h);
    specFill.closeSubPath();

    juce::ColourGradient specGrad(
        juce::Colour(0xFF00E5FF).withAlpha(0.12f), 0.0f, 0.0f,
        juce::Colour(0xFF00E5FF).withAlpha(0.02f), 0.0f, h, false);
    g.setGradientFill(specGrad);
    g.fillPath(specFill);

    g.setColour(juce::Colour(0xFF00E5FF).withAlpha(0.4f));
    g.strokePath(specPath, juce::PathStrokeType(1.0f));
}

void EQDisplay::drawTooltip(juce::Graphics& g, int band)
{
    auto p = processor.getBandParams(band);

    float nx = freqToX(p.frequency);
    float ny = gainToY(p.gainDB);

    juce::String fStr = p.frequency < 1000
        ? juce::String((int)p.frequency) + " Hz"
        : juce::String(p.frequency / 1000.0f, 2) + " kHz";
    juce::String gStr = (p.gainDB >= 0 ? "+" : "") + juce::String(p.gainDB, 1) + " dB";
    juce::String qStr = "Q: " + juce::String(p.q, 2);
    juce::String text = fStr + "  " + gStr + "  " + qStr;

    float tw = 180.0f, th = 22.0f;
    float tx = juce::jlimit(2.0f, (float)getWidth()  - tw - 2.0f, nx - tw * 0.5f);
    float ty = ny - th - 14.0f;
    if (ty < 2.0f) ty = ny + 16.0f;

    g.setColour(juce::Colour(0xDD0D0F1A));
    g.fillRoundedRectangle(tx, ty, tw, th, 4.0f);
    g.setColour(bandColours[band].withAlpha(0.8f));
    g.drawRoundedRectangle(tx, ty, tw, th, 4.0f, 1.0f);
    g.setColour(juce::Colours::white.withAlpha(0.9f));
    g.setFont(juce::Font(juce::FontOptions().withHeight(10.5f)));
    g.drawText(text, (int)tx + 4, (int)ty, (int)tw - 8, (int)th, juce::Justification::centredLeft);
}

void EQDisplay::resized() {}

void EQDisplay::mouseDown(const juce::MouseEvent& e)
{
    dragBand = hitTestNode(e.position);
    dragging = dragBand >= 0;

    if (dragging)
    {
        auto p = processor.getBandParams(dragBand);
        if (!p.enabled)
        {
            p.enabled = true;
            processor.setBandParams(dragBand, p);
        }
    }
}

void EQDisplay::mouseDrag(const juce::MouseEvent& e)
{
    if (!dragging || dragBand < 0) return;

    auto p = processor.getBandParams(dragBand);
    p.frequency = juce::jlimit(freqMin, freqMax, xToFreq(e.position.x));
    p.gainDB    = juce::jlimit(gainMin, gainMax, yToGain(e.position.y));
    processor.setBandParams(dragBand, p);
}

void EQDisplay::mouseUp(const juce::MouseEvent&)
{
    dragging = false;
    dragBand = -1;
}

void EQDisplay::mouseMove(const juce::MouseEvent& e)
{
    hoverBand = hitTestNode(e.position);
}

void EQDisplay::mouseExit(const juce::MouseEvent&)
{
    hoverBand = -1;
}

void EQDisplay::mouseDoubleClick(const juce::MouseEvent& e)
{
    int band = hitTestNode(e.position);
    if (band >= 0)
    {
        auto p    = processor.getBandParams(band);
        p.enabled = !p.enabled;
        processor.setBandParams(band, p);
    }
}

void EQDisplay::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    int band = hitTestNode(e.position);
    if (band < 0) return;

    auto p = processor.getBandParams(band);
    p.q = juce::jlimit(0.1f, 10.0f, p.q + w.deltaY * 0.5f);
    processor.setBandParams(band, p);
}

// ═══════════════════════════════════════════════════
//  BandControl
// ═══════════════════════════════════════════════════
BandControl::BandControl(int idx, FabEQProcessor& p)
    : bandIndex(idx), processor(p)
{
    addAndMakeVisible(typeBox);
    typeBox.addItem("Peak",      1);
    typeBox.addItem("LowShelf",  2);
    typeBox.addItem("HighShelf", 3);
    typeBox.addItem("LowPass",   4);
    typeBox.addItem("HighPass",  5);
    typeBox.addItem("Notch",     6);
    typeBox.addItem("BandPass",  7);
    typeBox.addItem("AllPass",   8);
    typeBox.addListener(this);
    typeBox.setSelectedId(1, juce::dontSendNotification);

    addAndMakeVisible(qSlider);
    qSlider.setRange(0.1, 10.0, 0.01);
    qSlider.setValue(0.707, juce::dontSendNotification);
    qSlider.setSliderStyle(juce::Slider::RotaryVerticalDrag);
    qSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 40, 14);
    qSlider.setColour(juce::Slider::rotarySliderFillColourId, EQDisplay::bandColours[idx]);
    qSlider.addListener(this);

    addAndMakeVisible(qLabel);
    qLabel.setText("Q", juce::dontSendNotification);
    qLabel.setFont(juce::Font(juce::FontOptions().withHeight(10.0f)));
    qLabel.setColour(juce::Label::textColourId, juce::Colours::white.withAlpha(0.6f));
    qLabel.setJustificationType(juce::Justification::centred);

    addAndMakeVisible(enableButton);
    enableButton.setButtonText(juce::String(idx + 1));
    enableButton.setClickingTogglesState(true);
    enableButton.setToggleState(idx < 2, juce::dontSendNotification);
    enableButton.setColour(juce::TextButton::buttonOnColourId,  EQDisplay::bandColours[idx]);
    enableButton.setColour(juce::TextButton::buttonColourId,    juce::Colour(0xFF2A2D3E));
    enableButton.setColour(juce::TextButton::textColourOnId,    juce::Colours::black);
    enableButton.setColour(juce::TextButton::textColourOffId,   juce::Colours::white.withAlpha(0.5f));
    enableButton.addListener(this);

    addAndMakeVisible(freqLabel);
    freqLabel.setFont(juce::Font(juce::FontOptions().withHeight(9.0f)));
    freqLabel.setColour(juce::Label::textColourId, juce::Colours::white.withAlpha(0.5f));
    freqLabel.setJustificationType(juce::Justification::centred);
}

BandControl::~BandControl()
{
    typeBox.removeListener(this);
    qSlider.removeListener(this);
    enableButton.removeListener(this);
}

void BandControl::resized()
{
    auto area = getLocalBounds().reduced(2);
    enableButton.setBounds(area.removeFromTop(20));
    typeBox.setBounds(area.removeFromTop(20));
    area.removeFromTop(2);
    qLabel.setBounds(area.removeFromTop(12));
    qSlider.setBounds(area.removeFromTop(50));
    freqLabel.setBounds(area.removeFromTop(14));
}

void BandControl::paint(juce::Graphics& g)
{
    g.setColour(juce::Colour(0xFF1E2030));
    g.fillRoundedRectangle(getLocalBounds().toFloat(), 4.0f);
    g.setColour(EQDisplay::bandColours[bandIndex].withAlpha(0.3f));
    g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(0.5f), 4.0f, 1.0f);
}

void BandControl::syncFromProcessor()
{
    ignoreCallbacks = true;
    auto p = processor.getBandParams(bandIndex);
    typeBox.setSelectedId((int)p.type + 1, juce::dontSendNotification);
    qSlider.setValue(p.q, juce::dontSendNotification);
    enableButton.setToggleState(p.enabled, juce::dontSendNotification);

    float f = p.frequency;
    juce::String fStr = f < 1000 ? juce::String((int)f) + " Hz"
                                  : juce::String(f / 1000.0f, 1) + " kHz";
    freqLabel.setText(fStr, juce::dontSendNotification);
    ignoreCallbacks = false;
}

void BandControl::comboBoxChanged(juce::ComboBox*)
{
    if (ignoreCallbacks) return;
    auto p  = processor.getBandParams(bandIndex);
    p.type  = static_cast<FilterType>(typeBox.getSelectedId() - 1);
    processor.setBandParams(bandIndex, p);
}

void BandControl::sliderValueChanged(juce::Slider*)
{
    if (ignoreCallbacks) return;
    auto p = processor.getBandParams(bandIndex);
    p.q    = (float)qSlider.getValue();
    processor.setBandParams(bandIndex, p);
}

void BandControl::buttonClicked(juce::Button*)
{
    if (ignoreCallbacks) return;
    auto p    = processor.getBandParams(bandIndex);
    p.enabled = enableButton.getToggleState();
    processor.setBandParams(bandIndex, p);
}

// ═══════════════════════════════════════════════════
//  FabEQEditor
// ═══════════════════════════════════════════════════
FabEQEditor::FabEQEditor(FabEQProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p), eqDisplay(p)
{
    addAndMakeVisible(eqDisplay);

    for (int i = 0; i < NUM_BANDS; ++i)
    {
        auto* bc = new BandControl(i, p);
        addAndMakeVisible(bc);
        bandControls.add(bc);
    }

    addAndMakeVisible(titleLabel);
    titleLabel.setText("FabEQ", juce::dontSendNotification);
    titleLabel.setFont(juce::Font(juce::FontOptions().withName("Arial").withHeight(18.0f).withStyle("Bold")));
    titleLabel.setColour(juce::Label::textColourId, juce::Colour(0xFF4FC3F7));
    titleLabel.setJustificationType(juce::Justification::centredLeft);

    addAndMakeVisible(bypassButton);
    bypassButton.setButtonText("BYPASS");
    bypassButton.setClickingTogglesState(true);
    bypassButton.setColour(juce::TextButton::buttonOnColourId,  juce::Colour(0xFFFF5252));
    bypassButton.setColour(juce::TextButton::buttonColourId,    juce::Colour(0xFF2A2D3E));
    bypassButton.setColour(juce::TextButton::textColourOnId,    juce::Colours::white);
    bypassButton.setColour(juce::TextButton::textColourOffId,   juce::Colours::white.withAlpha(0.5f));
    bypassButton.onClick = [this]
    {
        if (auto* param = audioProcessor.apvts.getParameter("bypass"))
            param->setValueNotifyingHost(bypassButton.getToggleState() ? 1.0f : 0.0f);
    };

    setSize(900, 520);
    startTimerHz(20);
}

FabEQEditor::~FabEQEditor()
{
    stopTimer();
}

void FabEQEditor::timerCallback()
{
    for (auto* bc : bandControls)
        bc->syncFromProcessor();

    // Pull spectrum data into EQDisplay
    audioProcessor.getSpectrumData(eqDisplay.spectrumData);

    // Sync bypass button state
    bool bypassed = audioProcessor.apvts.getRawParameterValue("bypass")->load() > 0.5f;
    bypassButton.setToggleState(bypassed, juce::dontSendNotification);
}

void FabEQEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xFF0D0F1A));
}

void FabEQEditor::resized()
{
    auto area = getLocalBounds().reduced(10);

    // Title bar
    auto titleArea = area.removeFromTop(28);
    bypassButton.setBounds(titleArea.removeFromRight(80));
    titleLabel.setBounds(titleArea);
    area.removeFromTop(4);

    // EQ display
    auto displayArea = area.removeFromTop(310);
    eqDisplay.setBounds(displayArea);
    area.removeFromTop(8);

    // Band controls strip
    int bandW = area.getWidth() / NUM_BANDS;
    for (int i = 0; i < NUM_BANDS; ++i)
        bandControls[i]->setBounds(area.removeFromLeft(bandW).reduced(2));
}
