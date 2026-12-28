#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "UI/Theme.h"

ScratchMaster4AudioProcessorEditor::ScratchMaster4AudioProcessorEditor(ScratchMaster4AudioProcessor& p)
    : AudioProcessorEditor(&p)
    , audioProcessor(p)
    , djView(p.getTelemetry())
    , intensityKnob("INTENSITY", sm4::theme::cyan, true, "%", sm4::KnobDecoration::None)
    , humanizeKnob("HUMANIZE", sm4::theme::amber, true, "%", sm4::KnobDecoration::HumanizeIcons)
    , cutSharpnessKnob("CUT SHARPNESS", sm4::theme::purple, true, "%", sm4::KnobDecoration::CutCurveIcons)
    , vinylSpeedKnob("VINYL SPEED", sm4::theme::cyan, false, "x", sm4::KnobDecoration::MinusPlus)
    , inertiaKnob("INERTIA", sm4::theme::cyanDim.brighter(0.35f), false, "%", sm4::KnobDecoration::MinusPlus)
    , visualizer(p.getTelemetry(), p.getPhraseBuffer())
{
    setLookAndFeel(&lookAndFeel);

    addAndMakeVisible(topBar);
    addAndMakeVisible(djView);
    addAndMakeVisible(intensityKnob);
    addAndMakeVisible(humanizeKnob);
    addAndMakeVisible(cutSharpnessKnob);
    addAndMakeVisible(styleSelector);
    addAndMakeVisible(crossfaderSlider);
    addAndMakeVisible(vinylSpeedKnob);
    addAndMakeVisible(inertiaKnob);
    addAndMakeVisible(visualizer);

    auto& apvts = audioProcessor.getAPVTS();
    intensityAttach    = std::make_unique<SliderAttachment>(apvts, sm4::params::kIntensity,    intensityKnob.getSlider());
    humanizeAttach     = std::make_unique<SliderAttachment>(apvts, sm4::params::kHumanize,     humanizeKnob.getSlider());
    cutSharpnessAttach = std::make_unique<SliderAttachment>(apvts, sm4::params::kCutSharpness, cutSharpnessKnob.getSlider());
    vinylSpeedAttach   = std::make_unique<SliderAttachment>(apvts, sm4::params::kVinylSpeed,   vinylSpeedKnob.getSlider());
    inertiaAttach      = std::make_unique<SliderAttachment>(apvts, sm4::params::kInertia,      inertiaKnob.getSlider());

    // Wire TopBar callbacks
    topBar.setSelectedPresetIndex(audioProcessor.getCurrentPresetIndex());
    topBar.onPresetChanged = [this](int idx)
    {
        audioProcessor.applyFactoryPreset(idx);
    };
    topBar.onRerollClicked = [this]
    {
        audioProcessor.triggerReroll(true);
    };
    topBar.onFreezeToggled = [this](bool frozen)
    {
        if (auto* param = audioProcessor.getAPVTS().getParameter(sm4::params::kFreeze))
            param->setValueNotifyingHost(frozen ? 1.0f : 0.0f);
    };
    topBar.onToggleSourceMode = [this]
    {
        if (!audioProcessor.isSampleModeActive() && audioProcessor.getLoadedSampleName().isEmpty())
            openSampleChooser();
        else
            audioProcessor.toggleSourceMode();
    };
    topBar.onLoadSampleClicked = [this]
    {
        openSampleChooser();
    };

    // Wire StyleSelector callback
    styleSelector.onStyleChanged = [this](int styleIdx)
    {
        if (auto* param = audioProcessor.getAPVTS().getParameter(sm4::params::kStyle))
            param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(styleIdx)));
        audioProcessor.triggerReroll(true);
    };

    // Wire manual X-Fader override
    crossfaderSlider.onManualFaderChange = [this](float val, bool isManual)
    {
        audioProcessor.setManualFader(val, isManual);
    };

    // Wire drag-and-drop sample loading directly onto turntable
    djView.onSampleFileDropped = [this](const juce::File& file)
    {
        if (audioProcessor.loadSampleFile(file))
            topBar.setSourceMode(true, audioProcessor.getLoadedSampleName());
    };

    setSize(1080, 610);
    setResizable(true, true);
    setResizeLimits(920, 520, 1600, 920);

    // 60 fps lock-free GUI telemetry update timer (~16 ms)
    startTimerHz(60);
}

ScratchMaster4AudioProcessorEditor::~ScratchMaster4AudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void ScratchMaster4AudioProcessorEditor::openSampleChooser()
{
    fileChooser = std::make_unique<juce::FileChooser>(
        "Load Sample for ScratchMaster4",
        juce::File::getSpecialLocation(juce::File::userMusicDirectory),
        "*.wav;*.aif;*.aiff;*.flac");

    const auto flags = juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;
    fileChooser->launchAsync(flags, [this](const juce::FileChooser& chooser)
    {
        const auto file = chooser.getResult();
        if (file.existsAsFile() && audioProcessor.loadSampleFile(file))
            topBar.setSourceMode(true, audioProcessor.getLoadedSampleName());
    });
}

void ScratchMaster4AudioProcessorEditor::timerCallback()
{
    const auto& tel = audioProcessor.getTelemetry();

    djView.updateAnimation();
    visualizer.updateSnapshot();

    const float faderVal = tel.crossfaderValue.load(std::memory_order_relaxed);
    const float rmsVal   = tel.audioRmsLevel.load(std::memory_order_relaxed);
    const float bpm      = tel.currentBpm.load(std::memory_order_relaxed);
    const bool playing   = tel.isHostPlaying.load(std::memory_order_relaxed);
    auto& apvts = audioProcessor.getAPVTS();
    const bool frozen = apvts.getRawParameterValue(sm4::params::kFreeze)->load(std::memory_order_relaxed) > 0.5f;
    const int styleId = std::clamp(
        static_cast<int>(std::round(apvts.getRawParameterValue(sm4::params::kStyle)->load(std::memory_order_relaxed))),
        0, sm4::kNumStyles - 1);

    crossfaderSlider.setLiveFaderValue(faderVal);
    styleSelector.setActivityLevel(rmsVal, faderVal);
    styleSelector.setSelectedStyle(styleId);
    topBar.setBpmAndSync(bpm, playing);
    topBar.setFreezeState(frozen);
    topBar.setSourceMode(audioProcessor.isSampleModeActive(), audioProcessor.getLoadedSampleName());
}

void ScratchMaster4AudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(sm4::theme::bgPanel);

    // Subtle right panel surface gradient matching reference depth
    const auto rightBounds = getLocalBounds().toFloat().withTrimmedTop(56.0f).withTrimmedLeft(static_cast<float>(djView.getWidth()));
    juce::ColourGradient grad(sm4::theme::bgPanel.brighter(0.03f), rightBounds.getX(), rightBounds.getY(),
                              sm4::theme::bgDark, rightBounds.getRight(), rightBounds.getBottom(), false);
    g.setGradientFill(grad);
    g.fillRect(rightBounds);
}

void ScratchMaster4AudioProcessorEditor::resized()
{
    const int w = getWidth();
    const int h = getHeight();
    const int topH = 56;

    topBar.setBounds(0, 0, w, topH);

    // Left panel: DJ cartoon illustration (~47% width)
    const int leftW = static_cast<int>(static_cast<float>(w) * 0.47f);
    djView.setBounds(0, topH, leftW, h - topH);

    // Right panel: structured 3-row control dashboard
    const int padX = 22;
    const int rx = leftW + padX;
    const int rw = w - leftW - padX * 2;
    const int contentTop = topH + 14;
    const int contentH = h - contentTop - 16;

    // Row 1: 3 large glowing hero knobs (~34% height)
    const int row1H = static_cast<int>(static_cast<float>(contentH) * 0.34f);
    const int knobW = rw / 3;
    intensityKnob.setBounds(rx, contentTop, knobW, row1H);
    humanizeKnob.setBounds(rx + knobW, contentTop, knobW, row1H);
    cutSharpnessKnob.setBounds(rx + knobW * 2, contentTop, rw - knobW * 2, row1H);

    // Row 2: Style selector (~19% height)
    const int row2Y = contentTop + row1H + 10;
    const int row2H = static_cast<int>(static_cast<float>(contentH) * 0.19f);
    styleSelector.setBounds(rx, row2Y, rw, row2H);

    // Row 3: Left secondary controls (X-Fader + 2 mini knobs) | Right real-time visualizer
    const int row3Y = row2Y + row2H + 16;
    const int row3H = contentH - (row3Y - contentTop);
    const int colLeftW = static_cast<int>(static_cast<float>(rw) * 0.40f);

    crossfaderSlider.setBounds(rx, row3Y, colLeftW, 66);

    const int miniY = row3Y + 86;
    const int miniH = juce::jmax(86, row3H - 92);
    const int miniW = colLeftW / 2;
    vinylSpeedKnob.setBounds(rx, miniY, miniW - 4, miniH);
    inertiaKnob.setBounds(rx + miniW + 4, miniY, miniW - 4, miniH);

    const int visX = rx + colLeftW + 18;
    const int visW = rw - colLeftW - 18;
    visualizer.setBounds(visX, row3Y + 4, visW, row3H - 6);
}
