#include "PluginProcessor.h"
#include "PluginEditor.h"

MossCompProcessor::MossCompProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createParameterLayout())
{
    thresholdParam = apvts.getRawParameterValue ("threshold");
    ratioParam     = apvts.getRawParameterValue ("ratio");
    attackParam    = apvts.getRawParameterValue ("attack");
    releaseParam   = apvts.getRawParameterValue ("release");
    kneeParam      = apvts.getRawParameterValue ("knee");
    makeupParam    = apvts.getRawParameterValue ("makeup");
    mixParam       = apvts.getRawParameterValue ("mix");
}

juce::AudioProcessorValueTreeState::ParameterLayout MossCompProcessor::createParameterLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> params;

    auto add = [&params] (const char* id, const char* name,
                          NormalisableRange<float> range, float def, const char* unit)
    {
        params.push_back (std::make_unique<AudioParameterFloat> (
            ParameterID { id, 1 }, name, range, def,
            AudioParameterFloatAttributes().withLabel (unit)));
    };

    add ("threshold", "Threshold", NormalisableRange<float> (-60.0f, 0.0f, 0.1f),            -18.0f, "dB");
    add ("ratio",     "Ratio",     NormalisableRange<float> (1.0f, 20.0f, 0.01f, 0.45f),      4.0f, ":1");
    add ("attack",    "Attack",    NormalisableRange<float> (0.1f, 200.0f, 0.01f, 0.4f),     10.0f, "ms");
    add ("release",   "Release",   NormalisableRange<float> (5.0f, 1000.0f, 0.1f, 0.4f),    120.0f, "ms");
    add ("knee",      "Knee",      NormalisableRange<float> (0.0f, 24.0f, 0.1f),              6.0f, "dB");
    add ("makeup",    "Makeup",    NormalisableRange<float> (0.0f, 24.0f, 0.1f),              0.0f, "dB");
    add ("mix",       "Mix",       NormalisableRange<float> (0.0f, 100.0f, 0.1f),           100.0f, "%");

    return { params.begin(), params.end() };
}

void MossCompProcessor::prepareToPlay (double sampleRate, int)
{
    currentSampleRate = sampleRate;
    grEnvelopeDb = 0.0f;
    gainReductionDb.store (0.0f);
}

bool MossCompProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;

    return out == layouts.getMainInputChannelSet();
}

void MossCompProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numChannels = juce::jmin (buffer.getNumChannels(), 2);
    const int numSamples  = buffer.getNumSamples();
    if (numChannels == 0 || numSamples == 0)
        return;

    const float threshold = thresholdParam->load();
    const float ratio     = ratioParam->load();
    const float attackMs  = attackParam->load();
    const float releaseMs = releaseParam->load();
    const float knee      = kneeParam->load();
    const float makeupDb  = makeupParam->load();
    const float mix       = mixParam->load() * 0.01f;

    const float sr = (float) currentSampleRate;
    const float attackCoef  = std::exp (-1.0f / (0.001f * attackMs  * sr));
    const float releaseCoef = std::exp (-1.0f / (0.001f * releaseMs * sr));

    float* data[2] = { buffer.getWritePointer (0),
                       numChannels > 1 ? buffer.getWritePointer (1) : nullptr };

    for (int i = 0; i < numSamples; ++i)
    {
        // Уровень сигнала (оба канала вместе, чтобы стерео-картинка не "плыла")
        float peak = 0.0f;
        for (int ch = 0; ch < numChannels; ++ch)
            peak = juce::jmax (peak, std::abs (data[ch][i]));

        const float levelDb = juce::Decibels::gainToDecibels (peak, -100.0f);

        // Статическая кривая компрессии с мягким коленом
        const float over = levelDb - threshold;
        float outDb;

        if (2.0f * over < -knee)
            outDb = levelDb;
        else if (knee > 0.01f && 2.0f * std::abs (over) <= knee)
        {
            const float x = over + knee * 0.5f;
            outDb = levelDb + (1.0f / ratio - 1.0f) * x * x / (2.0f * knee);
        }
        else
            outDb = threshold + over / ratio;

        const float targetGr = juce::jmax (0.0f, levelDb - outDb); // сколько дБ нужно убрать

        // Сглаживание: быстро реагируем при росте сжатия (attack), медленно отпускаем (release)
        const float coef = targetGr > grEnvelopeDb ? attackCoef : releaseCoef;
        grEnvelopeDb = coef * grEnvelopeDb + (1.0f - coef) * targetGr;

        const float gain = juce::Decibels::decibelsToGain (makeupDb - grEnvelopeDb);

        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float dry = data[ch][i];
            data[ch][i] = dry * (1.0f - mix) + dry * gain * mix;
        }
    }

    gainReductionDb.store (grEnvelopeDb);
}

juce::AudioProcessorEditor* MossCompProcessor::createEditor()
{
    return new MossCompEditor (*this);
}

void MossCompProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void MossCompProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MossCompProcessor();
}
