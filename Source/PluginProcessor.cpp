#include "PluginProcessor.h"
#include "PluginEditor.h"

ScratchMaster4AudioProcessor::ScratchMaster4AudioProcessor()
    : AudioProcessor(BusesProperties()
                     .withInput("Input", juce::AudioChannelSet::stereo(), true)
                     .withOutput("Output", juce::AudioChannelSet::stereo(), true))
    , apvts(*this, nullptr, "PARAMETERS", sm4::params::createParameterLayout())
    , scratchEngine(phraseBuffer, telemetry, samplePlayer)
{
    pIntensity    = apvts.getRawParameterValue(sm4::params::kIntensity);
    pHumanize     = apvts.getRawParameterValue(sm4::params::kHumanize);
    pCutSharpness = apvts.getRawParameterValue(sm4::params::kCutSharpness);
    pStyle        = apvts.getRawParameterValue(sm4::params::kStyle);
    pVinylSpeed   = apvts.getRawParameterValue(sm4::params::kVinylSpeed);
    pInertia      = apvts.getRawParameterValue(sm4::params::kInertia);
    pFreeze       = apvts.getRawParameterValue(sm4::params::kFreeze);
    pCrossfader   = apvts.getRawParameterValue(sm4::params::kCrossfader);
    pManualFader  = apvts.getRawParameterValue(sm4::params::kManualFader);
    pSourceMode   = apvts.getRawParameterValue(sm4::params::kSourceMode);
    pPhraseBars   = apvts.getRawParameterValue(sm4::params::kPhraseBars);

    // Seed and bake initial musical phrase before audio starts
    const uint64_t initialSeed = static_cast<uint64_t>(juce::Time::getHighResolutionTicks()) ^ 0x5C4A7C40ULL;
    phraseGenerator.reseed(initialSeed);

    sm4::PhraseData initialPhrase;
    phraseGenerator.generatePhrase(initialPhrase,
                                   sm4::ScratchStyle::BattleAgg,
                                   getNumBarsFromParam(),
                                   pIntensity->load() * 0.01f,
                                   pHumanize->load() * 0.01f,
                                   92.0);
    phraseBuffer.setInitialPhrase(initialPhrase);

    // Lightweight phrase planner timer on message thread (works even when editor is closed)
    startTimer(25);
}

ScratchMaster4AudioProcessor::~ScratchMaster4AudioProcessor()
{
    stopTimer();
}

void ScratchMaster4AudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    scratchEngine.prepare(sampleRate, samplesPerBlock);
}

void ScratchMaster4AudioProcessor::releaseResources()
{
    scratchEngine.reset();
}

bool ScratchMaster4AudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;

    const auto in = layouts.getMainInputChannelSet();
    if (in != out && !in.isDisabled())
        return false;

    return true;
}

void ScratchMaster4AudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int totalIn = getTotalNumInputChannels();
    const int totalOut = getTotalNumOutputChannels();
    for (int ch = totalIn; ch < totalOut; ++ch)
        buffer.clear(ch, 0, buffer.getNumSamples());

    double bpm = lastKnownBpm.load(std::memory_order_relaxed);
    double ppq = 0.0;
    bool hasPpq = false;
    bool isPlaying = false;

    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (auto hostBpm = pos->getBpm())
            {
                if (*hostBpm > 20.0 && *hostBpm < 300.0)
                {
                    bpm = *hostBpm;
                    lastKnownBpm.store(bpm, std::memory_order_relaxed);
                }
            }
            if (auto hostPpq = pos->getPpqPosition())
            {
                ppq = *hostPpq;
                hasPpq = true;
            }
            isPlaying = pos->getIsPlaying();
        }
    }

    sm4::EngineParams ep;
    ep.intensityNorm    = std::clamp(pIntensity->load(std::memory_order_relaxed) * 0.01f, 0.0f, 1.0f);
    ep.humanizeNorm     = std::clamp(pHumanize->load(std::memory_order_relaxed) * 0.01f, 0.0f, 1.0f);
    ep.cutSharpnessNorm = std::clamp(pCutSharpness->load(std::memory_order_relaxed) * 0.01f, 0.0f, 1.0f);
    ep.vinylSpeed       = std::clamp(pVinylSpeed->load(std::memory_order_relaxed), 0.5f, 1.8f);
    ep.inertiaNorm      = std::clamp(pInertia->load(std::memory_order_relaxed) * 0.01f, 0.0f, 1.0f);
    ep.freeze           = pFreeze->load(std::memory_order_relaxed) > 0.5f;
    ep.manualFader      = pManualFader->load(std::memory_order_relaxed) > 0.5f;
    ep.manualFaderValue = std::clamp(pCrossfader->load(std::memory_order_relaxed), 0.0f, 1.0f);
    ep.sourceMode       = (pSourceMode->load(std::memory_order_relaxed) > 0.5f)
                          ? sm4::InputSourceMode::LoadedSample
                          : sm4::InputSourceMode::LiveInput;
    ep.style            = static_cast<sm4::ScratchStyle>(
        std::clamp(static_cast<int>(std::round(pStyle->load(std::memory_order_relaxed))), 0, sm4::kNumStyles - 1));

    scratchEngine.process(buffer, ep, bpm, ppq, hasPpq, isPlaying);
}

void ScratchMaster4AudioProcessor::timerCallback()
{
    samplePlayer.garbageCollectRetired();

    const bool frozen = pFreeze->load(std::memory_order_relaxed) > 0.5f;
    if (!frozen && phraseBuffer.consumeNeedNextPhrase())
    {
        generateIntoInactiveSlot(false);
    }
}

void ScratchMaster4AudioProcessor::generateIntoInactiveSlot(bool swapImmediately)
{
    const auto style = static_cast<sm4::ScratchStyle>(
        std::clamp(static_cast<int>(std::round(pStyle->load(std::memory_order_relaxed))), 0, sm4::kNumStyles - 1));
    const float intensity = pIntensity->load(std::memory_order_relaxed) * 0.01f;
    const float humanize  = pHumanize->load(std::memory_order_relaxed) * 0.01f;
    const double bpm      = lastKnownBpm.load(std::memory_order_relaxed);

    sm4::PhraseData& target = phraseBuffer.getInactiveSlotForWriting();
    phraseGenerator.generatePhrase(target, style, getNumBarsFromParam(), intensity, humanize, bpm);
    phraseBuffer.publishPendingSlot(swapImmediately);
}

void ScratchMaster4AudioProcessor::triggerReroll(bool swapImmediately)
{
    const uint64_t nonce = rerollNonce.fetch_add(1u, std::memory_order_relaxed);
    const uint64_t seed = static_cast<uint64_t>(juce::Time::getHighResolutionTicks())
                        ^ (nonce * 0x9E3779B97F4A7C15ULL);
    phraseGenerator.reseed(seed);
    generateIntoInactiveSlot(swapImmediately);
}

int ScratchMaster4AudioProcessor::getNumBarsFromParam() const noexcept
{
    const int choice = static_cast<int>(std::round(pPhraseBars->load(std::memory_order_relaxed)));
    if (choice == 0) return 1;
    if (choice == 2) return 4;
    return 2;
}

void ScratchMaster4AudioProcessor::applyFactoryPreset(int presetIndex)
{
    if (presetIndex < 0 || presetIndex >= static_cast<int>(sm4::params::kFactoryPresets.size()))
        return;

    currentPresetIndex = presetIndex;
    const auto& preset = sm4::params::kFactoryPresets[static_cast<size_t>(presetIndex)];

    auto setParam = [this](const char* id, float realVal)
    {
        if (auto* param = apvts.getParameter(id))
            param->setValueNotifyingHost(param->convertTo0to1(realVal));
    };

    setParam(sm4::params::kIntensity,    preset.intensity);
    setParam(sm4::params::kHumanize,     preset.humanize);
    setParam(sm4::params::kCutSharpness, preset.cutSharpness);
    setParam(sm4::params::kStyle,        static_cast<float>(preset.style));
    setParam(sm4::params::kVinylSpeed,   preset.vinylSpeed);
    setParam(sm4::params::kInertia,      preset.inertia);
    setParam(sm4::params::kPhraseBars,   static_cast<float>(preset.phraseBars));

    triggerReroll(true);
}

bool ScratchMaster4AudioProcessor::loadSampleFile(const juce::File& file)
{
    if (samplePlayer.loadFromFile(file))
    {
        if (auto* param = apvts.getParameter(sm4::params::kSourceMode))
            param->setValueNotifyingHost(param->convertTo0to1(1.0f));
        return true;
    }
    return false;
}

void ScratchMaster4AudioProcessor::toggleSourceMode()
{
    if (auto* param = apvts.getParameter(sm4::params::kSourceMode))
    {
        const bool currentlySample = pSourceMode->load() > 0.5f;
        const float nextVal = (currentlySample || !samplePlayer.hasSample()) ? 0.0f : 1.0f;
        param->setValueNotifyingHost(param->convertTo0to1(nextVal));
    }
}

void ScratchMaster4AudioProcessor::setManualFader(float value, bool manualActive)
{
    if (auto* faderParam = apvts.getParameter(sm4::params::kCrossfader))
        faderParam->setValueNotifyingHost(faderParam->convertTo0to1(std::clamp(value, 0.0f, 1.0f)));
    if (auto* manParam = apvts.getParameter(sm4::params::kManualFader))
        manParam->setValueNotifyingHost(manualActive ? 1.0f : 0.0f);
}

bool ScratchMaster4AudioProcessor::isSampleModeActive() const noexcept
{
    return (pSourceMode->load(std::memory_order_relaxed) > 0.5f) && samplePlayer.hasSample();
}

juce::String ScratchMaster4AudioProcessor::getLoadedSampleName() const
{
    return samplePlayer.getLoadedFileName();
}

int ScratchMaster4AudioProcessor::getNumPrograms()
{
    return static_cast<int>(sm4::params::kFactoryPresets.size());
}

int ScratchMaster4AudioProcessor::getCurrentProgram()
{
    return currentPresetIndex;
}

void ScratchMaster4AudioProcessor::setCurrentProgram(int index)
{
    applyFactoryPreset(index);
}

const juce::String ScratchMaster4AudioProcessor::getProgramName(int index)
{
    if (index >= 0 && index < static_cast<int>(sm4::params::kFactoryPresets.size()))
        return sm4::params::kFactoryPresets[static_cast<size_t>(index)].name;
    return {};
}

void ScratchMaster4AudioProcessor::changeProgramName(int, const juce::String&) {}

void ScratchMaster4AudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void ScratchMaster4AudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioProcessorEditor* ScratchMaster4AudioProcessor::createEditor()
{
    return new ScratchMaster4AudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ScratchMaster4AudioProcessor();
}
