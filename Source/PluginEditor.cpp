#include "PluginEditor.h"

namespace
{
    const juce::Colour kRed (0xffd8231f);
}

StinkyEditor::StinkyEditor (StinkyProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&laf);

    // idx, id, rótulo, caixa base (x,y,w,h)
    addKnob (0, "input",  "INPUT",  { 6, 12, 60, 60 });
    addKnob (1, "gate",   "GATE",   { 66, 22, 44, 44 });
    addKnob (2, "blend",  "BLEND",  { 294, 14, 54, 54 });
    addKnob (3, "output", "OUTPUT", { 346, 14, 54, 54 });
    addKnob (4, "chaos",  "CHAOS",  { 115, 105, 170, 170 }, true);
    addKnob (5, "panic",  "PANIC",  { 18, 238, 104, 104 });
    addKnob (6, "speed",  "SPEED",  { 278, 238, 104, 104 });
    addKnob (7, "rise",   "RISE",   { 120, 337, 76, 76 });
    addKnob (8, "pitch",  "PITCH",  { 204, 337, 76, 76 });

    for (auto* b : { &oct1, &oct2 }) { b->setComponentID ("foot"); addAndMakeVisible (*b); }
    oct1Att = std::make_unique<BA> (proc.apvts, "oct1", oct1);
    oct2Att = std::make_unique<BA> (proc.apvts, "oct2", oct2);
    bypass.setButtonText ("BYP");
    addAndMakeVisible (bypass);
    bypassAtt = std::make_unique<BA> (proc.apvts, "bypass", bypass);

    addAndMakeVisible (presetBox);
    addAndMakeVisible (prevBtn); addAndMakeVisible (nextBtn); addAndMakeVisible (saveBtn);
    refreshPresets (proc.currentPreset);
    presetBox.onChange = [this] { proc.loadPreset (presetBox.getText()); };
    prevBtn.onClick = [this] { stepPreset (-1); };
    nextBtn.onClick = [this] { stepPreset (+1); };
    saveBtn.onClick = [this] { promptSave(); };

    buildBackground();
    setResizable (true, true);
    setResizeLimits (300, 450, 800, 1200);
    getConstrainer()->setFixedAspectRatio ((double) baseW / baseH);
    setSize (baseW, baseH);
}

StinkyEditor::~StinkyEditor()
{
    for (auto& k : knobs) k.slider.setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void StinkyEditor::addKnob (int idx, const char* id, const char* label, juce::Rectangle<int> base, bool big)
{
    auto& k = knobs[(size_t) idx];
    k.label = label; k.base = base; k.bigLabel = big;
    k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    k.slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    k.slider.setPopupDisplayEnabled (true, true, this);
    addAndMakeVisible (k.slider);
    k.att = std::make_unique<SA> (proc.apvts, id, k.slider);
}

void StinkyEditor::buildBackground()
{
    bg = juce::Image (juce::Image::ARGB, baseW, baseH, true);
    juce::Graphics g (bg);
    juce::Random r (42);

    g.fillAll (juce::Colour (0xff0c0c0c));
    // textura granulada
    for (int i = 0; i < 26000; ++i)
    {
        g.setColour (juce::Colours::white.withAlpha (r.nextFloat() * 0.07f));
        g.fillRect (r.nextInt (baseW), r.nextInt (baseH), 1, 1);
    }
    // barra superior com cabos decorativos
    g.setColour (juce::Colour (0xff050505)); g.fillRect (0, 0, baseW, 90);
    g.setColour (juce::Colour (0xff1c1c1c));
    for (int i = 0; i < 7; ++i)
    {
        juce::Path cab;
        const float y0 = r.nextFloat() * 90.0f;
        cab.startNewSubPath (0.0f, y0);
        cab.cubicTo (120.0f, y0 + r.nextFloat() * 60.0f - 30.0f, 260.0f, y0 + r.nextFloat() * 60.0f - 30.0f, (float) baseW, r.nextFloat() * 90.0f);
        g.strokePath (cab, juce::PathStrokeType (3.0f + r.nextFloat() * 3.0f));
    }
    g.setColour (juce::Colour (0xff2a2a2a)); g.drawHorizontalLine (90, 0.0f, (float) baseW);

    // teias de aranha (cantos)
    auto web = [&] (float cx, float cy, float sx, float sy)
    {
        g.setColour (juce::Colours::white.withAlpha (0.28f));
        const int spokes = 6;
        for (int s = 0; s < spokes; ++s)
        {
            const float a = juce::MathConstants<float>::halfPi * (float) s / (float) (spokes - 1);
            g.drawLine (cx, cy, cx + sx * 150.0f * std::cos (a), cy + sy * 150.0f * std::sin (a), 0.8f);
        }
        for (int ring = 1; ring <= 5; ++ring)
        {
            juce::Path p;
            for (int s = 0; s < spokes; ++s)
            {
                const float a = juce::MathConstants<float>::halfPi * (float) s / (float) (spokes - 1);
                const float rr = 28.0f * (float) ring - r.nextFloat() * 6.0f;
                const juce::Point<float> pt (cx + sx * rr * std::cos (a), cy + sy * rr * std::sin (a));
                if (s == 0) p.startNewSubPath (pt); else p.lineTo (pt);
            }
            g.strokePath (p, juce::PathStrokeType (0.7f));
        }
    };
    web (0.0f, 92.0f, 1.0f, 1.0f);
    web ((float) baseW, 92.0f, -1.0f, 1.0f);
    web (0.0f, (float) baseH, 1.0f, -1.0f);
    web ((float) baseW, (float) baseH, -1.0f, -1.0f);

    // rabiscos
    g.setColour (juce::Colours::white.withAlpha (0.22f));
    for (int i = 0; i < 40; ++i)
    {
        juce::Path s;
        float x = 10.0f + r.nextFloat() * 380.0f, y = 100.0f + r.nextFloat() * 490.0f;
        s.startNewSubPath (x, y);
        for (int k = 0; k < 6; ++k) { x += r.nextFloat() * 30.0f - 15.0f; y += r.nextFloat() * 30.0f - 15.0f; s.lineTo (x, y); }
        g.strokePath (s, juce::PathStrokeType (0.8f));
    }

    // vinheta
    g.setGradientFill (juce::ColourGradient (juce::Colours::transparentBlack, baseW * 0.5f, baseH * 0.5f,
                                             juce::Colours::black.withAlpha (0.65f), 0.0f, 0.0f, true));
    g.fillAll();

    // parafusos
    for (auto pt : { juce::Point<float> (14.f, 104.f), { 386.f, 104.f }, { 14.f, 586.f }, { 386.f, 586.f } })
    {
        g.setColour (juce::Colour (0xff888888)); g.fillEllipse (pt.x - 6.0f, pt.y - 6.0f, 12.0f, 12.0f);
        g.setColour (juce::Colour (0xff222222)); g.drawLine (pt.x - 4.0f, pt.y - 1.0f, pt.x + 4.0f, pt.y + 2.0f, 1.6f);
    }
}

void StinkyEditor::paint (juce::Graphics& g)
{
    const float s = (float) getWidth() / (float) baseW;
    g.addTransform (juce::AffineTransform::scale (s));
    g.drawImageAt (bg, 0, 0);

    // rótulos dos knobs
    g.setColour (kRed);
    for (auto& k : knobs)
    {
        g.setFont (StinkyLookAndFeel::grunge (k.bigLabel ? 22.0f : 13.0f, k.bigLabel));
        g.drawText (k.label, k.base.getX() - 10, k.base.getBottom() - 4, k.base.getWidth() + 20, 18,
                    juce::Justification::centred);
    }
    // logo central
    g.setColour (juce::Colours::white);
    g.setFont (StinkyLookAndFeel::grunge (30.0f, true));
    g.drawText ("StinkySound", 112, 6, 178, 38, juce::Justification::centred);
    g.setColour (kRed); g.setFont (StinkyLookAndFeel::grunge (14.0f));
    g.drawText (juce::String::fromUTF8 ("\xe2\x99\xa5"), 112, 36, 178, 14, juce::Justification::centred);

    // texto do topo do pedal
    g.setColour (kRed.withAlpha (0.9f)); g.setFont (StinkyLookAndFeel::grunge (11.0f));
    g.drawText ("9VDC 44 ZOOMA", 0, 96, baseW, 14, juce::Justification::centred);

    // rótulos dos footswitches
    g.setFont (StinkyLookAndFeel::grunge (14.0f));
    g.setColour (kRed);
    g.drawText ("OCTAVE -1", 55, 452, 100, 18, juce::Justification::centred);
    g.drawText ("OCTAVE -2", 245, 452, 100, 18, juce::Justification::centred);

    // LED de status
    const bool active = ! proc.apvts.getRawParameterValue ("bypass")->load();
    g.setColour (active ? kRed : juce::Colour (0xff3a0907));
    g.fillEllipse (194.0f, 572.0f, 12.0f, 12.0f);
}

void StinkyEditor::resized()
{
    const float s = (float) getWidth() / (float) baseW;
    auto sc = [s] (juce::Rectangle<int> r) { return juce::Rectangle<int> (juce::roundToInt (r.getX() * s), juce::roundToInt (r.getY() * s),
                                                                         juce::roundToInt (r.getWidth() * s), juce::roundToInt (r.getHeight() * s)); };
    for (auto& k : knobs) k.slider.setBounds (sc (k.base));

    prevBtn.setBounds (sc ({ 112, 54, 18, 24 }));
    presetBox.setBounds (sc ({ 132, 54, 86, 24 }));
    nextBtn.setBounds (sc ({ 220, 54, 18, 24 }));
    saveBtn.setBounds (sc ({ 240, 54, 22, 24 }));
    bypass.setBounds (sc ({ 266, 54, 26, 24 }));

    oct1.setBounds (sc ({ 70, 472, 70, 100 }));
    oct2.setBounds (sc ({ 260, 472, 70, 100 }));
}

void StinkyEditor::refreshPresets (const juce::String& select)
{
    presetBox.clear (juce::dontSendNotification);
    auto names = proc.getPresetNames();
    for (int i = 0; i < names.size(); ++i) presetBox.addItem (names[i], i + 1);
    const int idx = names.indexOf (select);
    presetBox.setSelectedId (idx >= 0 ? idx + 1 : 1, juce::dontSendNotification);
}

void StinkyEditor::stepPreset (int delta)
{
    const int n = presetBox.getNumItems();
    if (n == 0) return;
    int idx = presetBox.getSelectedItemIndex() + delta;
    idx = (idx + n) % n;
    presetBox.setSelectedItemIndex (idx, juce::sendNotification);
}

void StinkyEditor::promptSave()
{
    auto* w = new juce::AlertWindow ("Salvar preset", "Nome do preset:", juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor ("name", "", "");
    w->addButton ("Salvar", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Cancelar", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    juce::Component::SafePointer<StinkyEditor> safe (this);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int result)
    {
        if (result == 1 && safe != nullptr)
        {
            const auto name = w->getTextEditorContents ("name");
            if (safe->proc.savePreset (name))
                safe->refreshPresets (safe->proc.currentPreset);
        }
    }), true);
}
