// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "SDL_compat.h"
#include <cstdint>

// Owns only waveform playback. SDL remains the input owner. The registry is
// independent of Session lifetime: receive callbacks can race with teardown.
namespace DualSenseHaptics {
bool attach(unsigned slot, SDL_GameController* controller);
void detach(unsigned slot);
bool playing(unsigned slot);
void receive(uint16_t slot, uint32_t sequence, const uint8_t* pcm, uint16_t frames);
bool speakerReady(unsigned slot);
void resetSpeakerGenerationFloor();
uint64_t speakerOwner(unsigned slot);
// Bluetooth only: over USB the controller and its driver choose the output.
void setHeadphones(unsigned slot, bool connected);
// mask: ML_DS_OUT_SPEAKER_VOLUME and ML_DS_OUT_HEADPHONE_VOLUME
void setVolumes(unsigned slot, uint16_t mask, uint8_t speaker, uint8_t headphone);
void receiveSpeaker(uint16_t slot, uint64_t owner, uint32_t generation, uint32_t sequence,
                    uint64_t samplePosition, uint16_t flags, const uint8_t *pcm,
                    uint16_t frames);
}
