#include "MainComponent.h"

//==============================================================================
// Vintage colour constants (matches PluginEditor)
namespace McVc
{
    static const auto bg          = juce::Colour(0xff28231e);
    static const auto panel       = juce::Colour(0xff332d27);
    static const auto border      = juce::Colour(0xff524a40);
    static const auto cream       = juce::Colour(0xffe0d8ce);
    static const auto amber       = juce::Colour(0xffb89060);
    static const auto sage        = juce::Colour(0xff80a070);
    static const auto mauve       = juce::Colour(0xffa07080);
    static const auto steel       = juce::Colour(0xff7090a0);
    static const auto teal        = juce::Colour(0xff68b0a0);
    static const auto lfoAccent   = juce::Colour(0xff8898a0);
}

//==============================================================================
MainComponent::MainComponent()
{
    solvLookAndFeel = std::make_unique<SolvLookAndFeel>();
    juce::LookAndFeel::setDefaultLookAndFeel(solvLookAndFeel.get());

    setupGUI();
    setupAudio();
    updateParameters();
    setSize(800, 620);  // triggers resized() after all widgets exist
    startTimer(50);
}

MainComponent::~MainComponent()
{
    juce::LookAndFeel::setDefaultLookAndFeel(nullptr);
    shutdownAudio();
}

//==============================================================================
void MainComponent::setupAudio()
{
    juce::OwnedArray<juce::AudioIODeviceType> types;
    deviceManager.createAudioDeviceTypes(types);

    availableDeviceNames.clear();
    availableDeviceTypes.clear();
    audioDeviceSelector->clear();
    int itemId = 1;

    for (auto* type : types)
    {
        type->scanForDevices();
        auto outputNames = type->getDeviceNames(false);
        for (auto& name : outputNames)
        {
            juce::String displayName = type->getTypeName() + ": " + name;
            audioDeviceSelector->addItem(displayName, itemId++);
            availableDeviceNames.add(name);
            availableDeviceTypes.add(type->getTypeName());
        }
    }

    juce::String error;
    bool initialized = false;
    int selectedIndex = -1;

    for (int i = 0; i < availableDeviceTypes.size(); ++i)
    {
        if (availableDeviceTypes[i].containsIgnoreCase("pulse"))
        {
            deviceManager.setCurrentAudioDeviceType(availableDeviceTypes[i], true);
            juce::AudioDeviceManager::AudioDeviceSetup setup;
            setup.outputDeviceName = availableDeviceNames[i];
            setup.inputDeviceName = "";
            setup.sampleRate = 44100;
            setup.bufferSize = 512;
            setup.inputChannels = 0;
            setup.outputChannels.setBit(0);
            setup.outputChannels.setBit(1);
            setup.useDefaultInputChannels = false;
            setup.useDefaultOutputChannels = false;
            error = deviceManager.setAudioDeviceSetup(setup, true);
            if (error.isEmpty()) { initialized = true; selectedIndex = i; break; }
        }
    }

    if (!initialized)
        error = deviceManager.initialiseWithDefaultDevices(0, 2);

    if (error.isNotEmpty())
    {
        juce::AlertWindow::showMessageBoxAsync(juce::AlertWindow::WarningIcon,
            "Audio Device Error", "Failed to initialize audio device: " + error, "OK");
        return;
    }

    if (selectedIndex >= 0)
        audioDeviceSelector->setSelectedId(selectedIndex + 1, juce::dontSendNotification);

    deviceManager.addAudioCallback(this);

    if (deviceManager.getCurrentAudioDevice() != nullptr)
        updateAudioStatus();
    else
        juce::AlertWindow::showMessageBoxAsync(juce::AlertWindow::WarningIcon,
            "No Audio Device", "No audio device could be opened.", "OK");
}

void MainComponent::shutdownAudio()
{
    deviceManager.removeAudioCallback(this);
    deviceManager.closeAudioDevice();
}

void MainComponent::audioDeviceAboutToStart(juce::AudioIODevice* device)
{
    if (device != nullptr)
    {
        juce::dsp::ProcessSpec spec;
        spec.sampleRate = device->getCurrentSampleRate();
        spec.maximumBlockSize = static_cast<juce::uint32>(device->getCurrentBufferSizeSamples());
        spec.numChannels = 2;
        synthEngine.prepare(spec);
        keyboardState.reset();
        audioBuffer.setSize(2, static_cast<int>(spec.maximumBlockSize));
        updateAudioStatus();
        updateParameters();
    }
}

void MainComponent::audioDeviceStopped()
{
    synthEngine.reset();
}

void MainComponent::audioDeviceIOCallbackWithContext(const float* const*,
                                                    int,
                                                    float* const* outputChannelData,
                                                    int numOutputChannels,
                                                    int numSamples,
                                                    const juce::AudioIODeviceCallbackContext&)
{
    for (int ch = 0; ch < numOutputChannels; ++ch)
        juce::FloatVectorOperations::clear(outputChannelData[ch], numSamples);

    audioBuffer.setSize(numOutputChannels, numSamples, false, false, true);
    audioBuffer.clear();

    juce::MidiBuffer midiMessages;
    keyboardState.processNextMidiBuffer(midiMessages, 0, numSamples, true);
    synthEngine.processBlock(audioBuffer, midiMessages);

    float maxLeft = 0.0f, maxRight = 0.0f;
    if (audioBuffer.getNumChannels() >= 2)
    {
        maxLeft  = audioBuffer.getMagnitude(0, 0, numSamples);
        maxRight = audioBuffer.getMagnitude(1, 0, numSamples);
    }
    else if (audioBuffer.getNumChannels() == 1)
        maxLeft = maxRight = audioBuffer.getMagnitude(0, 0, numSamples);

    leftLevel.store(maxLeft, std::memory_order_relaxed);
    rightLevel.store(maxRight, std::memory_order_relaxed);

    for (int ch = 0; ch < numOutputChannels; ++ch)
        if (audioBuffer.getNumChannels() > ch)
            juce::FloatVectorOperations::copy(outputChannelData[ch],
                                              audioBuffer.getReadPointer(ch), numSamples);
}

//==============================================================================
void MainComponent::showIRMenu()
{
    juce::PopupMenu menu;
    irFileMap.clear();

    juce::File assetsDir = juce::File::getCurrentWorkingDirectory().getChildFile("Assets").getChildFile("ir");
    if (!assetsDir.exists())
        assetsDir = juce::File::getSpecialLocation(juce::File::currentExecutableFile)
                        .getParentDirectory().getChildFile("../../Assets/ir");

    if (assetsDir.exists() && assetsDir.isDirectory())
    {
        juce::Array<juce::File> irFiles;
        assetsDir.findChildFiles(irFiles, juce::File::findFiles, true, "*.wav");
        if (irFiles.size() > 0)
        {
            menu.addSectionHeader("Preset Impulse Responses");
            menu.addSeparator();
            juce::StringArray addedDirs;
            int itemId = 1;
            for (const auto& file : irFiles)
            {
                juce::String parentDirName = file.getParentDirectory().getFileName();
                if (!addedDirs.contains(parentDirName))
                {
                    addedDirs.add(parentDirName);
                    juce::PopupMenu subMenu;
                    for (const auto& subFile : irFiles)
                    {
                        if (subFile.getParentDirectory() == file.getParentDirectory())
                        {
                            irFileMap[itemId] = subFile;
                            subMenu.addItem(itemId++, subFile.getFileNameWithoutExtension());
                        }
                    }
                    menu.addSubMenu(parentDirName, subMenu);
                }
            }
            menu.addSeparator();
        }
    }

    const int browseId = 10000;
    menu.addItem(browseId, "Browse for IR file...");

    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(loadIRButton.get()),
                      [this, browseId](int result)
    {
        if (result == browseId)
            browseForImpulseResponse();
        else if (result > 0 && irFileMap.count(result) > 0)
            loadImpulseResponse(irFileMap[result]);
    });
}

void MainComponent::browseForImpulseResponse()
{
    fileChooser = std::make_unique<juce::FileChooser>("Select Impulse Response",
                                                       juce::File::getSpecialLocation(juce::File::userHomeDirectory),
                                                       "*.wav;*.aif;*.aiff;*.flac");
    fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                             [this](const juce::FileChooser& chooser)
    {
        auto file = chooser.getResult();
        if (file.existsAsFile())
            loadImpulseResponse(file);
    });
}

void MainComponent::loadImpulseResponse(const juce::File& file)
{
    if (!file.existsAsFile()) return;
    auto* device = deviceManager.getCurrentAudioDevice();
    if (device != nullptr)
    {
        double sampleRate = device->getCurrentSampleRate();
        synthEngine.loadImpulseResponse(file, sampleRate);
        synthEngine.setReverbEnabled(true);
        if (loadIRButton)
        {
            juce::String fileName = file.getFileNameWithoutExtension();
            if (fileName.length() > 20) fileName = fileName.substring(0, 17) + "...";
            loadIRButton->setButtonText(fileName);
        }
        if (reverbEnableButton)
            reverbEnableButton->setToggleState(true, juce::dontSendNotification);
    }
}

//==============================================================================
void MainComponent::paint(juce::Graphics& g)
{
    g.fillAll(McVc::bg);

    auto area  = getLocalBounds();
    int  tw    = area.getWidth();
    int  th    = area.getHeight();
    int  gap   = 4;
    auto topH  = juce::jmax(30, th / 10);
    float curY = static_cast<float>(topH);

    auto drawPanel = [&](float x, float y, float w, float h)
    {
        g.setColour(McVc::panel);
        g.fillRoundedRectangle(x, y, w, h, 8.0f);
        g.setColour(McVc::border);
        g.drawRoundedRectangle(x, y, w, h, 8.0f, 1.0f);
    };

    // Operators (28%)
    float opsH = th * 0.28f;
    curY += opsH;
    curY += gap;

    // Envelope & Delay (22%)
    float edH   = th * 0.22f;
    float pairW = ((float)tw - 3.0f * gap) * 0.5f;
    drawPanel((float)gap, curY, pairW, edH);
    drawPanel((float)gap + pairW + (float)gap, curY, pairW, edH);
    curY += edH;
    curY += (float)gap;

    // Filter, Reverb, LFO (20%) — consistent gap between every panel
    float frH   = th * 0.20f;
    float avail = (float)(tw - 4 * gap);   // outer margins (x2) + 2 inter-panel gaps
    int filtW_p = juce::jmax(60, (int)(avail / 7.0f));
    int lfoW_p  = (int)(avail / 3.0f);
    int revW_p  = (int)avail - filtW_p - lfoW_p;
    drawPanel((float)gap,                                       curY, (float)filtW_p, frH);
    drawPanel((float)gap + filtW_p + gap,                       curY, (float)revW_p,  frH);
    drawPanel((float)gap + filtW_p + gap + revW_p + gap,        curY, (float)lfoW_p,  frH);
    curY += frH;
    curY += gap;

    // Keyboard
    float kbH = th - curY;
    if (kbH > 20)
        drawPanel(4.0f, curY, static_cast<float>(tw - 8), kbH);
}

void MainComponent::resized()
{
    auto area = getLocalBounds();
    int  tw   = area.getWidth();
    int  th   = area.getHeight();
    int  gap  = 4;

    // Title and status bar (10%)
    auto topArea = area.removeFromTop(juce::jmax(30, th / 10)).reduced(5);

    if (audioDeviceLabel && audioDeviceSelector)
    {
        auto deviceArea = topArea.removeFromLeft(juce::jmin(350, tw / 3));
        audioDeviceLabel->setBounds(deviceArea.removeFromLeft(90));
        audioDeviceSelector->setBounds(deviceArea.reduced(2));
    }

    if (levelMeter)
        levelMeter->setBounds(topArea.removeFromRight(juce::jmin(100, tw / 8)));
    if (bpmSlider)
        bpmSlider->setBounds(topArea.removeFromRight(juce::jmin(90, topArea.getWidth() / 5)).reduced(2));
    if (loadPresetButton)
        loadPresetButton->setBounds(topArea.removeFromRight(50).reduced(2));
    if (savePresetButton)
        savePresetButton->setBounds(topArea.removeFromRight(50).reduced(2));
    if (audioStatusLabel)
        audioStatusLabel->setBounds(topArea.removeFromRight(juce::jmin(250, topArea.getWidth() / 2)));
    if (titleLabel)
        titleLabel->setBounds(topArea);

    // Oscillators (28%) - 2 osc panels + unison panel
    auto opArea = area.removeFromTop(static_cast<int>(th * 0.28f)).reduced(4);
    int oscW = opArea.getWidth() * 2 / 5;
    int uniW = opArea.getWidth() - 2 * oscW;
    for (size_t i = 0; i < 2; ++i)
        if (oscPanels[i])
            oscPanels[i]->setBounds(opArea.removeFromLeft(oscW));
    if (unisonPanel)
        unisonPanel->setBounds(opArea);

    area.removeFromTop(gap);

    // Envelope & Delay (22%)
    auto envDelayArea = area.removeFromTop(static_cast<int>(th * 0.22f)).reduced(gap);
    int halfW = (envDelayArea.getWidth() - gap) / 2;

    // Envelope
    {
        auto envArea = envDelayArea.removeFromLeft(halfW).reduced(2, 0);
        if (envLabel) envLabel->setBounds(envArea.removeFromTop(juce::jmax(15, envArea.getHeight() / 8)));
        if (adsrDisplay) adsrDisplay->setBounds(envArea.removeFromTop(juce::jmax(36, envArea.getHeight() / 2)).reduced(5, 3));

        {
            auto syncRow = envArea.removeFromBottom(22);
            if (envSyncButton)        envSyncButton->setBounds(syncRow.removeFromLeft(46).reduced(2));
            if (attackNoteLengthBox)  attackNoteLengthBox->setBounds(syncRow.removeFromLeft(syncRow.getWidth() / 3).reduced(1));
            if (decayNoteLengthBox)   decayNoteLengthBox->setBounds(syncRow.removeFromLeft(syncRow.getWidth() / 2).reduced(1));
            if (releaseNoteLengthBox) releaseNoteLengthBox->setBounds(syncRow.reduced(1));
        }

        int slH = juce::jmax(10, envArea.getHeight() / 5);
        envArea.removeFromTop(2);
        if (attackSlider)  attackSlider->setBounds(envArea.removeFromTop(slH).reduced(3, 0));
        if (decaySlider)   decaySlider->setBounds(envArea.removeFromTop(slH).reduced(3, 0));
        if (sustainSlider) sustainSlider->setBounds(envArea.removeFromTop(slH).reduced(3, 0));
        if (releaseSlider) releaseSlider->setBounds(envArea.removeFromTop(slH).reduced(3, 0));
    }

    // Delay
    {
        envDelayArea.removeFromLeft(gap);
        auto delayArea = envDelayArea.reduced(2, 0);
        if (delayLabel) delayLabel->setBounds(delayArea.removeFromTop(juce::jmax(15, delayArea.getHeight() / 8)));

        {
            auto powerRow = delayArea.removeFromTop(30).reduced(4, 2);
            if (delayEnableButton) delayEnableButton->setBounds(powerRow.removeFromLeft(30).withSizeKeepingCentre(28, 28));
        }

        {
            auto syncRow = delayArea.removeFromBottom(24).reduced(6, 0);
            if (delaySyncButton)    delaySyncButton->setBounds(syncRow.removeFromLeft(46).reduced(2));
            if (delayNoteLengthBox) delayNoteLengthBox->setBounds(syncRow.removeFromLeft(70).reduced(1));
        }

        int dkW = delayArea.getWidth() / 5;
        if (delayTimeSlider)     delayTimeSlider->setBounds(delayArea.removeFromLeft(dkW).withSizeKeepingCentre(48, 68));
        if (delayFeedbackSlider) delayFeedbackSlider->setBounds(delayArea.removeFromLeft(dkW).withSizeKeepingCentre(48, 68));
        if (delayMixSlider)      delayMixSlider->setBounds(delayArea.removeFromLeft(dkW).withSizeKeepingCentre(48, 68));
        if (delayModDepthSlider) delayModDepthSlider->setBounds(delayArea.removeFromLeft(dkW).withSizeKeepingCentre(48, 68));
        if (delayModRateSlider)  delayModRateSlider->setBounds(delayArea.withSizeKeepingCentre(48, 68));
    }

    area.removeFromTop(gap);

    // Filter, Reverb, LFO (20%)
    auto frlArea = area.removeFromTop(static_cast<int>(th * 0.20f)).reduced(gap);
    int frlAvail = frlArea.getWidth() - 2 * gap;   // subtract 2 inter-panel gaps
    int filterW  = juce::jmax(60, frlAvail / 7);
    int lfoW     = frlAvail / 3;
    int reverbW  = frlAvail - filterW - lfoW;

    // Filter (narrow vertical)
    {
        auto fArea = frlArea.removeFromLeft(filterW).reduced(2, 0);
        auto fFull = fArea; // full panel rect for absolute positioning
        if (filterLabel) filterLabel->setBounds(fArea.removeFromTop(juce::jmax(12, fArea.getHeight() / 8)));
        {
            auto powerRow = fArea.removeFromTop(30).reduced(4, 2);
            if (filterEnableButton) filterEnableButton->setBounds(powerRow.removeFromLeft(30).withSizeKeepingCentre(28, 28));
        }
        // Resonance at ~1/3 of panel height, Cutoff at ~2/3 (with extra height for value label)
        int panCX = fFull.getCentreX();
        int panY  = fFull.getY();
        int panH  = fFull.getHeight();
        if (filterResSlider)    filterResSlider->setBounds(
            juce::Rectangle<int>(44, 50).withCentre({panCX, panY + panH / 3}));
        if (filterCutoffSlider) filterCutoffSlider->setBounds(
            juce::Rectangle<int>(44, 62).withCentre({panCX, panY + (panH * 2) / 3}));
    }
    frlArea.removeFromLeft(gap);

    // Reverb (wider, 5 knobs)
    {
        auto rArea = frlArea.removeFromLeft(reverbW).reduced(2, 0);
        if (reverbLabel) reverbLabel->setBounds(rArea.removeFromTop(juce::jmax(12, rArea.getHeight() / 8)));
        {
            auto topRow = rArea.removeFromTop(30).reduced(4, 2);
            if (reverbEnableButton) reverbEnableButton->setBounds(topRow.removeFromLeft(30).withSizeKeepingCentre(28, 28));
            if (loadIRButton) loadIRButton->setBounds(topRow.removeFromRight(juce::jmin(70, topRow.getWidth())).reduced(2));
        }
        int rkW = rArea.getWidth() / 5;
        if (reverbMixSlider)       reverbMixSlider->setBounds(rArea.removeFromLeft(rkW).withSizeKeepingCentre(48, 68));
        if (reverbRoomSizeSlider)  reverbRoomSizeSlider->setBounds(rArea.removeFromLeft(rkW).withSizeKeepingCentre(48, 68));
        if (reverbDampingSlider)   reverbDampingSlider->setBounds(rArea.removeFromLeft(rkW).withSizeKeepingCentre(48, 68));
        if (reverbEarlyReflSlider) reverbEarlyReflSlider->setBounds(rArea.removeFromLeft(rkW).withSizeKeepingCentre(48, 68));
        if (reverbDecayTimeSlider) reverbDecayTimeSlider->setBounds(rArea.withSizeKeepingCentre(48, 68));
    }
    frlArea.removeFromLeft(gap);

    // LFO
    {
        auto lArea = frlArea.reduced(2, 0);
        if (lfoLabel) lfoLabel->setBounds(lArea.removeFromTop(juce::jmax(12, lArea.getHeight() / 8)));
        {
            // Power button + combos share the top row
            auto topRow = lArea.removeFromTop(30).reduced(4, 2);
            if (lfoEnableButton) lfoEnableButton->setBounds(topRow.removeFromLeft(30).withSizeKeepingCentre(28, 28));
            topRow.removeFromLeft(4); // gap
            // Combos occupy 75% of remaining row width (~25% narrower than full)
            auto comboRow = topRow.removeFromLeft(static_cast<int>(topRow.getWidth() * 0.75f));
            if (lfoShapeBox)  lfoShapeBox->setBounds(comboRow.removeFromLeft(comboRow.getWidth() / 2).reduced(2, 1));
            if (lfoTargetBox) lfoTargetBox->setBounds(comboRow.reduced(2, 1));
        }
        {
            auto syncRow = lArea.removeFromBottom(24).reduced(6, 0);
            if (lfoSyncButton)    lfoSyncButton->setBounds(syncRow.removeFromLeft(46).reduced(2));
            if (lfoNoteLengthBox) lfoNoteLengthBox->setBounds(syncRow.removeFromLeft(70).reduced(1));
        }
        int kW = lArea.getWidth() / 2;
        if (lfoRateSlider)  lfoRateSlider->setBounds(lArea.removeFromLeft(kW).withSizeKeepingCentre(48, 68));
        if (lfoDepthSlider) lfoDepthSlider->setBounds(lArea.withSizeKeepingCentre(48, 68));
    }

    area.removeFromTop(gap);

    // Keyboard
    if (softKeyboard) softKeyboard->setBounds(area.reduced(8));
}

void MainComponent::timerCallback()
{
    // Update BPM from slider (standalone — manual control)
    if (bpmSlider)
        currentBPM = static_cast<float>(bpmSlider->getValue());

    // Tick LFO
    lfo.setBPM(currentBPM);
    float lfoVal = lfo.tick(0.05f);
    if (lfo.isEnabled() && lfo.getTarget() != LFOTarget::None)
    {
        auto applyLFO = [&](juce::Slider* s)
        {
            if (s)
            {
                // Modulate around the stored base position in proportional space.
                // lfoVal is in [0.5 - 0.5*depth, 0.5 + 0.5*depth]; subtracting 0.5
                // yields a bipolar offset already scaled by depth.
                float bipolar = lfoVal - 0.5f;
                float newNorm = juce::jlimit(0.0f, 1.0f, lfoBaseNorm + bipolar);
                s->setValue(s->proportionOfLengthToValue(static_cast<double>(newNorm)),
                            juce::dontSendNotification);
            }
        };

        switch (lfo.getTarget())
        {
            case LFOTarget::OscAMorph:       applyLFO(&oscPanels[0]->getMorphSlider()); break;
            case LFOTarget::OscALevel:       applyLFO(&oscPanels[0]->getLevelSlider()); break;
            case LFOTarget::OscARatio:       applyLFO(&oscPanels[0]->getRatioSlider()); break;
            case LFOTarget::OscBMorph:       applyLFO(&oscPanels[1]->getMorphSlider()); break;
            case LFOTarget::OscBLevel:       applyLFO(&oscPanels[1]->getLevelSlider()); break;
            case LFOTarget::OscBRatio:       applyLFO(&oscPanels[1]->getRatioSlider()); break;
            case LFOTarget::FilterCutoff:    applyLFO(filterCutoffSlider.get()); break;
            case LFOTarget::FilterResonance: applyLFO(filterResSlider.get()); break;
            case LFOTarget::DelayTime:       applyLFO(delayTimeSlider.get()); break;
            case LFOTarget::DelayFeedback:   applyLFO(delayFeedbackSlider.get()); break;
            case LFOTarget::DelayMix:        applyLFO(delayMixSlider.get()); break;
            case LFOTarget::ReverbMix:       applyLFO(reverbMixSlider.get()); break;
            case LFOTarget::None:
            case LFOTarget::NumTargets:
            default: break;
        }
    }

    // Sync visibility
    bool envSync = envSyncButton && envSyncButton->getToggleState();
    if (attackNoteLengthBox)  attackNoteLengthBox->setVisible(envSync);
    if (decayNoteLengthBox)   decayNoteLengthBox->setVisible(envSync);
    if (releaseNoteLengthBox) releaseNoteLengthBox->setVisible(envSync);

    bool dlSync = delaySyncButton && delaySyncButton->getToggleState();
    if (delayNoteLengthBox) delayNoteLengthBox->setVisible(dlSync);

    bool lSync = lfoSyncButton && lfoSyncButton->getToggleState();
    if (lfoNoteLengthBox) lfoNoteLengthBox->setVisible(lSync);

    updateParameters();

    if (levelMeter)
        levelMeter->setLevels(leftLevel.load(std::memory_order_relaxed),
                             rightLevel.load(std::memory_order_relaxed));
}

//==============================================================================
void MainComponent::setupGUI()
{
    auto creamText = McVc::cream;

    // Title
    titleLabel = std::make_unique<juce::Label>("title", juce::CharPointer_UTF8("S\xc3\x98LV \xe2\x80\x94 Wavetable"));
    titleLabel->setFont(juce::Font(juce::FontOptions().withHeight(28.0f).withStyle("Bold")));
    titleLabel->setColour(juce::Label::textColourId, creamText);
    titleLabel->setColour(juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    titleLabel->setJustificationType(juce::Justification::centred);
    addAndMakeVisible(*titleLabel);

    // Audio status
    audioStatusLabel = std::make_unique<juce::Label>("audioStatus", "Audio: Initializing...");
    audioStatusLabel->setFont(juce::Font(juce::FontOptions().withHeight(12.0f)));
    audioStatusLabel->setColour(juce::Label::textColourId, juce::Colour(0xffb0a060));
    audioStatusLabel->setColour(juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    audioStatusLabel->setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(*audioStatusLabel);

    // Audio device selector
    audioDeviceLabel = std::make_unique<juce::Label>("", "Audio Device:");
    audioDeviceLabel->setFont(juce::Font(juce::FontOptions().withHeight(12.0f)));
    audioDeviceLabel->setColour(juce::Label::textColourId, creamText);
    audioDeviceLabel->setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(*audioDeviceLabel);

    audioDeviceSelector = std::make_unique<juce::ComboBox>("audioDevice");
    audioDeviceSelector->setTextWhenNothingSelected("Select audio device...");
    audioDeviceSelector->onChange = [this]() { audioDeviceChanged(); };
    addAndMakeVisible(*audioDeviceSelector);

    // BPM slider
    bpmSlider = std::make_unique<juce::Slider>(juce::Slider::LinearHorizontal, juce::Slider::TextBoxLeft);
    bpmSlider->setRange(20.0, 300.0, 0.1);
    bpmSlider->setValue(120.0);
    bpmSlider->setTextValueSuffix(" BPM");
    bpmSlider->setColour(juce::Slider::thumbColourId, McVc::teal);
    bpmSlider->setColour(juce::Slider::trackColourId, McVc::teal);
    addAndMakeVisible(*bpmSlider);

    // Preset buttons
    savePresetButton = std::make_unique<juce::TextButton>("Save");
    savePresetButton->onClick = [this] { savePreset(); };
    addAndMakeVisible(*savePresetButton);

    loadPresetButton = std::make_unique<juce::TextButton>("Load");
    loadPresetButton->onClick = [this] { loadPreset(); };
    addAndMakeVisible(*loadPresetButton);

    // Level meter
    levelMeter = std::make_unique<LevelMeter>();
    addAndMakeVisible(*levelMeter);

    // Wavetable oscillator panels (2 oscillators + unison)
    for (int i = 0; i < 2; ++i)
    {
        oscPanels[static_cast<size_t>(i)] = std::make_unique<WavetablePanel>(i + 1);
        addAndMakeVisible(*oscPanels[static_cast<size_t>(i)]);
    }
    unisonPanel = std::make_unique<UnisonPanel>();
    addAndMakeVisible(*unisonPanel);

    // ── Envelope controls ──
    envLabel = std::make_unique<juce::Label>("", "ENVELOPE");
    envLabel->setFont(juce::Font(juce::FontOptions().withHeight(18.0f).withStyle("Bold")));
    envLabel->setColour(juce::Label::textColourId, McVc::amber);
    envLabel->setColour(juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    envLabel->setJustificationType(juce::Justification::centred);
    addAndMakeVisible(*envLabel);

    auto setupLinearSlider = [this](std::unique_ptr<juce::Slider>& slider, double min, double max,
                                     double step, double val, const juce::String& suffix,
                                     const juce::String& name, juce::Colour colour)
    {
        slider = std::make_unique<juce::Slider>(juce::Slider::LinearHorizontal, juce::Slider::TextBoxLeft);
        slider->setRange(min, max, step);
        slider->setValue(val);
        if (suffix.isNotEmpty()) slider->setTextValueSuffix(suffix);
        slider->setName(name);
        slider->setColour(juce::Slider::thumbColourId, colour);
        slider->setColour(juce::Slider::trackColourId, colour);
        addAndMakeVisible(*slider);
    };

    setupLinearSlider(attackSlider,  0.001, 2.0, 0.001, 0.01, " s", "Attack",  McVc::amber);
    setupLinearSlider(decaySlider,   0.001, 2.0, 0.001, 0.1,  " s", "Decay",   McVc::amber);
    setupLinearSlider(sustainSlider, 0.0,   1.0, 0.01,  0.8,  "",   "Sustain", McVc::amber);
    setupLinearSlider(releaseSlider, 0.001, 5.0, 0.001, 0.5,  " s", "Release", McVc::amber);

    // ADSR display
    adsrDisplay = std::make_unique<ADSRDisplay>();
    adsrDisplay->setADSRParameters(
        static_cast<float>(attackSlider->getValue()),
        static_cast<float>(decaySlider->getValue()),
        static_cast<float>(sustainSlider->getValue()),
        static_cast<float>(releaseSlider->getValue()));
    addAndMakeVisible(*adsrDisplay);

    // Envelope sync
    envSyncButton = std::make_unique<juce::ToggleButton>("");
    envSyncButton->setColour(juce::ToggleButton::tickColourId, McVc::amber);
    envSyncButton->setTooltip("Sync A/D/R to BPM");
    addAndMakeVisible(*envSyncButton);

    auto makeNoteLengthBox = [this](std::unique_ptr<juce::ComboBox>& box)
    {
        box = std::make_unique<juce::ComboBox>();
        populateNoteLengthBox(*box);
        box->setVisible(false);
        addAndMakeVisible(*box);
    };
    makeNoteLengthBox(attackNoteLengthBox);
    makeNoteLengthBox(decayNoteLengthBox);
    makeNoteLengthBox(releaseNoteLengthBox);

    // ── Filter controls ──
    filterLabel = std::make_unique<juce::Label>("", "FILTER");
    filterLabel->setFont(juce::Font(juce::FontOptions().withHeight(18.0f).withStyle("Bold")));
    filterLabel->setColour(juce::Label::textColourId, McVc::sage);
    filterLabel->setColour(juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    filterLabel->setJustificationType(juce::Justification::centred);
    addAndMakeVisible(*filterLabel);

    auto setupRotarySlider = [this](std::unique_ptr<juce::Slider>& slider, double min, double max,
                                     double step, double val, const juce::String& suffix,
                                     const juce::String& name, juce::Colour colour)
    {
        slider = std::make_unique<juce::Slider>(juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow);
        slider->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 44, 12);
        slider->setRange(min, max, step);
        slider->setValue(val);
        if (suffix.isNotEmpty()) slider->setTextValueSuffix(suffix);
        slider->setName(name);
        slider->setColour(juce::Slider::thumbColourId, colour);
        slider->setColour(juce::Slider::rotarySliderFillColourId, colour);
        slider->setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colours::darkgrey);
        addAndMakeVisible(*slider);
    };

    setupRotarySlider(filterCutoffSlider, 100.0, 10000.0, 1.0, 2000.0, " Hz", "Cutoff", McVc::sage);
    filterCutoffSlider->setSkewFactorFromMidPoint(1000.0);
    setupRotarySlider(filterResSlider, 0.1, 10.0, 0.1, 0.7, "", "Resonance", McVc::sage);

    filterEnableButton = std::make_unique<juce::ToggleButton>("");
    filterEnableButton->setName("power");
    filterEnableButton->setToggleState(true, juce::dontSendNotification);
    filterEnableButton->setColour(juce::ToggleButton::tickColourId, McVc::teal);
    addAndMakeVisible(*filterEnableButton);

    // ── Delay controls ──
    delayLabel = std::make_unique<juce::Label>("", "ANALOG DELAY");
    delayLabel->setFont(juce::Font(juce::FontOptions().withHeight(18.0f).withStyle("Bold")));
    delayLabel->setColour(juce::Label::textColourId, McVc::mauve);
    delayLabel->setColour(juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    delayLabel->setJustificationType(juce::Justification::centred);
    addAndMakeVisible(*delayLabel);

    setupRotarySlider(delayTimeSlider,     10.0, 2000.0, 1.0,   250.0, " ms", "Time",      McVc::mauve);
    setupRotarySlider(delayFeedbackSlider, 0.0,  0.95,   0.01,  0.5,   "",    "Feedback",  McVc::mauve);
    setupRotarySlider(delayMixSlider,      0.0,  1.0,    0.01,  0.3,   "",    "Mix",       McVc::mauve);
    setupRotarySlider(delayModDepthSlider, 0.0,  0.1,    0.001, 0.02,  "",    "Mod Depth", McVc::mauve);
    setupRotarySlider(delayModRateSlider,  0.1,  10.0,   0.1,   0.5,   " Hz", "Mod Rate",  McVc::mauve);

    delayEnableButton = std::make_unique<juce::ToggleButton>("");
    delayEnableButton->setName("power");
    delayEnableButton->setToggleState(false, juce::dontSendNotification);
    delayEnableButton->setColour(juce::ToggleButton::tickColourId, McVc::teal);
    addAndMakeVisible(*delayEnableButton);

    delaySyncButton = std::make_unique<juce::ToggleButton>("");
    delaySyncButton->setColour(juce::ToggleButton::tickColourId, McVc::mauve);
    delaySyncButton->setTooltip("Sync delay time to BPM");
    addAndMakeVisible(*delaySyncButton);

    delayNoteLengthBox = std::make_unique<juce::ComboBox>();
    populateNoteLengthBox(*delayNoteLengthBox);
    delayNoteLengthBox->setVisible(false);
    delayNoteLengthBox->onChange = [this]
    {
        int idx = delayNoteLengthBox->getSelectedId() - 1;
        if (idx >= 0 && delayTimeSlider)
        {
            float ms = noteLengthToMs(static_cast<NoteLength>(idx), currentBPM);
            delayTimeSlider->setValue(ms, juce::sendNotification);
        }
    };
    addAndMakeVisible(*delayNoteLengthBox);

    // ── Reverb controls ──
    reverbLabel = std::make_unique<juce::Label>("", "CONVOLUTION REVERB");
    reverbLabel->setFont(juce::Font(juce::FontOptions().withHeight(18.0f).withStyle("Bold")));
    reverbLabel->setColour(juce::Label::textColourId, McVc::steel);
    reverbLabel->setColour(juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    reverbLabel->setJustificationType(juce::Justification::centred);
    addAndMakeVisible(*reverbLabel);

    setupRotarySlider(reverbMixSlider,        0.0, 1.0, 0.01, 0.3,  "",   "Reverb Mix",    McVc::steel);
    setupRotarySlider(reverbRoomSizeSlider,    0.0, 1.0, 0.01, 0.5,  "",   "Room Size",     McVc::steel);
    setupRotarySlider(reverbDampingSlider,     0.0, 1.0, 0.01, 0.5,  "",   "Damping",       McVc::steel);
    setupRotarySlider(reverbEarlyReflSlider,   0.0, 1.0, 0.01, 0.5,  "",   "Early Refl",  McVc::steel);
    setupRotarySlider(reverbDecayTimeSlider,   0.5, 8.0, 0.01, 1.5,  " s", "Decay Time",    McVc::steel);

    reverbEnableButton = std::make_unique<juce::ToggleButton>("");
    reverbEnableButton->setName("power");
    reverbEnableButton->setToggleState(false, juce::dontSendNotification);
    reverbEnableButton->setColour(juce::ToggleButton::tickColourId, McVc::teal);
    addAndMakeVisible(*reverbEnableButton);

    loadIRButton = std::make_unique<juce::TextButton>("Load IR...");
    loadIRButton->onClick = [this] { showIRMenu(); };
    addAndMakeVisible(*loadIRButton);

    // ── LFO controls ──
    lfoLabel = std::make_unique<juce::Label>("", "LFO");
    lfoLabel->setFont(juce::Font(juce::FontOptions().withHeight(18.0f).withStyle("Bold")));
    lfoLabel->setColour(juce::Label::textColourId, McVc::lfoAccent);
    lfoLabel->setColour(juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    lfoLabel->setJustificationType(juce::Justification::centred);
    addAndMakeVisible(*lfoLabel);

    lfoEnableButton = std::make_unique<juce::ToggleButton>("");
    lfoEnableButton->setName("power");
    lfoEnableButton->setColour(juce::ToggleButton::tickColourId, McVc::teal);
    lfoEnableButton->onStateChange = [this]
    {
        lfo.setEnabled(lfoEnableButton->getToggleState());
        if (lfoEnableButton->getToggleState())
            captureLFOBase();
    };
    addAndMakeVisible(*lfoEnableButton);

    lfoShapeBox = std::make_unique<juce::ComboBox>();
    for (int i = 0; i < static_cast<int>(LFOShape::NumShapes); ++i)
        lfoShapeBox->addItem(lfoShapeToString(static_cast<LFOShape>(i)), i + 1);
    lfoShapeBox->setSelectedId(1);
    lfoShapeBox->onChange = [this] { lfo.setShape(static_cast<LFOShape>(lfoShapeBox->getSelectedId() - 1)); };
    addAndMakeVisible(*lfoShapeBox);

    lfoTargetBox = std::make_unique<juce::ComboBox>();
    for (int i = 0; i < static_cast<int>(LFOTarget::NumTargets); ++i)
        lfoTargetBox->addItem(lfoTargetToString(static_cast<LFOTarget>(i)), i + 1);
    lfoTargetBox->setSelectedId(1);
    lfoTargetBox->onChange = [this]
    {
        lfo.setTarget(static_cast<LFOTarget>(lfoTargetBox->getSelectedId() - 1));
        captureLFOBase();
    };
    addAndMakeVisible(*lfoTargetBox);

    setupRotarySlider(lfoRateSlider, 0.01, 20.0, 0.01, 1.0, " Hz", "Rate", McVc::lfoAccent);
    lfoRateSlider->onValueChange = [this] { lfo.setRate(static_cast<float>(lfoRateSlider->getValue())); };

    setupRotarySlider(lfoDepthSlider, 0.0, 1.0, 0.01, 0.5, "", "Depth", McVc::lfoAccent);
    lfoDepthSlider->onValueChange = [this] { lfo.setDepth(static_cast<float>(lfoDepthSlider->getValue())); };

    lfoSyncButton = std::make_unique<juce::ToggleButton>("");
    lfoSyncButton->setColour(juce::ToggleButton::tickColourId, McVc::lfoAccent);
    lfoSyncButton->setTooltip("Sync LFO rate to BPM");
    lfoSyncButton->onStateChange = [this] { lfo.setTempoSync(lfoSyncButton->getToggleState()); };
    addAndMakeVisible(*lfoSyncButton);

    lfoNoteLengthBox = std::make_unique<juce::ComboBox>();
    populateNoteLengthBox(*lfoNoteLengthBox);
    lfoNoteLengthBox->setVisible(false);
    lfoNoteLengthBox->onChange = [this]
    {
        int idx = lfoNoteLengthBox->getSelectedId() - 1;
        if (idx >= 0) lfo.setNoteLength(static_cast<NoteLength>(idx));
    };
    addAndMakeVisible(*lfoNoteLengthBox);

    // Soft keyboard
    softKeyboard = std::make_unique<SoftKeyboard>(keyboardState);
    addAndMakeVisible(*softKeyboard);
}

//==============================================================================
void MainComponent::updateParameters()
{
    float bpm = currentBPM;
    bool envSync = envSyncButton && envSyncButton->getToggleState();

    synthEngine.setAllVoices([&](WavetableVoice* voice)
    {
        // Oscillator A
        {
            auto& panel = *oscPanels[0];
            int shapeIdx = panel.getShapeBox().getSelectedId() - 1;
            int morphIdx = panel.getMorphTargetBox().getSelectedId() - 1;
            if (shapeIdx >= 0)
                voice->setOscAShape(static_cast<WavetableData::Shape>(shapeIdx));
            if (morphIdx >= 0)
                voice->setOscAMorphTarget(static_cast<WavetableData::Shape>(morphIdx));
            voice->setOscAMorph(static_cast<float>(panel.getMorphSlider().getValue()));
            voice->setOscALevel(static_cast<float>(panel.getLevelSlider().getValue()));
            voice->setOscARatio(static_cast<float>(panel.getRatioSlider().getValue()));
            voice->setOscADetune(static_cast<float>(panel.getDetuneSlider().getValue()));
        }

        // Oscillator B
        {
            auto& panel = *oscPanels[1];
            int shapeIdx = panel.getShapeBox().getSelectedId() - 1;
            int morphIdx = panel.getMorphTargetBox().getSelectedId() - 1;
            if (shapeIdx >= 0)
                voice->setOscBShape(static_cast<WavetableData::Shape>(shapeIdx));
            if (morphIdx >= 0)
                voice->setOscBMorphTarget(static_cast<WavetableData::Shape>(morphIdx));
            voice->setOscBMorph(static_cast<float>(panel.getMorphSlider().getValue()));
            voice->setOscBLevel(static_cast<float>(panel.getLevelSlider().getValue()));
            voice->setOscBRatio(static_cast<float>(panel.getRatioSlider().getValue()));
            voice->setOscBDetune(static_cast<float>(panel.getDetuneSlider().getValue()));
        }

        // Unison
        if (unisonPanel)
        {
            voice->setUnisonCount(static_cast<int>(unisonPanel->getVoicesSlider().getValue()));
            voice->setUnisonSpread(static_cast<float>(unisonPanel->getSpreadSlider().getValue()));
        }

        // Envelope
        float a = static_cast<float>(attackSlider->getValue());
        float d = static_cast<float>(decaySlider->getValue());
        float s = static_cast<float>(sustainSlider->getValue());
        float r = static_cast<float>(releaseSlider->getValue());

        if (envSync)
        {
            if (attackNoteLengthBox && attackNoteLengthBox->getSelectedId() > 0)
                a = noteLengthToSeconds(static_cast<NoteLength>(attackNoteLengthBox->getSelectedId() - 1), bpm);
            if (decayNoteLengthBox && decayNoteLengthBox->getSelectedId() > 0)
                d = noteLengthToSeconds(static_cast<NoteLength>(decayNoteLengthBox->getSelectedId() - 1), bpm);
            if (releaseNoteLengthBox && releaseNoteLengthBox->getSelectedId() > 0)
                r = noteLengthToSeconds(static_cast<NoteLength>(releaseNoteLengthBox->getSelectedId() - 1), bpm);
        }

        voice->setEnvelopeParams(a, d, s, r);

        // Filter
        if (filterCutoffSlider && filterResSlider)
        {
            voice->setFilterCutoff(static_cast<float>(filterCutoffSlider->getValue()));
            voice->setFilterResonance(static_cast<float>(filterResSlider->getValue()));
        }
        if (filterEnableButton)
            voice->setFilterEnabled(filterEnableButton->getToggleState());
    });

    // ADSR display
    if (adsrDisplay)
    {
        adsrDisplay->setADSRParameters(
            static_cast<float>(attackSlider->getValue()),
            static_cast<float>(decaySlider->getValue()),
            static_cast<float>(sustainSlider->getValue()),
            static_cast<float>(releaseSlider->getValue()));
    }

    // Delay
    {
        float dlyTime = static_cast<float>(delayTimeSlider->getValue());
        bool dlSync = delaySyncButton && delaySyncButton->getToggleState();
        if (dlSync && delayNoteLengthBox && delayNoteLengthBox->getSelectedId() > 0)
            dlyTime = noteLengthToMs(static_cast<NoteLength>(delayNoteLengthBox->getSelectedId() - 1), bpm);

        synthEngine.setDelayTime(dlyTime);
        synthEngine.setDelayFeedback(static_cast<float>(delayFeedbackSlider->getValue()));
        synthEngine.setDelayMix(static_cast<float>(delayMixSlider->getValue()));
        synthEngine.setDelayModulation(
            static_cast<float>(delayModDepthSlider->getValue()),
            static_cast<float>(delayModRateSlider->getValue()));
        synthEngine.setDelayEnabled(delayEnableButton->getToggleState());
    }

    synthEngine.setReverbMix(static_cast<float>(reverbMixSlider->getValue()));
    synthEngine.setReverbEnabled(reverbEnableButton->getToggleState());
    if (reverbRoomSizeSlider)  synthEngine.setReverbRoomSize(static_cast<float>(reverbRoomSizeSlider->getValue()));
    if (reverbDampingSlider)   synthEngine.setReverbDamping(static_cast<float>(reverbDampingSlider->getValue()));
    if (reverbEarlyReflSlider) synthEngine.setReverbEarlyReflections(static_cast<float>(reverbEarlyReflSlider->getValue()));
    if (reverbDecayTimeSlider) synthEngine.setReverbDecayTime(static_cast<float>(reverbDecayTimeSlider->getValue()));
}

//==============================================================================
void MainComponent::updateAudioStatus()
{
    if (audioStatusLabel != nullptr)
    {
        juce::String statusText;
        if (auto* device = deviceManager.getCurrentAudioDevice())
        {
            statusText = "Audio: " + device->getName().substring(0, 30);
            statusText += " | " + juce::String(device->getCurrentSampleRate(), 0) + " Hz";
            statusText += " | " + juce::String(device->getCurrentBufferSizeSamples()) + " smp";
            audioStatusLabel->setColour(juce::Label::textColourId, McVc::sage);
        }
        else
        {
            statusText = "Audio: NO DEVICE ACTIVE";
            audioStatusLabel->setColour(juce::Label::textColourId, juce::Colour(0xffb05050));
        }
        audioStatusLabel->setText(statusText, juce::dontSendNotification);
    }
}

void MainComponent::audioDeviceChanged()
{
    int selectedIndex = audioDeviceSelector->getSelectedItemIndex();
    if (selectedIndex < 0 || selectedIndex >= availableDeviceNames.size()) return;

    deviceManager.removeAudioCallback(this);
    deviceManager.setCurrentAudioDeviceType(availableDeviceTypes[selectedIndex], true);

    juce::AudioDeviceManager::AudioDeviceSetup setup;
    setup.outputDeviceName = availableDeviceNames[selectedIndex];
    setup.inputDeviceName = "";
    setup.sampleRate = 44100;
    setup.bufferSize = 512;
    setup.inputChannels = 0;
    setup.outputChannels.setBit(0);
    setup.outputChannels.setBit(1);
    setup.useDefaultInputChannels = false;
    setup.useDefaultOutputChannels = false;

    juce::String error = deviceManager.setAudioDeviceSetup(setup, true);
    if (error.isNotEmpty())
    {
        juce::AlertWindow::showMessageBoxAsync(juce::AlertWindow::WarningIcon,
            "Audio Device Error", "Failed to switch: " + error, "OK");
    }
    else
    {
        deviceManager.addAudioCallback(this);
        updateAudioStatus();
    }
}

//==============================================================================
void MainComponent::savePreset()
{
    fileChooser = std::make_unique<juce::FileChooser>("Save Preset",
                                                       PresetManager::getPresetsDirectory(), "*.xml");
    fileChooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
                             [this](const juce::FileChooser& chooser)
    {
        auto file = chooser.getResult();
        if (file != juce::File{})
        {
            auto f = file.hasFileExtension(".xml") ? file : file.withFileExtension(".xml");
            PresetManager::savePreset(f, collectParameters());
        }
    });
}

void MainComponent::loadPreset()
{
    fileChooser = std::make_unique<juce::FileChooser>("Load Preset",
                                                       PresetManager::getPresetsDirectory(), "*.xml");
    fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                             [this](const juce::FileChooser& chooser)
    {
        auto file = chooser.getResult();
        if (file.existsAsFile())
            applyParameters(PresetManager::loadPreset(file));
    });
}

juce::StringPairArray MainComponent::collectParameters()
{
    juce::StringPairArray p;

    // Oscillator panels
    for (int i = 0; i < 2; ++i)
    {
        auto& osc = *oscPanels[static_cast<size_t>(i)];
        auto pre = "osc" + juce::String(i + 1) + "_";
        p.set(pre + "shape",       juce::String(osc.getShapeBox().getSelectedId()));
        p.set(pre + "morphTarget", juce::String(osc.getMorphTargetBox().getSelectedId()));
        p.set(pre + "morph",       juce::String(osc.getMorphSlider().getValue()));
        p.set(pre + "level",       juce::String(osc.getLevelSlider().getValue()));
        p.set(pre + "ratio",       juce::String(osc.getRatioSlider().getValue()));
        p.set(pre + "detune",      juce::String(osc.getDetuneSlider().getValue()));
    }

    // Unison
    if (unisonPanel)
    {
        p.set("unisonVoices", juce::String(unisonPanel->getVoicesSlider().getValue()));
        p.set("unisonSpread", juce::String(unisonPanel->getSpreadSlider().getValue()));
    }

    p.set("attack",  juce::String(attackSlider->getValue()));
    p.set("decay",   juce::String(decaySlider->getValue()));
    p.set("sustain", juce::String(sustainSlider->getValue()));
    p.set("release", juce::String(releaseSlider->getValue()));
    p.set("filterCutoff", juce::String(filterCutoffSlider->getValue()));
    p.set("filterRes",    juce::String(filterResSlider->getValue()));
    p.set("filterEnable", juce::String(static_cast<int>(filterEnableButton->getToggleState())));
    p.set("delayTime",     juce::String(delayTimeSlider->getValue()));
    p.set("delayFeedback", juce::String(delayFeedbackSlider->getValue()));
    p.set("delayMix",      juce::String(delayMixSlider->getValue()));
    p.set("delayModDepth", juce::String(delayModDepthSlider->getValue()));
    p.set("delayModRate",  juce::String(delayModRateSlider->getValue()));
    p.set("delayEnable",   juce::String(static_cast<int>(delayEnableButton->getToggleState())));
    p.set("reverbMix",       juce::String(reverbMixSlider->getValue()));
    p.set("reverbEnable",    juce::String(static_cast<int>(reverbEnableButton->getToggleState())));
    if (reverbRoomSizeSlider)  p.set("reverbRoomSize",  juce::String(reverbRoomSizeSlider->getValue()));
    if (reverbDampingSlider)   p.set("reverbDamping",   juce::String(reverbDampingSlider->getValue()));
    if (reverbEarlyReflSlider) p.set("reverbEarlyRefl", juce::String(reverbEarlyReflSlider->getValue()));
    if (reverbDecayTimeSlider) p.set("reverbDecayTime", juce::String(reverbDecayTimeSlider->getValue()));
    p.set("lfoShape",  juce::String(lfoShapeBox->getSelectedId()));
    p.set("lfoTarget", juce::String(lfoTargetBox->getSelectedId()));
    p.set("lfoRate",   juce::String(lfoRateSlider->getValue()));
    p.set("lfoDepth",  juce::String(lfoDepthSlider->getValue()));
    p.set("lfoEnable", juce::String(static_cast<int>(lfoEnableButton->getToggleState())));
    p.set("lfoSync",   juce::String(static_cast<int>(lfoSyncButton->getToggleState())));
    if (lfoNoteLengthBox) p.set("lfoNoteLen", juce::String(lfoNoteLengthBox->getSelectedId()));
    p.set("bpm", juce::String(bpmSlider->getValue()));
    return p;
}

void MainComponent::applyParameters(const juce::StringPairArray& p)
{
    auto getD = [&](const juce::String& k, double def) { return p.containsKey(k) ? p[k].getDoubleValue() : def; };
    auto getI = [&](const juce::String& k, int def)    { return p.containsKey(k) ? p[k].getIntValue() : def; };

    for (int i = 0; i < 2; ++i)
    {
        auto& osc = *oscPanels[static_cast<size_t>(i)];
        auto pre = "osc" + juce::String(i + 1) + "_";
        osc.getShapeBox().setSelectedId(getI(pre + "shape", osc.getShapeBox().getSelectedId()), juce::sendNotification);
        osc.getMorphTargetBox().setSelectedId(getI(pre + "morphTarget", osc.getMorphTargetBox().getSelectedId()), juce::sendNotification);
        osc.getMorphSlider().setValue(getD(pre + "morph", osc.getMorphSlider().getValue()), juce::sendNotification);
        osc.getLevelSlider().setValue(getD(pre + "level", osc.getLevelSlider().getValue()), juce::sendNotification);
        osc.getRatioSlider().setValue(getD(pre + "ratio", osc.getRatioSlider().getValue()), juce::sendNotification);
        osc.getDetuneSlider().setValue(getD(pre + "detune", osc.getDetuneSlider().getValue()), juce::sendNotification);
    }

    if (unisonPanel)
    {
        unisonPanel->getVoicesSlider().setValue(getD("unisonVoices", 1.0), juce::sendNotification);
        unisonPanel->getSpreadSlider().setValue(getD("unisonSpread", 20.0), juce::sendNotification);
    }

    if (attackSlider)  attackSlider->setValue(getD("attack", attackSlider->getValue()), juce::sendNotification);
    if (decaySlider)   decaySlider->setValue(getD("decay", decaySlider->getValue()), juce::sendNotification);
    if (sustainSlider) sustainSlider->setValue(getD("sustain", sustainSlider->getValue()), juce::sendNotification);
    if (releaseSlider) releaseSlider->setValue(getD("release", releaseSlider->getValue()), juce::sendNotification);
    if (filterCutoffSlider) filterCutoffSlider->setValue(getD("filterCutoff", filterCutoffSlider->getValue()), juce::sendNotification);
    if (filterResSlider) filterResSlider->setValue(getD("filterRes", filterResSlider->getValue()), juce::sendNotification);
    if (filterEnableButton) filterEnableButton->setToggleState(getI("filterEnable", 1) != 0, juce::sendNotification);
    if (delayTimeSlider) delayTimeSlider->setValue(getD("delayTime", delayTimeSlider->getValue()), juce::sendNotification);
    if (delayFeedbackSlider) delayFeedbackSlider->setValue(getD("delayFeedback", delayFeedbackSlider->getValue()), juce::sendNotification);
    if (delayMixSlider) delayMixSlider->setValue(getD("delayMix", delayMixSlider->getValue()), juce::sendNotification);
    if (delayModDepthSlider) delayModDepthSlider->setValue(getD("delayModDepth", delayModDepthSlider->getValue()), juce::sendNotification);
    if (delayModRateSlider) delayModRateSlider->setValue(getD("delayModRate", delayModRateSlider->getValue()), juce::sendNotification);
    if (delayEnableButton) delayEnableButton->setToggleState(getI("delayEnable", 0) != 0, juce::sendNotification);
    if (reverbMixSlider) reverbMixSlider->setValue(getD("reverbMix", reverbMixSlider->getValue()), juce::sendNotification);
    if (reverbEnableButton) reverbEnableButton->setToggleState(getI("reverbEnable", 0) != 0, juce::sendNotification);
    if (reverbRoomSizeSlider)  reverbRoomSizeSlider->setValue(getD("reverbRoomSize",  0.5), juce::sendNotification);
    if (reverbDampingSlider)   reverbDampingSlider->setValue(getD("reverbDamping",   0.5), juce::sendNotification);
    if (reverbEarlyReflSlider) reverbEarlyReflSlider->setValue(getD("reverbEarlyRefl", 0.5), juce::sendNotification);
    if (reverbDecayTimeSlider) reverbDecayTimeSlider->setValue(getD("reverbDecayTime", 1.5), juce::sendNotification);
    if (lfoShapeBox)
    if (reverbEnableButton) reverbEnableButton->setToggleState(getI("reverbEnable", 0) != 0, juce::sendNotification);
    if (lfoShapeBox) lfoShapeBox->setSelectedId(getI("lfoShape", 1), juce::sendNotification);
    if (lfoTargetBox) lfoTargetBox->setSelectedId(getI("lfoTarget", 1), juce::sendNotification);
    if (lfoRateSlider) lfoRateSlider->setValue(getD("lfoRate", 1.0), juce::sendNotification);
    if (lfoDepthSlider) lfoDepthSlider->setValue(getD("lfoDepth", 0.5), juce::sendNotification);
    if (lfoEnableButton) lfoEnableButton->setToggleState(getI("lfoEnable", 0) != 0, juce::sendNotification);
    if (lfoSyncButton) lfoSyncButton->setToggleState(getI("lfoSync", 0) != 0, juce::sendNotification);
    if (lfoNoteLengthBox) lfoNoteLengthBox->setSelectedId(getI("lfoNoteLen", 5), juce::sendNotification);
    if (bpmSlider) bpmSlider->setValue(getD("bpm", 120.0), juce::sendNotification);
}

//==============================================================================
void MainComponent::captureLFOBase()
{
    juce::Slider* s = nullptr;
    switch (lfo.getTarget())
    {
        case LFOTarget::OscAMorph:       s = &oscPanels[0]->getMorphSlider(); break;
        case LFOTarget::OscALevel:       s = &oscPanels[0]->getLevelSlider(); break;
        case LFOTarget::OscARatio:       s = &oscPanels[0]->getRatioSlider(); break;
        case LFOTarget::OscBMorph:       s = &oscPanels[1]->getMorphSlider(); break;
        case LFOTarget::OscBLevel:       s = &oscPanels[1]->getLevelSlider(); break;
        case LFOTarget::OscBRatio:       s = &oscPanels[1]->getRatioSlider(); break;
        case LFOTarget::FilterCutoff:    s = filterCutoffSlider.get(); break;
        case LFOTarget::FilterResonance: s = filterResSlider.get();    break;
        case LFOTarget::DelayTime:       s = delayTimeSlider.get();    break;
        case LFOTarget::DelayFeedback:   s = delayFeedbackSlider.get(); break;
        case LFOTarget::DelayMix:        s = delayMixSlider.get();     break;
        case LFOTarget::ReverbMix:       s = reverbMixSlider.get();    break;
        case LFOTarget::None:
        case LFOTarget::NumTargets:
        default: break;
    }
    lfoBaseNorm = (s != nullptr)
                      ? static_cast<float>(s->valueToProportionOfLength(s->getValue()))
                      : 0.5f;
}
