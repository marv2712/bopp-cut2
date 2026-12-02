#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>
#include <cmath>

namespace
{
    // Zykluslänge in Beats: 4 Bars, 2 Bars, 1 Bar, 1/2, 1/4, 1/8, 1/16 (Notenwerte relativ zu 1 Bar = 4 Beats)
    constexpr double cycleBeatsTable[] = { 16.0, 8.0, 4.0, 2.0, 1.0, 0.5, 0.25 };

    float shapeFn (float t, float bend)
    {
        if (bend >= 0.f)
            return std::pow (t, 1.f + bend * 4.f);

        return 1.f - std::pow (1.f - t, 1.f + (-bend) * 4.f);
    }
}

BoppCutAudioProcessor::BoppCutAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    rateParam   = apvts.getRawParameterValue ("rate");
    depthParam  = apvts.getRawParameterValue ("depth");
    phaseParam  = apvts.getRawParameterValue ("phase");
    smoothParam = apvts.getRawParameterValue ("smooth");

    setCurve (getPreset (0).points);
}

juce::AudioProcessorValueTreeState::ParameterLayout BoppCutAudioProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<AudioParameterChoice> (
        ParameterID { "rate", 1 }, "Rate",
        StringArray { "4 Bars", "2 Bars", "1 Bar", "1/2", "1/4", "1/8", "1/16" }, 2));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { "depth", 1 }, "Depth",
        NormalisableRange<float> (0.f, 100.f, 0.1f), 100.f,
        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
        {
            return String (roundToInt (v)) + " %";
        })));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { "phase", 1 }, "Phase",
        NormalisableRange<float> (0.f, 360.f, 1.f), 0.f,
        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
        {
            return String (roundToInt (v)) + " deg";
        })));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { "smooth", 1 }, "Smooth",
        NormalisableRange<float> (0.f, 200.f, 0.1f, 0.5f), 5.f,
        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
        {
            return String (v, 1) + " ms";
        })));

    return layout;
}

void BoppCutAudioProcessor::prepareToPlay (double newSampleRate, int)
{
    sampleRate = newSampleRate;
    smoothState = 1.f;
}

bool BoppCutAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;

    return out == layouts.getMainInputChannelSet();
}

void BoppCutAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numCh = buffer.getNumChannels();

    // Neueste Kurve übernehmen (wenn der GUI-Thread sie gerade schreibt: beim nächsten Block)
    {
        juce::SpinLock::ScopedTryLockType tl (curveLock);
        if (tl.isLocked())
            audioTable = table;
    }

    double bpm = 120.0;
    double hostPpq = 0.0;
    bool useHost = false;

    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm())
                bpm = *b;

            if (pos->getIsPlaying())
            {
                if (auto p = pos->getPpqPosition())
                {
                    hostPpq = *p;
                    useHost = true;
                }
            }
        }
    }

    const double beatsPerSample = bpm / 60.0 / sampleRate;
    const double startPpq = useHost ? hostPpq : freePpq;
    freePpq = std::fmod (startPpq + beatsPerSample * numSamples, 64.0);

    const int rateIdx = juce::jlimit (0, 6, (int) std::lround (rateParam->load()));
    const double cycleBeats = cycleBeatsTable[rateIdx];
    const float depth = depthParam->load() * 0.01f;
    const double phaseOffset = phaseParam->load() / 360.0;
    const float smoothMs = smoothParam->load();
    const float coeff = smoothMs < 0.05f ? 0.f
                                         : std::exp (-1.f / (0.001f * smoothMs * (float) sampleRate));

    float lastPhase = 0.f, lastValue = 1.f, endState = smoothState;

    for (int ch = 0; ch < numCh; ++ch)
    {
        auto* data = buffer.getWritePointer (ch);
        float state = smoothState;

        for (int i = 0; i < numSamples; ++i)
        {
            double ph = (startPpq + beatsPerSample * i) / cycleBeats + phaseOffset;
            ph -= std::floor (ph);

            const float pos = (float) ph * (float) tableSize;
            const int i0 = juce::jlimit (0, tableSize - 1, (int) pos);
            const float frac = pos - (float) i0;
            const float v = audioTable[(size_t) i0] + frac * (audioTable[(size_t) i0 + 1] - audioTable[(size_t) i0]);

            const float target = 1.f - depth * (1.f - v);
            state = target + coeff * (state - target);
            data[i] *= state;

            if (ch == 0 && i == numSamples - 1)
            {
                lastPhase = (float) ph;
                lastValue = v;
            }
        }

        if (ch == 0)
            endState = state;
    }

    smoothState = endState;
    currentPhase.store (lastPhase);
    currentValue.store (lastValue);
}

// ---------------------------------------------------------------- Kurve

float BoppCutAudioProcessor::evaluate (const std::vector<CurvePoint>& pts, float x)
{
    if (pts.empty())
        return 1.f;

    if (x <= pts.front().x)
        return pts.front().y;

    for (size_t i = 0; i + 1 < pts.size(); ++i)
    {
        if (x <= pts[i + 1].x)
        {
            const float span = pts[i + 1].x - pts[i].x;
            const float t = span > 1.0e-6f ? (x - pts[i].x) / span : 1.f;
            return pts[i].y + (pts[i + 1].y - pts[i].y) * shapeFn (t, pts[i].bend);
        }
    }

    return pts.back().y;
}

namespace
{
    struct Step { float len, level, endLevel, bend; };

    // Stufen-Muster -> Kurvenpunkte (harte Flanken für Gate/Stutter)
    std::vector<CurvePoint> buildSteps (const std::vector<Step>& steps)
    {
        std::vector<CurvePoint> p;
        float total = 0.f;
        for (const auto& s : steps)
            total += s.len;

        const float edge = 0.003f;
        float x = 0.f;
        for (size_t i = 0; i < steps.size(); ++i)
        {
            const auto& s = steps[i];
            const float x1 = x + s.len / total;
            p.push_back ({ i == 0 ? 0.f : x, s.level, s.bend });
            p.push_back ({ i + 1 < steps.size() ? x1 - edge : 1.f, s.endLevel, 0.f });
            x = x1;
        }
        return p;
    }

    // "1" = Signal an, "0" = weggeschnitten. Gleiche Nachbarn werden zusammengefasst.
    std::vector<Step> fromPattern (const juce::String& pat, float endFactor = 1.f, float bend = 0.f)
    {
        std::vector<Step> s;
        for (int i = 0; i < pat.length(); ++i)
        {
            const float lvl = pat[i] == '1' ? 1.f : 0.f;
            if (endFactor == 1.f && ! s.empty() && s.back().level == lvl && s.back().endLevel == lvl)
                s.back().len += 1.f;
            else
                s.push_back ({ 1.f, lvl, lvl * endFactor, bend });
        }
        return s;
    }

    const char* presetNames[] = { "PUMP", "SINE", "OFFBEAT 1/8", "ROLLING 1/16", "TRANCE GATE", "GALLOP",
                                  "SYNCOPATED", "STUTTER 1/16", "STUTTER 1/32", "BUILD-UP", "TRIPLET GATE",
                                  "PLUCK 1/16" };
}

int BoppCutAudioProcessor::getNumPresets()
{
    return (int) (sizeof (presetNames) / sizeof (presetNames[0]));
}

BoppCutAudioProcessor::Preset BoppCutAudioProcessor::getPreset (int index)
{
    index = juce::jlimit (0, getNumPresets() - 1, index);
    Preset p { presetNames[index], 2, {} };

    switch (index)
    {
        case 0: // PUMP (Sidechain-Ducking)
            p.rate = -1;
            p.points = { { 0.f, 0.f, 0.45f }, { 0.7f, 1.f, 0.f }, { 1.f, 1.f, 0.f } };
            break;

        case 1: // SINE
            p.rate = -1;
            for (int i = 0; i <= 16; ++i)
            {
                const float x = (float) i / 16.f;
                p.points.push_back ({ x, 0.5f + 0.5f * std::cos (juce::MathConstants<float>::twoPi * x), 0.f });
            }
            break;

        case 2:  p.points = buildSteps (fromPattern ("01010101")); break;            // Offbeat-Bass
        case 3:  p.points = buildSteps (fromPattern ("0111011101110111")); break;    // Rolling Bass
        case 4:  p.points = buildSteps (fromPattern ("1101110111011101")); break;    // Trance-Gate
        case 5:  p.points = buildSteps (fromPattern ("1011101110111011")); break;    // Gallop
        case 6:  p.points = buildSteps (fromPattern ("1001001010010010")); break;    // Syncopated 3-3-2
        case 7:  p.points = buildSteps (fromPattern ("1010101010101010")); break;    // Stutter 1/16

        case 8: // Stutter 1/32
        {
            juce::String pat;
            for (int i = 0; i < 16; ++i)
                pat += "10";
            p.points = buildSteps (fromPattern (pat));
            break;
        }

        case 9: // Build-up: erst 1/8-Stutter, dann 1/16
            p.points = buildSteps ({ { 2, 1, 1, 0 }, { 2, 0, 0, 0 }, { 2, 1, 1, 0 }, { 2, 0, 0, 0 },
                                     { 1, 1, 1, 0 }, { 1, 0, 0, 0 }, { 1, 1, 1, 0 }, { 1, 0, 0, 0 },
                                     { 1, 1, 1, 0 }, { 1, 0, 0, 0 }, { 1, 1, 1, 0 }, { 1, 0, 0, 0 } });
            break;

        case 10: p.points = buildSteps (fromPattern ("110110110110")); break;        // Triplet-Gate
        default: p.points = buildSteps (fromPattern ("1011101110111011", 0.08f, -0.6f)); break; // Pluck
    }

    return p;
}

std::vector<CurvePoint> BoppCutAudioProcessor::getCurve() const
{
    const juce::SpinLock::ScopedLockType sl (curveLock);
    return curve;
}

void BoppCutAudioProcessor::setCurve (std::vector<CurvePoint> pts)
{
    if (pts.size() < 2)
        return;

    std::sort (pts.begin(), pts.end(), [] (const CurvePoint& a, const CurvePoint& b) { return a.x < b.x; });
    pts.front().x = 0.f;
    pts.back().x = 1.f;

    for (auto& p : pts)
    {
        p.y = juce::jlimit (0.f, 1.f, p.y);
        p.bend = juce::jlimit (-1.f, 1.f, p.bend);
    }

    std::array<float, tableSize + 1> t {};
    for (int i = 0; i <= tableSize; ++i)
        t[(size_t) i] = juce::jlimit (0.f, 1.f, evaluate (pts, (float) i / (float) tableSize));

    const juce::SpinLock::ScopedLockType sl (curveLock);
    curve = std::move (pts);
    table = t;
    curveVersion.fetch_add (1);
}

// ---------------------------------------------------------------- State

void BoppCutAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    if (xml == nullptr)
        return;

    auto* c = xml->createNewChildElement ("CURVE");
    for (const auto& p : getCurve())
    {
        auto* e = c->createNewChildElement ("P");
        e->setAttribute ("x", (double) p.x);
        e->setAttribute ("y", (double) p.y);
        e->setAttribute ("bend", (double) p.bend);
    }

    copyXmlToBinary (*xml, destData);
}

void BoppCutAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml == nullptr)
        return;

    if (auto* c = xml->getChildByName ("CURVE"))
    {
        std::vector<CurvePoint> pts;
        for (auto* e : c->getChildIterator())
            pts.push_back ({ (float) e->getDoubleAttribute ("x"),
                             (float) e->getDoubleAttribute ("y"),
                             (float) e->getDoubleAttribute ("bend") });

        xml->removeChildElement (c, true);
        setCurve (std::move (pts));
    }

    if (xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* BoppCutAudioProcessor::createEditor()
{
    return new BoppCutAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BoppCutAudioProcessor();
}
