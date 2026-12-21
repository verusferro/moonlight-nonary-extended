// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "SDL_compat.h"
#include <Limelight.h>
#include <ControllerDualSense.h>
#include <cstddef>

// SDL's DualSense effect payload (USB/Bluetooth framing and CRC belong to SDL).
struct DualSenseOutputReport {
    uint8_t validFlag0;
    uint8_t validFlag1;
    uint8_t motorRight;
    uint8_t motorLeft;
    uint8_t headphoneVolume;
    uint8_t speakerVolume;
    uint8_t reserved[2];
    uint8_t muteButtonLed;
    uint8_t powerSaveControl;
    uint8_t rightTriggerEffectType;
    uint8_t rightTriggerEffect[DS_EFFECT_PAYLOAD_SIZE];
    uint8_t leftTriggerEffectType;
    uint8_t leftTriggerEffect[DS_EFFECT_PAYLOAD_SIZE];
    uint8_t reserved2[6];
    uint8_t validFlag2;
    uint8_t reserved3[2];
    uint8_t lightbarSetup;
    uint8_t ledBrightness;
    uint8_t playerLeds;
    uint8_t lightbarRed;
    uint8_t lightbarGreen;
    uint8_t lightbarBlue;
};
static_assert(sizeof(DualSenseOutputReport) == 47, "SDL DualSense effect size");
static_assert(offsetof(DualSenseOutputReport, rightTriggerEffectType) == 10, "Right trigger offset");
static_assert(offsetof(DualSenseOutputReport, leftTriggerEffectType) == 21, "Left trigger offset");

inline DualSenseOutputReport makeDualSenseTriggerReport(uint8_t flags, uint8_t typeLeft,
                                                       uint8_t typeRight, const uint8_t* left,
                                                       const uint8_t* right)
{
    DualSenseOutputReport report {};
    // Only trigger validity bits: don't switch waveform playback back to
    // emulated rumble or overwrite independently controlled LEDs/audio state.
    report.validFlag0 = flags & (DS_EFFECT_RIGHT_TRIGGER | DS_EFFECT_LEFT_TRIGGER);
    report.rightTriggerEffectType = typeRight;
    SDL_memcpy(report.rightTriggerEffect, right, sizeof(report.rightTriggerEffect));
    report.leftTriggerEffectType = typeLeft;
    SDL_memcpy(report.leftTriggerEffect, left, sizeof(report.leftTriggerEffect));
    return report;
}

// Only the fields in the ML_DS_OUT_* mask are marked valid, so everything else
// on the controller keeps its state.
inline DualSenseOutputReport makeDualSenseControlsReport(uint16_t mask, uint8_t playerLeds,
                                                         uint8_t ledBrightness, uint8_t micLed,
                                                         uint8_t speakerVolume, uint8_t headphoneVolume)
{
    DualSenseOutputReport report {};
    if (mask & ML_DS_OUT_HEADPHONE_VOLUME) {
        report.validFlag0 |= 0x10;
        report.headphoneVolume = headphoneVolume;
    }
    if (mask & ML_DS_OUT_SPEAKER_VOLUME) {
        report.validFlag0 |= 0x20;
        report.speakerVolume = speakerVolume;
    }
    if (mask & ML_DS_OUT_MIC_LED) {
        report.validFlag1 |= 0x01;
        report.muteButtonLed = micLed;
    }
    if (mask & ML_DS_OUT_PLAYER_LEDS) {
        report.validFlag1 |= 0x10;
        report.playerLeds = playerLeds | 0x20; // 0x20: switch at once instead of fading
    }
    if (mask & ML_DS_OUT_LED_BRIGHTNESS) {
        report.validFlag2 |= 0x01;
        report.ledBrightness = ledBrightness;
    }
    return report;
}
