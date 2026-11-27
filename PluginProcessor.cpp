#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
GainStep gainStepFor (int index)
{
    index = juce::jlimit (0, 17, index);
    if (index < 7)  return { false, -20 + index * 5 };       // LINE -20 .. +10
    return { true, 30 + (index - 7) * 5 };                   // MIC 30 .. 80
}

juce::StringArray gainStepNames()
{
    juce::StringArray s;
    for (int i = 0; i < 18; ++i)
    {
        const auto g = gainStepFor (i);
        s.add ((g.mic ? "MIC " : "LINE ") + (g.value > 0 && ! g.mic ? "+" : juce::String()) + juce::String (g.value));
    }
    return s;
}

//==============================================================================
void Biquad::assign (double nb0, double nb1, double nb2, double na0, double na1, double na2) noexcept
{
    b0 = (float) (nb0 / na0); b1 = (float) (nb1 / na0); b2 = (float) (nb2 / na0);
    a1 = (float) (na1 / na0); a2 = (float) (na2 / na0);
}

void Biquad::setPeak (double sr, double f, double q, double gainDb) noexcept
{
    const double A = std::pow (10.0, gainDb / 40.0);
    const double w0 = juce::MathConstants<double>::twoPi * juce::jmin (f, sr * 0.45) / sr;
    const double c = std::cos (w0), alpha = std::sin (w0) / (2.0 * q);
    assign (1.0 + alpha * A, -2.0 * c, 1.0 - alpha * A, 1.0 + alpha / A, -2.0 * c, 1.0 - alpha / A);
}

void Biquad::setLowShelf (double sr, double f, double q, double gainDb) noexcept
{
    const double A = std::pow (10.0, gainDb / 40.0);
    const double w0 = juce::MathConstants<double>::twoPi * juce::jmin (f, sr * 0.45) / sr;
    const double c = std::cos (w0), alpha = std::sin (w0) / (2.0 * q);
    const double k = 2.0 * std::sqrt (A) * alpha;
    assign (A * ((A + 1) - (A - 1) * c + k),
            2.0 * A * ((A - 1) - (A + 1) * c),
            A * ((A + 1) - (A - 1) * c - k),
            (A + 1) + (A - 1) * c + k,
            -2.0 * ((A - 1) + (A + 1) * c),
            (A + 1) + (A - 1) * c - k);
}

void Biquad::setHighShelf (double sr, double f, double q, double gainDb) noexcept
{
    const double A = std::pow (10.0, gainDb / 40.0);
    const double w0 = juce::MathConstants<double>::twoPi * juce::jmin (f, sr * 0.45) / sr;
    const double c = std::cos (w0), alpha = std::sin (w0) / (2.0 * q);
    const double k = 2.0 * std::sqrt (A) * alpha;
    assign (A * ((A + 1) + (A - 1) * c + k),
            -2.0 * A * ((A - 1) + (A + 1) * c),
            A * ((A + 1) + (A - 1) * c - k),
            (A + 1) - (A - 1) * c + k,
            2.0 * ((A - 1) - (A + 1) * c),
            (A + 1) - (A - 1) * c - k);
}

void Biquad::setHighpass (double sr, double f, double q) noexcept
{
    const double w0 = juce::MathConstants<double>::twoPi * juce::jmin (f, sr * 0.45) / sr;
    const double c = std::cos (w0), alpha = std::sin (w0) / (2.0 * q);
    assign ((1.0 + c) * 0.5, -(1.0 + c), (1.0 + c) * 0.5, 1.0 + alpha, -2.0 * c, 1.0 - alpha);
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout Mateo1073AudioProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;

    auto dbAttr = [] (int decimals)
    {
        return AudioParameterFloatAttributes()
                 .withLabel ("dB")
                 .withStringFromValueFunction ([decimals] (float v, int)
                 {
                     return (v > 0.04f ? "+" : "") + String (v, decimals) + " dB";
                 });
    };

    p.push_back (std::make_unique<AudioParameterBool>   (ParameterID { IDs::power, 1 }, "Power", true));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { IDs::gain, 1 }, "Gain", gainStepNames(), 4)); // LINE 0
    p.push_back (std::make_unique<AudioParameterBool>   (ParameterID { IDs::micZ, 1 }, "Mic Z HI", false));
    p.push_back (std::make_unique<AudioParameterBool>   (ParameterID { IDs::pad, 1 }, "Pad -20", false));

    p.push_back (std::make_unique<AudioParameterFloat>  (ParameterID { IDs::hfGain, 1 }, "High 12k",
                                                         NormalisableRange<float> (-16.0f, 16.0f, 0.1f), 0.0f, dbAttr (1)));

    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { IDs::midFreq, 1 }, "Mid Freq",
                                                         StringArray { "0.36 kHz", "0.7 kHz", "1.6 kHz", "3.2 kHz", "4.8 kHz", "7.2 kHz" }, 2));
    p.push_back (std::make_unique<AudioParameterFloat>  (ParameterID { IDs::midGain, 1 }, "Mid Gain",
                                                         NormalisableRange<float> (-18.0f, 18.0f, 0.1f), 0.0f, dbAttr (1)));

    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { IDs::lfFreq, 1 }, "Low Freq",
                                                         StringArray { "OFF", "35 Hz", "60 Hz", "110 Hz", "220 Hz" }, 0));
    p.push_back (std::make_unique<AudioParameterFloat>  (ParameterID { IDs::lfGain, 1 }, "Low Gain",
                                                         NormalisableRange<float> (-16.0f, 16.0f, 0.1f), 0.0f, dbAttr (1)));

    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { IDs::hpf, 1 }, "High Pass",
                                                         StringArray { "OFF", "50 Hz", "80 Hz", "160 Hz", "300 Hz" }, 0));

    p.push_back (std::make_unique<AudioParameterBool>   (ParameterID { IDs::eql, 1 }, "EQ In", true));
    p.push_back (std::make_unique<AudioParameterBool>   (ParameterID { IDs::phase, 1 }, "Phase", false));

    NormalisableRange<float> faderRange (-60.0f, 10.0f, 0.1f);
    faderRange.setSkewForCentre (-12.0f);
    p.push_back (std::make_unique<AudioParameterFloat>  (ParameterID { IDs::fader, 1 }, "Fader", faderRange, 0.0f,
                    AudioParameterFloatAttributes().withLabel ("dB").withStringFromValueFunction ([] (float v, int)
                    {
                        if (v <= -59.9f) return String ("-inf");
                        return (v > 0.04f ? "+" : "") + String (v, 1) + " dB";
                    })));

    p.push_back (std::make_unique<AudioParameterFloat>  (ParameterID { IDs::output, 1 }, "Output",
                                                         NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f, dbAttr (1)));

    return { p.begin(), p.end() };
}

//==============================================================================
Mateo1073AudioProcessor::Mateo1073AudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Mateo1073", createLayout())
{
    meter[0] = 0.0f; meter[1] = 0.0f;

    auto get = [this] (const char* id) { return apvts.getRawParameterValue (id); };
    pPower = get (IDs::power);  pGain = get (IDs::gain);     pMicZ = get (IDs::micZ);   pPad = get (IDs::pad);
    pHf    = get (IDs::hfGain); pMidF = get (IDs::midFreq);  pMidG = get (IDs::midGain);
    pLfF   = get (IDs::lfFreq); pLfG  = get (IDs::lfGain);   pHpf  = get (IDs::hpf);
    pEql   = get (IDs::eql);    pPhase = get (IDs::phase);   pFader = get (IDs::fader); pOut = get (IDs::output);
}

bool Mateo1073AudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet(), out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) return false;
    if (in  != juce::AudioChannelSet::mono() && in  != juce::AudioChannelSet::stereo()) return false;
    return in.size() <= out.size();
}

void Mateo1073AudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    numOsChannels = 2;
    oversampler = std::make_unique<juce::dsp::Oversampling<float>> (
        (size_t) numOsChannels, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true);
    oversampler->initProcessing ((size_t) juce::jmax (1, samplesPerBlock));
    setLatencySamples (juce::roundToInt (oversampler->getLatencyInSamples()));

    osRate = sampleRate * 2.0;

    for (auto* f : { &hpf2, &hfShelf, &midBell, &lfShelf, &zShelfLo, &zShelfHi }) f->reset();
    hpf1.reset(); dcBlock.reset();
    dcBlock.set (osRate, 5.0);
    zShelfLo.setLowShelf  (osRate, 90.0, 0.6, 0.8);     // Mic Z LO: a touch more weight
    zShelfHi.setHighShelf (osRate, 9000.0, 0.6, 1.0);   // Mic Z HI: a touch more air

    for (auto* s : { &preGainSm, &outGainSm, &hfSm, &midSm, &lfSm, &driveMixSm })
        s->reset (osRate, 0.03);

    lastMidIdx = lastLfIdx = lastHpfIdx = -1;
    updateFilters (true);

    const auto step = gainStepFor ((int) pGain->load());
    const float preDb = (step.mic ? (float) step.value - 50.0f : (float) step.value) + (pPad->load() > 0.5f ? -20.0f : 0.0f);
    const float faderDb = pFader->load();
    preGainSm.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (preDb));
    driveMixSm.setCurrentAndTargetValue (step.mic ? 1.0f : 0.0f);
    outGainSm.setCurrentAndTargetValue ((faderDb <= -59.9f ? 0.0f : juce::Decibels::decibelsToGain (faderDb))
                                        * juce::Decibels::decibelsToGain (pOut->load()));
    hfSm.setCurrentAndTargetValue (pHf->load());
    midSm.setCurrentAndTargetValue (pMidG->load());
    lfSm.setCurrentAndTargetValue (pLfG->load());
    updateFilters (true);
}

void Mateo1073AudioProcessor::updateFilters (bool force)
{
    const int midIdx = juce::jlimit (0, 5, (int) pMidF->load());
    const int lfIdx  = juce::jlimit (0, 4, (int) pLfF->load());
    const int hpfIdx = juce::jlimit (0, 4, (int) pHpf->load());

    const bool gainsMoving = hfSm.isSmoothing() || midSm.isSmoothing() || lfSm.isSmoothing();

    if (force || gainsMoving || midIdx != lastMidIdx || lfIdx != lastLfIdx)
    {
        hfShelf.setHighShelf (osRate, 12000.0, 0.6, hfSm.getCurrentValue());
        midBell.setPeak (osRate, kMidFreqs[(size_t) midIdx], 0.7, midSm.getCurrentValue());
        if (lfIdx > 0) lfShelf.setLowShelf (osRate, kLfFreqs[(size_t) lfIdx], 0.55, lfSm.getCurrentValue());
        else           lfShelf.setIdentity();
        lastMidIdx = midIdx; lastLfIdx = lfIdx;
    }

    if (force || hpfIdx != lastHpfIdx)
    {
        if (hpfIdx > 0)
        {
            hpf1.set (osRate, kHpfFreqs[(size_t) hpfIdx]);
            hpf2.setHighpass (osRate, kHpfFreqs[(size_t) hpfIdx], 1.0);   // 1st + 2nd order = 18 dB/oct
        }
        lastHpfIdx = hpfIdx;
    }
}

// Asymmetric soft clip: different headroom per polarity -> even + odd harmonics, always monotonic.
float Mateo1073AudioProcessor::saturate (float x, float headroom, float even) const noexcept
{
    const float h = x >= 0.0f ? headroom : headroom * (1.0f + even);
    return h * std::tanh (x / h);
}

void Mateo1073AudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numIn = getTotalNumInputChannels(), numOut = getTotalNumOutputChannels();
    const int n = buffer.getNumSamples();
    if (n == 0 || oversampler == nullptr) return;

    if (numIn == 1 && numOut > 1)
        buffer.copyFrom (1, 0, buffer, 0, 0, n);
    else
        for (int i = numIn; i < numOut; ++i) buffer.clear (i, 0, n);

    const int chans = juce::jmin (numOut, numOsChannels);

    // ---- targets ----
    const auto step = gainStepFor ((int) pGain->load());
    const float preDb = step.mic ? (float) step.value - 50.0f : (float) step.value;
    const float padDb = pPad->load() > 0.5f ? -20.0f : 0.0f;
    preGainSm.setTargetValue (juce::Decibels::decibelsToGain (preDb + padDb));
    driveMixSm.setTargetValue (step.mic ? 1.0f : 0.0f);

    const float faderDb = pFader->load();
    const float faderGain = faderDb <= -59.9f ? 0.0f : juce::Decibels::decibelsToGain (faderDb);
    outGainSm.setTargetValue (faderGain * juce::Decibels::decibelsToGain (pOut->load()));

    hfSm.setTargetValue (pHf->load());
    midSm.setTargetValue (pMidG->load());
    lfSm.setTargetValue (pLfG->load());

    const bool power = pPower->load() > 0.5f;
    const bool eqIn  = pEql->load() > 0.5f;
    const bool invert = pPhase->load() > 0.5f;
    const bool micZHi = pMicZ->load() > 0.5f;
    const int hpfIdx = juce::jlimit (0, 4, (int) pHpf->load());
    const int lfIdx  = juce::jlimit (0, 4, (int) pLfF->load());

    if (micZHi != lastMicZ) { zShelfLo.reset(); zShelfHi.reset(); lastMicZ = micZHi; }

    juce::dsp::AudioBlock<float> block (buffer.getArrayOfWritePointers(), (size_t) chans, (size_t) n);
    auto os = oversampler->processSamplesUp (block);

    if (power)
    {
        const int osN = (int) os.getNumSamples();
        updateFilters (false);

        for (int i = 0; i < osN; ++i)
        {
            if ((i & 31) == 0 && i > 0)
            {
                hfSm.skip (31); midSm.skip (31); lfSm.skip (31);   // advance coefficient smoothers
                updateFilters (false);
            }

            const float pre  = preGainSm.getNextValue();
            const float out  = outGainSm.getNextValue();
            const float mix  = driveMixSm.getNextValue();
            const float headroom = 2.0f - 0.7f * mix;    // MIC drives harder
            const float even     = 0.10f + 0.30f * mix;  // and adds more 2nd harmonic

            for (int c = 0; c < chans; ++c)
            {
                float* d = os.getChannelPointer ((size_t) c);
                float x = d[i] * pre;

                x = saturate (x, headroom, even);                            // input transformer / preamp
                x = micZHi ? zShelfHi.process (c, x) : zShelfLo.process (c, x);

                if (hpfIdx > 0) x = hpf2.process (c, hpf1.process (c, x));

                if (eqIn)
                {
                    if (lfIdx > 0) x = lfShelf.process (c, x);
                    x = midBell.process (c, x);
                    x = hfShelf.process (c, x);
                }

                x = saturate (x, 2.6f, 0.06f);                               // output stage
                x = dcBlock.process (c, x);
                if (invert) x = -x;

                d[i] = x * out;
            }
        }

        hfSm.skip (osN % 32); midSm.skip (osN % 32); lfSm.skip (osN % 32);
    }

    oversampler->processSamplesDown (block);

    if (numOut > 1 && chans == 1)
        buffer.copyFrom (1, 0, buffer, 0, 0, n);

    for (int c = 0; c < juce::jmin (2, numOut); ++c)
    {
        const float pk = buffer.getMagnitude (c, 0, n);
        if (pk > meter[(size_t) c].load()) meter[(size_t) c] = pk;
    }
    if (numOut == 1)
        meter[1] = meter[0].load();
}

//==============================================================================
void Mateo1073AudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void Mateo1073AudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* Mateo1073AudioProcessor::createEditor()
{
    return new Mateo1073AudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new Mateo1073AudioProcessor();
}
