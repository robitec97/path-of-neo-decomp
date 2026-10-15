// NP3Views.h - the NoisePilot3 classes NP3.cpp uses whose code lies in other
// files' ranges: presets, instances, sequences, the resource manager, the audio
// manager front end and its configuration, the interactive music and the
// reverb manager. NP3.cpp first saw them through minimal views declared here;
// now that every one of these files is reconstructed, this header includes
// their full declarations instead (same layouts, PON_SIZE-checked there).
#pragma once
#include "NoisePilot3/unknown/AudioManFront.h"
#include "NoisePilot3/unknown/IMS.h"
#include "NoisePilot3/unknown/NP3Group.h"
#include "NoisePilot3/unknown/NP3Instance.h"
#include "NoisePilot3/unknown/NP3Preset.h"
#include "NoisePilot3/unknown/NP3PresetInstance.h"
#include "NoisePilot3/unknown/NP3ResourceMan.h"
#include "NoisePilot3/unknown/NP3SampleInstance.h"
#include "NoisePilot3/unknown/NP3Sequence.h"
#include "NoisePilot3/unknown/NP3SequenceInstance.h"
#include "NoisePilot3/unknown/ReverbMan.h"
