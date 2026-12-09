#include "PluginProcessor.h"
#include "PluginEditor.h"

juce::AudioProcessorEditor* NemonProcessor::createEditor()
{
    return new NemonEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new NemonProcessor();
}
