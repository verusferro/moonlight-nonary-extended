// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "controllerpolicy.h"
#include "SDL_compat.h"
#include <map>

// SDL user event for the timers below. data1: ControllerExtras::Timer, data2: token.
#define SDL_CODE_EXTRAS 120

// State of our controller additions. SdlInputHandler owns one and implements
// its extras*() members in controllerextras.cpp.
class ControllerExtras
{
public:
    enum Timer { HoldTimer, MessageTimer };

    ControllerExtras() = default;
    ~ControllerExtras();
    ControllerExtras(const ControllerExtras&) = delete;
    ControllerExtras& operator=(const ControllerExtras&) = delete;

    // Whether the host will create a DualSense for a controller. Used for the launch request.
    static bool announcedAsPlayStation(bool detected);
    static bool hapticsEnabled();
    static bool speakerEnabled();

    // Speaker callback for common-c: applies the volume and forwards to DualSenseHaptics.
    static void receiveSpeaker(uint16_t slot, uint64_t owner, uint32_t generation, uint32_t sequence,
                               uint64_t samplePosition, uint16_t flags, const uint8_t* pcm, uint16_t frames);

    struct Pad {
        ControllerPolicy::HoldChord chord;
        bool switched = false;
        int warnedLevel = SDL_JOYSTICK_POWER_MEDIUM;
    };

    void startTimer(Timer timer, uint32_t milliseconds);
    void stopTimer(Timer timer);
    // False for an event of a timer that was stopped or restarted since.
    bool takeTimer(const SDL_UserEvent& event, Timer& timer);

    void showMessage(const char* text);
    static void clearMessage();

    std::map<SDL_JoystickID, Pad> pads;
    // One hold is timed at a time; a second controller's hold replaces it.
    SDL_JoystickID holdingPad = -1;

private:
    SDL_TimerID m_Timers[2] = {};
    uint32_t m_Tokens[2] = {};
};
