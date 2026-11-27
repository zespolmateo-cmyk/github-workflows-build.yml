#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>

namespace IDs
{
    inline constexpr const char* power   = "power";
    inline constexpr const char* gain    = "gain";      // stepped LINE / MIC selector
    inline constexpr const char* micZ    = "micZ";      // false = LO, true = HI
    inline constexpr const char* pad     = "pad";       // -20 dB
    inline constexpr const char* hfGain  = "hfGain";    // 12 kHz shelf
    inline constexpr const char* midFreq = "midFreq";
    inline constexpr const char* midGain = "midGain";
    inline constexpr const char* lfFreq  = "lfFreq";
    inline constexpr const char* lfGain  = "lfGain";
    inline constexpr const char* hpf     = "hpf";
    inline constexpr const char* eql     = "eql";
    inline constexpr const char* phase   = "phase";
    inline constexpr const char* fader   = "fader";
    inline constexpr const char* output  = "output";
}

// Gain selector: 7 LINE steps (-20..+10) followed by 11 MIC steps (30..80)
struct GainStep { bool mic; int value; };
GainStep gainStepFor (int index);
juce::StringArray gainStepNames();

inline const std::array<float, 6> kMidFreqs { 360.0f, 700.0f, 1600.0f, 3200.0f, 4800.0f, 7200.0f };
inline const std::array<float, 5> kLfFreqs  { 0.0f, 35.0f, 60.0f, 110.0f, 220.0f };    // 0 = OFF
inline const std::array<float, 5> kHpfFreqs { 0.0f, 50.0f, 80.0f, 160.0f, 300.0f };    // 0 = OFF

//==============================================================================
struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    std::array<float, 2> z1 {}, z2 {};

    float process (int ch, float x) noexcept
    {
        const auto c = (size_t) ch;
        const float y = b0 * x + z1[c];
        z1[c] = b1 * x - a1 * y + z2[c];
        z2[c] = b2 * x - a2 * y;
        return y;
    }

    void reset() noexcept { z1 = {}; z2 = {}; }
    void setIdentity() noexcept { b0 = 1; b1 = b2 = a1 = a2 = 0; }

    void setPeak      (double sr, double f, double q, double gainDb) noexcept;
    void setLowShelf  (double sr, double f, double q, double gainDb) noexcept;
    void setHighShelf (double sr, double f, double q, double gainDb) noexcept;
    void setHighpass  (double sr, double f, double q) noexcept;

private:
    void assign (double nb0, double nb1, double nb2, double na0, double na1, double na2) noexcept;
};

struct OnePoleHP
{
    float a = 0;
    std::array<float, 2> xPrev {}, yPrev {};
    void set (double sr, double f) noexcept { a = (float) std::exp (-juce::MathConstants<double>::twoPi * f / sr); }
    float process (int ch, float x) noexcept
    {
        const auto c = (size_t) ch;
        const float y = a * (yPrev[c] + x - xPrev[c]);
        xPrev[c] = x; yPrev[c] = y;
        return y;
    }
    void reset() noexcept { xPrev = {}; yPrev = {}; }
};

//==============================================================================
class Mateo1073AudioProcessor : public juce::AudioProcessor
{
public:
    Mateo1073AudioProcessor();
    ~Mateo1073AudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Mateo 1073"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    juce::AudioProcessorValueTreeState apvts;

    std::array<std::atomic<float>, 2> meter;

private:
    void updateFilters (bool force);
    float saturate (float x, float headroom, float even) const noexcept;

    double osRate = 88200.0;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler;
    int numOsChannels = 0;

    Biquad hpf2, hfShelf, midBell, lfShelf, zShelfLo, zShelfHi;
    OnePoleHP hpf1, dcBlock;

    juce::SmoothedValue<float> preGainSm, outGainSm, hfSm, midSm, lfSm;
    juce::SmoothedValue<float> driveMixSm;   // MIC = 1, LINE = 0 (more colour on MIC)

    int lastMidIdx = -1, lastLfIdx = -1, lastHpfIdx = -1;
    bool lastMicZ = false;

    std::atomic<float> *pPower, *pGain, *pMicZ, *pPad, *pHf, *pMidF, *pMidG, *pLfF, *pLfG,
                       *pHpf, *pEql, *pPhase, *pFader, *pOut;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Mateo1073AudioProcessor)
};
