#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;

static juce::NormalisableRange<float> skewed (float lo, float hi, float skew)
{
    juce::NormalisableRange<float> r (lo, hi);
    r.setSkewForCentre (lo + (hi - lo) * skew);
    return r;
}

APVTS::ParameterLayout StinkyProcessor::createLayout()
{
    using F = juce::AudioParameterFloat;
    using PID = juce::ParameterID;
    using Attr = juce::AudioParameterFloatAttributes;
    APVTS::ParameterLayout l;

    l.add (std::make_unique<F> (PID { "input", 1 },  "Input",  juce::NormalisableRange<float> (-24.f, 24.f, 0.1f), 0.f,   Attr().withLabel ("dB")));
    l.add (std::make_unique<F> (PID { "gate", 1 },   "Gate",   juce::NormalisableRange<float> (-80.f, 0.f, 0.1f),  -60.f, Attr().withLabel ("dB")));
    l.add (std::make_unique<F> (PID { "blend", 1 },  "Blend",  juce::NormalisableRange<float> (0.f, 100.f, 0.1f),  100.f, Attr().withLabel ("%")));
    l.add (std::make_unique<F> (PID { "output", 1 }, "Output", juce::NormalisableRange<float> (-24.f, 24.f, 0.1f), 0.f,   Attr().withLabel ("dB")));
    l.add (std::make_unique<F> (PID { "chaos", 1 },  "Chaos",  juce::NormalisableRange<float> (0.f, 100.f, 0.1f),  40.f,  Attr().withLabel ("%")));
    l.add (std::make_unique<F> (PID { "panic", 1 },  "Panic",  juce::NormalisableRange<float> (0.f, 100.f, 0.1f),  30.f,  Attr().withLabel ("%")));
    l.add (std::make_unique<F> (PID { "speed", 1 },  "Speed",  skewed (0.1f, 20.f, 0.2f), 4.f,   Attr().withLabel ("Hz")));
    l.add (std::make_unique<F> (PID { "rise", 1 },   "Rise",   skewed (10.f, 3000.f, 0.15f), 300.f, Attr().withLabel ("ms")));
    l.add (std::make_unique<F> (PID { "pitch", 1 },  "Pitch",  juce::NormalisableRange<float> (-24.f, 24.f, 1.f),  0.f,   Attr().withLabel ("st")));
    l.add (std::make_unique<juce::AudioParameterBool> (PID { "oct1", 1 }, "Octave -1", false));
    l.add (std::make_unique<juce::AudioParameterBool> (PID { "oct2", 1 }, "Octave -2", false));
    l.add (std::make_unique<juce::AudioParameterBool> (PID { "bypass", 1 }, "Bypass", false));
    return l;
}

StinkyProcessor::StinkyProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STINKY", createLayout())
{
    pInput  = apvts.getRawParameterValue ("input");
    pGate   = apvts.getRawParameterValue ("gate");
    pBlend  = apvts.getRawParameterValue ("blend");
    pOutput = apvts.getRawParameterValue ("output");
    pChaos  = apvts.getRawParameterValue ("chaos");
    pPanic  = apvts.getRawParameterValue ("panic");
    pSpeed  = apvts.getRawParameterValue ("speed");
    pRise   = apvts.getRawParameterValue ("rise");
    pPitch  = apvts.getRawParameterValue ("pitch");
    pOct1   = apvts.getRawParameterValue ("oct1");
    pOct2   = apvts.getRawParameterValue ("oct2");
    bypassParam = dynamic_cast<juce::AudioParameterBool*> (apvts.getParameter ("bypass"));
}

bool StinkyProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto o = l.getMainOutputChannelSet();
    return (o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo())
           && o == l.getMainInputChannelSet();
}

void StinkyProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    chans[0].prepare (sr, 1234);
    chans[1].prepare (sr, 5678);
        inSm.reset (sr, 0.02);  inSm.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pInput->load()));
    outSm.reset (sr, 0.02); outSm.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pOutput->load()));
    blendSm.reset (sr, 0.02); blendSm.setCurrentAndTargetValue (pBlend->load() * 0.01f);
    inG.assign ((size_t) samplesPerBlock, 1.f);
    outG = blendV = inG;
    setLatencySamples (0);
}

void StinkyProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int nCh = juce::jmin (buffer.getNumChannels(), 2);
    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, n);

    if ((int) inG.size() < n) { inG.resize ((size_t) n); outG.resize ((size_t) n); blendV.resize ((size_t) n); }

    inSm.setTargetValue (juce::Decibels::decibelsToGain (pInput->load()));
    outSm.setTargetValue (juce::Decibels::decibelsToGain (pOutput->load()));
    blendSm.setTargetValue (pBlend->load() * 0.01f);
    for (int i = 0; i < n; ++i) { inG[(size_t) i] = inSm.getNextValue(); outG[(size_t) i] = outSm.getNextValue(); blendV[(size_t) i] = blendSm.getNextValue(); }

    const float fs = (float) sr;
    const float gateDb = pGate->load();
    const float gateLin = gateDb <= -79.9f ? 0.0f : juce::Decibels::decibelsToGain (gateDb);
    const float chaos = pChaos->load() * 0.01f;
    const float panic = pPanic->load() * 0.01f;
    const float speed = pSpeed->load();
    const float riseMs = pRise->load();
    const float semis = pPitch->load();
    const bool oct1 = pOct1->load() > 0.5f, oct2 = pOct2->load() > 0.5f;

    const float relCoef  = std::exp (-1.0f / (0.06f * fs));
    const float gateAtk  = 1.0f - std::exp (-1.0f / (0.002f * fs));
    const float gateRel  = 1.0f - std::exp (-1.0f / (0.05f * fs));
    const float riseInc  = 1.0f / (riseMs * 0.001f * fs);
    const float fallDec  = 1.0f / (0.2f * fs);
    const float lfoStep  = speed / fs;
    const float lfoSmooth = juce::jmin (1.0f, 8.0f * speed / fs);
    const float ratio    = std::exp2 (semis / 12.0f);
    const float bpFc     = juce::jlimit (30.0f, 0.45f * fs, 300.0f * ratio);
    const float q        = 1.5f + panic * 10.0f;
    const float fb       = panic * 1.15f;
    const float crushLv  = std::exp2 (16.0f - chaos * 12.0f);
    const float noiseAmt = chaos * 0.6f + panic * 0.4f;
    const float twoPi    = juce::MathConstants<float>::twoPi;
    const float lpInC    = 1.0f - std::exp (-twoPi * 400.0f / fs);
    const float subLpC   = 1.0f - std::exp (-twoPi * 250.0f / fs);

    for (int ch = 0; ch < nCh; ++ch)
    {
        auto& c = chans[ch];
        float* d = buffer.getWritePointer (ch);

        for (int i = 0; i < n; ++i)
        {
            // ---- Input + gate ----
            float dry = d[i] * inG[(size_t) i];
            const float a = std::abs (dry);
            c.env = a > c.env ? a : c.env * relCoef + a * (1.0f - relCoef);
            const bool open = c.env > gateLin;
            c.gateG += ((open ? 1.0f : 0.0f) - c.gateG) * (open ? gateAtk : gateRel);
            dry *= c.gateG;

            // ---- Rise: sobe enquanto há nota tocando ----
            const bool playing = c.env > 0.003f && open;
            c.rise = juce::jlimit (0.0f, 1.0f, c.rise + (playing ? riseInc : -fallDec));

            // ---- LFO aleatório (S&H suavizado) + glitch ----
            c.lfoPhase += lfoStep;
            if (c.lfoPhase >= 1.0f)
            {
                c.lfoPhase -= 1.0f;
                c.lfoTarget = c.rnd.nextFloat() * 2.0f - 1.0f;
                if (c.rnd.nextFloat() < chaos * 0.6f)
                {
                    c.holdLeft = (int) (c.rnd.nextFloat() * 0.04f * fs) + 1;
                    c.holdArm = true;
                }
            }
            c.lfo += (c.lfoTarget - c.lfo) * lfoSmooth;

            // ---- Fuzz caótico ----
            const float drive = (1.0f + chaos * 15.0f) * (1.0f + 0.5f * chaos * c.lfo);
            const float bias = 0.2f * chaos;
            float shaped = (std::tanh (dry * drive + bias) - std::tanh (bias)) / (1.0f + chaos * 1.5f);
            if (c.holdLeft > 0)
            {
                if (c.holdArm) { c.holdVal = shaped; c.holdArm = false; }
                shaped = c.holdVal; --c.holdLeft;
            }

            // ---- Gerador de ruído caótico ----
            const float freq = 110.0f * std::exp2 (c.lfo * chaos * 3.0f);
            c.oscPhase += freq / fs; if (c.oscPhase >= 1.0f) c.oscPhase -= 1.0f;
            const float osc = std::sin (twoPi * c.oscPhase + 3.0f * c.yPrev);
            const float white = c.rnd.nextFloat() * 2.0f - 1.0f;
            const float nIn = 0.5f * osc + chaos * 0.4f * white + 0.8f * dry;
            float y = std::tanh ((nIn + fb * c.yPrev) * (1.0f + panic * 4.0f));
            c.yPrev = y;
            // bit-crusher leve
            y = std::round (y * crushLv) / crushLv;
            // DC blocker
            const float yd = y - c.dcX + 0.995f * c.dcY; c.dcX = y; c.dcY = yd;
            // pitch shifter + SVF (frequência acompanha o pitch) só no ramo de ruído
            const float ps = c.shifter.process (yd, ratio);
            const float bp = c.svf.bandpass (ps, bpFc, q, sr);
            const float noise = (0.5f * ps + 1.5f * bp) * c.rise * noiseAmt;

            // ---- Sub-oitavas (divisor de frequência) ----
            c.lpIn += lpInC * (dry - c.lpIn);
            const bool pos = c.lpIn > 0.0f;
            if (pos && ! c.prevPos) { c.ff1 = ! c.ff1; if (c.ff1) c.ff2 = ! c.ff2; }
            c.prevPos = pos;
            c.subEnv += (a - c.subEnv) * 0.01f;
            float sub = 0.0f;
            if (oct1) { const float s = (c.ff1 ? 1.0f : -1.0f) * c.subEnv * 2.0f; c.s1lp += subLpC * (s - c.s1lp); sub += 0.7f * c.s1lp; }
            if (oct2) { const float s = (c.ff2 ? 1.0f : -1.0f) * c.subEnv * 2.0f; c.s2lp += subLpC * (s - c.s2lp); sub += 0.7f * c.s2lp; }

            // ---- Mix + output + limiter ----
            const float wet = shaped + noise + sub;
            const float bl = blendV[(size_t) i];
            float out = (dry * (1.0f - bl) + wet * bl) * outG[(size_t) i];
            out = 0.98f * std::tanh (out / 0.98f);
            d[i] = out;
        }
    }
}

// ---------- Presets ----------
juce::File StinkyProcessor::getPresetDir() const
{
    auto dir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                   .getChildFile ("StinkySound").getChildFile ("Presets");
    dir.createDirectory();
    return dir;
}

juce::StringArray StinkyProcessor::getPresetNames() const
{
    juce::StringArray names;
    for (auto& f : getPresetDir().findChildFiles (juce::File::findFiles, false, "*.stinky"))
        names.add (f.getFileNameWithoutExtension());
    names.sort (true);
    names.insert (0, "Default Preset");
    return names;
}

void StinkyProcessor::loadPreset (const juce::String& name)
{
    if (name == "Default Preset")
    {
        for (auto* p : getParameters())
            p->setValueNotifyingHost (p->getDefaultValue());
        currentPreset = name;
        return;
    }
    auto f = getPresetDir().getChildFile (name + ".stinky");
    if (auto xml = juce::XmlDocument::parse (f))
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            currentPreset = name;
        }
}

bool StinkyProcessor::savePreset (const juce::String& name)
{
    auto clean = juce::File::createLegalFileName (name.trim());
    if (clean.isEmpty() || clean == "Default Preset") return false;
    auto f = getPresetDir().getChildFile (clean + ".stinky");
    if (auto xml = apvts.copyState().createXml())
        if (xml->writeTo (f)) { currentPreset = clean; return true; }
    return false;
}

// ---------- Estado ----------
void StinkyProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", currentPreset, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void StinkyProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto vt = juce::ValueTree::fromXml (*xml);
            currentPreset = vt.getProperty ("preset", "Default Preset").toString();
            apvts.replaceState (vt);
        }
}

juce::AudioProcessorEditor* StinkyProcessor::createEditor() { return new StinkyEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new StinkyProcessor(); }
