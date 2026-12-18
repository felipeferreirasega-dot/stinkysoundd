#pragma once
#include <JuceHeader.h>
#include <vector>
#include <cmath>

namespace stinky
{
// Pitch shifter granular (2 grãos com janela Hann). Latência ~0 (usado só no ramo de ruído).
struct GranularPitchShifter
{
    void prepare (double sr)
    {
        W = (float) (0.045 * sr);
        size = (int) (W * 2.0f) + 8;
        buf.assign ((size_t) size, 0.0f);
        wp = 0; phase = 0.0f;
    }
    void reset() { std::fill (buf.begin(), buf.end(), 0.0f); wp = 0; phase = 0.0f; }

    float process (float x, float ratio)
    {
        buf[(size_t) wp] = x;
        float ph2 = phase + 0.5f; if (ph2 >= 1.0f) ph2 -= 1.0f;
        const float w1 = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * phase);
        const float w2 = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * ph2);
        const float y = w1 * read (phase * W) + w2 * read (ph2 * W);
        phase += (1.0f - ratio) / W;
        if (phase >= 1.0f) phase -= 1.0f;
        if (phase < 0.0f)  phase += 1.0f;
        if (++wp >= size) wp = 0;
        return y;
    }

private:
    float read (float d) const
    {
        float rp = (float) wp - d;
        while (rp < 0.0f) rp += (float) size;
        const int i0 = (int) rp;
        const int i1 = (i0 + 1 >= size) ? 0 : i0 + 1;
        const float f = rp - (float) i0;
        return buf[(size_t) i0] * (1.0f - f) + buf[(size_t) i1] * f;
    }
    std::vector<float> buf;
    int size = 8, wp = 0;
    float W = 1000.0f, phase = 0.0f;
};

// SVF TPT - saída passa-banda normalizada (ganho de pico = 1)
struct SVF
{
    float s1 = 0.0f, s2 = 0.0f;
    void reset() { s1 = s2 = 0.0f; }
    float bandpass (float x, float fc, float q, double sr)
    {
        const float g = std::tan (juce::MathConstants<float>::pi * fc / (float) sr);
        const float k = 1.0f / q;
        const float a1 = 1.0f / (1.0f + g * (g + k));
        const float a2 = g * a1, a3 = g * a2;
        const float v3 = x - s2;
        const float v1 = a1 * s1 + a2 * v3;
        const float v2 = s2 + a2 * s1 + a3 * v3;
        s1 = 2.0f * v1 - s1;
        s2 = 2.0f * v2 - s2;
        return k * v1;
    }
};

// Estado completo de um canal
struct Channel
{
    juce::Random rnd;
    GranularPitchShifter shifter;
    SVF svf;
    // gate / rise
    float env = 0.0f, gateG = 0.0f, rise = 0.0f;
    // LFO aleatório
    float lfoPhase = 0.0f, lfoTarget = 0.0f, lfo = 0.0f;
    // glitch
    int holdLeft = 0; bool holdArm = false; float holdVal = 0.0f;
    // gerador de ruído caótico
    float oscPhase = 0.0f, yPrev = 0.0f, dcX = 0.0f, dcY = 0.0f;
    // sub-oitavas
    float lpIn = 0.0f, subEnv = 0.0f, s1lp = 0.0f, s2lp = 0.0f;
    bool prevPos = false, ff1 = false, ff2 = false;

    void prepare (double sr, int seed)
    {
        rnd.setSeed (seed);
        shifter.prepare (sr);
        reset();
    }
    void reset()
    {
        shifter.reset(); svf.reset();
        env = gateG = rise = 0.0f; lfoPhase = lfoTarget = lfo = 0.0f;
        holdLeft = 0; holdArm = false; holdVal = 0.0f;
        oscPhase = yPrev = dcX = dcY = 0.0f;
        lpIn = subEnv = s1lp = s2lp = 0.0f;
        prevPos = ff1 = ff2 = false;
    }
};
} // namespace stinky
