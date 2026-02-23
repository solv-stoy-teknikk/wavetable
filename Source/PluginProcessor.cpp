#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
SolvAudioProcessor::SolvAudioProcessor()
    : AudioProcessor(BusesProperties()
                     .withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
}

SolvAudioProcessor::~SolvAudioProcessor()
{
}

//==============================================================================
const juce::String SolvAudioProcessor::getName() const
{
    return ProjectInfo::projectName;
}

bool SolvAudioProcessor::acceptsMidi() const
{
    return true;
}

bool SolvAudioProcessor::producesMidi() const
{
    return false;
}

bool SolvAudioProcessor::isMidiEffect() const
{
    return false;
}

double SolvAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int SolvAudioProcessor::getNumPrograms()
{
    return 1;
}

int SolvAudioProcessor::getCurrentProgram()
{
    return 0;
}

void SolvAudioProcessor::setCurrentProgram(int index)
{
    juce::ignoreUnused(index);
}

const juce::String SolvAudioProcessor::getProgramName(int index)
{
    juce::ignoreUnused(index);
    return {};
}

void SolvAudioProcessor::changeProgramName(int index, const juce::String& newName)
{
    juce::ignoreUnused(index, newName);
}

//==============================================================================
void SolvAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32>(samplesPerBlock);
    spec.numChannels = 2;
    
    synthEngine.prepare(spec);
    keyboardState.reset();
}

void SolvAudioProcessor::releaseResources()
{
    synthEngine.reset();
}

bool SolvAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    // Only support stereo output
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    return true;
}

void SolvAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    
    auto totalNumInputChannels = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    // Clear any input channels
    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    // Read BPM from DAW transport
    if (auto* ph = getPlayHead())
    {
        auto posInfo = ph->getPosition();
        if (posInfo.hasValue())
        {
            auto bpmOpt = posInfo->getBpm();
            if (bpmOpt.hasValue())
                currentBPM.store(static_cast<float>(*bpmOpt), std::memory_order_relaxed);
        }
    }

    // Add keyboard state MIDI events
    keyboardState.processNextMidiBuffer(midiMessages, 0, buffer.getNumSamples(), true);

    // Process the synth
    synthEngine.processBlock(buffer, midiMessages);

    // Update peak levels for the level meter
    const int numSamples = buffer.getNumSamples();
    if (numSamples > 0)
    {
        peakLeft.store(buffer.getMagnitude(0, 0, numSamples), std::memory_order_relaxed);
        peakRight.store(buffer.getNumChannels() > 1
                            ? buffer.getMagnitude(1, 0, numSamples)
                            : peakLeft.load(std::memory_order_relaxed),
                        std::memory_order_relaxed);
    }
}

//==============================================================================
bool SolvAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* SolvAudioProcessor::createEditor()
{
    return new SolvAudioProcessorEditor(*this);
}

//==============================================================================
void SolvAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    // Serialize current BPM into XML for DAW recall
    juce::XmlElement root("SolvState");
    root.setAttribute("bpm", static_cast<double>(currentBPM.load()));
    copyXmlToBinary(root, destData);
}

void SolvAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary(data, sizeInBytes);
    if (xml != nullptr && xml->getTagName() == "SolvState")
    {
        currentBPM.store(static_cast<float>(xml->getDoubleAttribute("bpm", 120.0)));
    }
}

//==============================================================================
// This creates new instances of the plugin
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SolvAudioProcessor();
}
