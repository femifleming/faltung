#include "Processor.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new fal::Processor ((fal::Pid) FALTUNG_PRODUCT, false, true);   // (both flavours: the DEEP button; ms0 has none)
}
