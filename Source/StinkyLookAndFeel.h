#pragma once
#include <JuceHeader.h>

class StinkyLookAndFeel : public juce::LookAndFeel_V4
{
public:
    static juce::Colour red() { return juce::Colour (0xffd8231f); }

    static juce::Font grunge (float h, bool big = false)
    {
        // Troque por uma fonte grunge embutida (BinaryData) se quiser; estas são fallbacks do sistema.
        return juce::Font (juce::FontOptions (juce::StringArray { "Chalkduster", "Segoe Print", "Marker Felt", "Impact" }[big ? 3 : 0],
                                              h, juce::Font::bold | juce::Font::italic));
    }

    StinkyLookAndFeel()
    {
        setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff111111));
        setColour (juce::ComboBox::textColourId, red());
        setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff444444));
        setColour (juce::ComboBox::arrowColourId, red());
        setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff111111));
        setColour (juce::PopupMenu::textColourId, juce::Colours::white);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, red());
        setColour (juce::TextButton::buttonColourId, juce::Colour (0xff111111));
        setColour (juce::TextButton::textColourOffId, red());
        setColour (juce::TextButton::textColourOnId, juce::Colours::white);
        setColour (juce::BubbleComponent::backgroundColourId, juce::Colour (0xff111111));
        setColour (juce::BubbleComponent::outlineColourId, red());
        setColour (juce::TooltipWindow::textColourId, juce::Colours::white);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float a0, float a1, juce::Slider&) override
    {
        using juce::Point; using juce::Line;
        auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (2.0f);
        const float R = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
        const auto c = b.getCentre();
        const float ang = a0 + pos * (a1 - a0);
        auto dir = [] (float a) { return Point<float> (std::sin (a), -std::cos (a)); };

        // Marcações vermelhas (ticks)
        const int nTicks = 11;
        g.setColour (red());
        for (int i = 0; i < nTicks; ++i)
        {
            const float t = a0 + (a1 - a0) * (float) i / (float) (nTicks - 1);
            const bool major = (i % 5 == 0);
            g.drawLine (Line<float> (c + dir (t) * (R * (major ? 0.84f : 0.88f)), c + dir (t) * (R * 0.99f)),
                        major ? 2.4f : 1.5f);
        }

        // Sombra
        const float r = R * 0.72f;
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillEllipse (c.x - r + 2.0f, c.y - r + 4.0f, r * 2.0f, r * 2.0f);

        // Corpo preto com borda prateada
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffe8e8e8), c.x - r, c.y - r,
                                                 juce::Colour (0xff5a5a5a), c.x + r, c.y + r, false));
        g.fillEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f);
        const float rb = r * 0.92f;
        g.setColour (juce::Colour (0xff0b0b0b));
        g.fillEllipse (c.x - rb, c.y - rb, rb * 2.0f, rb * 2.0f);

        // Topo cromado com knurling
        const float rt = r * 0.68f;
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff4f4f4), c.x - rt, c.y - rt,
                                                 juce::Colour (0xff6e6e6e), c.x + rt, c.y + rt, false));
        g.fillEllipse (c.x - rt, c.y - rt, rt * 2.0f, rt * 2.0f);
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        for (int i = 0; i < 28; ++i)
        {
            const float t = juce::MathConstants<float>::twoPi * (float) i / 28.0f;
            g.drawLine (Line<float> (c + dir (t) * (rt * 0.55f), c + dir (t) * (rt * 0.98f)), 1.0f);
        }
        g.setColour (juce::Colour (0xff1a1a1a));
        g.fillEllipse (c.x - rt * 0.5f, c.y - rt * 0.5f, rt, rt);

        // Indicador branco
        g.setColour (juce::Colours::white);
        g.drawLine (Line<float> (c + dir (ang) * (rt * 0.12f), c + dir (ang) * (rt * 0.92f)), 2.6f);
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool hover, bool down) override
    {
        if (b.getComponentID() != "foot")
        {
            // botão pequeno de bypass: LED + texto
            auto r = b.getLocalBounds().toFloat();
            const bool on = b.getToggleState();
            g.setColour (juce::Colour (0xff111111)); g.fillRoundedRectangle (r, 4.0f);
            g.setColour (on ? red() : juce::Colour (0xff444444)); g.drawRoundedRectangle (r.reduced (0.5f), 4.0f, 1.2f);
            g.setColour (on ? red() : juce::Colours::grey);
            g.setFont (grunge (10.0f));
            g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred);
            return;
        }
        auto r = b.getLocalBounds().toFloat();
        const bool on = b.getToggleState();
        // LED
        const auto led = juce::Rectangle<float> (r.getCentreX() - 6.0f, r.getY() + 2.0f, 12.0f, 12.0f);
        if (on) { g.setColour (red().withAlpha (0.35f)); g.fillEllipse (led.expanded (5.0f)); }
        g.setColour (on ? red().brighter (0.3f) : juce::Colour (0xff3a0907));
        g.fillEllipse (led);
        g.setColour (juce::Colours::black); g.drawEllipse (led, 1.0f);
        // Pedal cromado
        auto sw = r.withTrimmedTop (22.0f).reduced (6.0f, 2.0f);
        const float d = juce::jmin (sw.getWidth(), sw.getHeight());
        auto circ = juce::Rectangle<float> (d, d).withCentre (sw.getCentre());
        g.setColour (juce::Colours::black.withAlpha (0.6f)); g.fillEllipse (circ.translated (2.0f, 3.0f));
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xfffafafa), circ.getX(), circ.getY(),
                                                 juce::Colour (0xff555555), circ.getRight(), circ.getBottom(), false));
        g.fillEllipse (circ);
        auto in = circ.reduced (d * 0.14f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff8a8a8a), in.getX(), in.getY(),
                                                 juce::Colour (0xffe6e6e6), in.getRight(), in.getBottom(), false));
        g.fillEllipse (down ? in.reduced (1.5f) : in);
        if (hover) { g.setColour (juce::Colours::white.withAlpha (0.12f)); g.fillEllipse (circ); }
    }
};
