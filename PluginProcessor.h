#pragma once
#include <JuceHeader.h>
#include <array>
#include <atomic>
#include <vector>

// Ein Punkt der Lautstärke-Kurve ("Mund" des Monsters)
struct CurvePoint
{
    float x = 0.f;     // 0..1  Position im Zyklus
    float y = 1.f;     // 0..1  Lautstärke
    float bend = 0.f;  // -1..1 Krümmung des Segments bis zum nächsten Punkt
};

class BoppCutAudioProcessor : public juce::AudioProcessor
{
public:
    static constexpr int tableSize = 1024;

    BoppCutAudioProcessor();
    ~BoppCutAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "BOPP-CUT"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Kurve (nur vom Message-Thread aufrufen)
    std::vector<CurvePoint> getCurve() const;
    void setCurve (std::vector<CurvePoint> points);

    static float evaluate (const std::vector<CurvePoint>& points, float x);

    struct Preset
    {
        juce::String name;
        int rate;                       // Rate-Index (2 = 1 Bar), -1 = Rate nicht ändern
        std::vector<CurvePoint> points;
    };
    static int getNumPresets();
    static Preset getPreset (int index);

    // Für die Anzeige im Editor
    float getCurrentPhase() const { return currentPhase.load(); }
    float getCurrentValue() const { return currentValue.load(); }
    int getCurveVersion() const { return curveVersion.load(); }

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    mutable juce::SpinLock curveLock;
    std::vector<CurvePoint> curve;
    std::array<float, tableSize + 1> table {};      // geschützt durch curveLock
    std::array<float, tableSize + 1> audioTable {}; // nur Audio-Thread

    double sampleRate = 44100.0;
    double freePpq = 0.0;
    float smoothState = 1.f;

    std::atomic<float>* rateParam = nullptr;
    std::atomic<float>* depthParam = nullptr;
    std::atomic<float>* phaseParam = nullptr;
    std::atomic<float>* smoothParam = nullptr;
    std::atomic<int> curveVersion { 0 };

    std::atomic<float> currentPhase { 0.f };
    std::atomic<float> currentValue { 1.f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BoppCutAudioProcessor)
};
