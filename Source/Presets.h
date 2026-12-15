#pragma once
#include <vector>
#include "VoiceData.h"

namespace friiz
{
// The 32 internal voices, in the order of the 32 buttons on the panel.
const std::vector<VoiceData>& internalVoices();
}
