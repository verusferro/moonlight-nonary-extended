// SPDX-License-Identifier: GPL-3.0-or-later
#include "controllerextras.h"
#include "extrassettings.h"
#include "streaming/session.h"
#include "streaming/input/dualsensehaptics.h"

#include <ControllerSpeakerPcm.h>
#include <array>
#include <atomic>

static constexpr uint32_t HoldMs = 3000;
static constexpr uint32_t MessageMs = 4000;

static uint32_t chordButtons()
{
    switch (ExtrasSettings::get()->typeSwitchChord()) {
    case ExtrasSettings::ChordShareOptions: return BACK_FLAG | PLAY_FLAG;
    case ExtrasSettings::ChordShareSticks: return BACK_FLAG | LS_CLK_FLAG | RS_CLK_FLAG;
    default: return 0;
    }
}

bool ControllerExtras::announcedAsPlayStation(bool detected)
{
    return ControllerPolicy::announcedType(ExtrasSettings::get()->controllerType(), false,
                                           detected ? LI_CTYPE_PS : LI_CTYPE_UNKNOWN) == LI_CTYPE_PS;
}

bool ControllerExtras::hapticsEnabled()
{
    return ExtrasSettings::get()->controllerAudio() != ExtrasSettings::AudioOff;
}

bool ControllerExtras::speakerEnabled()
{
    return ExtrasSettings::get()->controllerAudio() == ExtrasSettings::AudioFull;
}

void ControllerExtras::receiveSpeaker(uint16_t slot, uint64_t owner, uint32_t generation, uint32_t sequence,
                                      uint64_t samplePosition, uint16_t flags, const uint8_t* pcm, uint16_t frames)
{
    const int volume = ExtrasSettings::get()->speakerVolume();
    std::array<uint8_t, ML_SPEAKER_PCM_MAX_FRAMES * ML_SPEAKER_PCM_FRAME_BYTES> scaled;
    if (volume != 100 && pcm && frames <= ML_SPEAKER_PCM_MAX_FRAMES) {
        for (size_t i = 0; i < size_t(frames) * ML_SPEAKER_PCM_FRAME_BYTES; i += 2)
            MlSpeakerWrite16(scaled.data() + i, uint16_t(ControllerPolicy::scaleSample(int16_t(MlSpeakerRead16(pcm + i)), volume)));
        pcm = scaled.data();
    }
    DualSenseHaptics::receiveSpeaker(slot, owner, generation, sequence, samplePosition, flags, pcm, frames);
}

ControllerExtras::~ControllerExtras()
{
    stopTimer(HoldTimer);
    stopTimer(MessageTimer);
}

// Tokens are unique in the process: a late event cannot reach the next stream.
static Uint32 SDLCALL timerExpired(Uint32, void* param)
{
    const auto value = uint32_t(uintptr_t(param));
    SDL_Event event = {};
    event.type = SDL_USEREVENT;
    event.user.code = SDL_CODE_EXTRAS;
    event.user.data1 = reinterpret_cast<void*>(uintptr_t(value & 1));
    event.user.data2 = reinterpret_cast<void*>(uintptr_t(value >> 1));
    SDL_PushEvent(&event);
    return 0;
}

void ControllerExtras::startTimer(Timer timer, uint32_t milliseconds)
{
    static std::atomic<uint32_t> nextToken{0};
    stopTimer(timer);
    m_Tokens[timer] = ++nextToken;
    m_Timers[timer] = SDL_AddTimer(milliseconds, timerExpired,
                                   reinterpret_cast<void*>(uintptr_t(m_Tokens[timer] << 1 | uint32_t(timer))));
}

void ControllerExtras::stopTimer(Timer timer)
{
    if (m_Timers[timer]) SDL_RemoveTimer(m_Timers[timer]);
    m_Timers[timer] = 0;
    m_Tokens[timer] = 0;
}

bool ControllerExtras::takeTimer(const SDL_UserEvent& event, Timer& timer)
{
    timer = uintptr_t(event.data1) ? MessageTimer : HoldTimer;
    if (!m_Tokens[timer] || m_Tokens[timer] != uint32_t(uintptr_t(event.data2))) return false;
    m_Timers[timer] = 0;
    m_Tokens[timer] = 0;
    return true;
}

void ControllerExtras::showMessage(const char* text)
{
    Session::get()->getOverlayManager().setStatusMessage(Overlay::StatusSource::Extras, text);
    startTimer(MessageTimer, MessageMs);
}

void ControllerExtras::clearMessage()
{
    Session::get()->getOverlayManager().setStatusMessage(Overlay::StatusSource::Extras, "");
}

// SdlInputHandler members declared by the hook in input.h.

uint8_t SdlInputHandler::extrasControllerType(GamepadState* state)
{
    return ControllerPolicy::announcedType(ExtrasSettings::get()->controllerType(),
                                           m_Extras.pads[state->jsId].switched,
                                           moonlightControllerType(state->controller));
}

bool SdlInputHandler::extrasHandleButton(GamepadState* state, const SDL_ControllerButtonEvent* event)
{
    // In mouse mode the buttons belong to the mouse.
    const uint32_t chord = state->mouseEmulationTimer == 0 ? chordButtons() : 0;
    switch (m_Extras.pads[state->jsId].chord.button(chord, uint32_t(state->buttons),
                                                    uint32_t(k_ButtonMap[event->button]),
                                                    event->state == SDL_PRESSED)) {
    case ControllerPolicy::HoldChord::Arm:
        m_Extras.holdingPad = state->jsId;
        m_Extras.startTimer(ControllerExtras::HoldTimer, HoldMs);
        return false;
    case ControllerPolicy::HoldChord::Disarm:
        if (m_Extras.holdingPad == state->jsId) m_Extras.stopTimer(ControllerExtras::HoldTimer);
        // Letting go early must not count as the long Start press that turns on mouse mode.
        state->lastStartDownTime = SDL_GetTicks();
        return false;
    case ControllerPolicy::HoldChord::Swallow:
        return true;
    default:
        return false;
    }
}

void SdlInputHandler::extrasHandleBattery(GamepadState* state, SDL_JoystickPowerLevel level)
{
    if (!ExtrasSettings::get()->batteryWarning() ||
            !ControllerPolicy::batteryNeedsWarning(m_Extras.pads[state->jsId].warnedLevel, level)) return;
    char text[64];
    snprintf(text, sizeof(text), "Controller %d battery is %s", state->index + 1,
             level == SDL_JOYSTICK_POWER_EMPTY ? "almost empty" : "low");
    m_Extras.showMessage(text);
}

void SdlInputHandler::handleExtrasEvent(const SDL_UserEvent* event)
{
    ControllerExtras::Timer timer;
    if (!m_Extras.takeTimer(*event, timer)) return;
    if (timer == ControllerExtras::MessageTimer) {
        ControllerExtras::clearMessage();
        return;
    }

    GamepadState* state = findStateForGamepad(m_Extras.holdingPad);
    if (state == nullptr || state->controller == nullptr) return;
    auto& pad = m_Extras.pads[state->jsId];
    const uint32_t chord = chordButtons();
    if (!pad.chord.fire(chord)) return;

    // The host must not see the shortcut as still held.
    state->buttons &= ~int(chord);
    sendGamepadState(state);
    pad.switched = !pad.switched;
    extrasAnnounceAgain(state);

    static const char* const names[] = {"automatic", "Xbox", "DualShock 4", "DualSense"};
    const char* name = names[ControllerPolicy::effectiveSetting(ExtrasSettings::get()->controllerType(), pad.switched)];
    char text[64];
    snprintf(text, sizeof(text), "Controller %d type: %s", state->index + 1, name);
    m_Extras.showMessage(text);
    SDL_LogInfo(SDL_LOG_CATEGORY_APPLICATION, "%s", text);
}

void SdlInputHandler::extrasAnnounceAgain(GamepadState* state)
{
    // The host keeps a controller's type until it is removed. The trigger value
    // is ignored in a removal, but it keeps common-c from merging this packet
    // with a neutral one that has the controller in its mask.
    LiSendMultiControllerEvent(state->index, m_GamepadMask & ~(1 << state->index), 0, 1, 0, 0, 0, 0, 0);

    // The old virtual controller's effects would otherwise stay on forever.
    SDL_GameControllerRumble(state->controller, 0, 0, 0);
#if SDL_VERSION_ATLEAST(2, 0, 16)
    if (SDL_GameControllerGetType(state->controller) == SDL_CONTROLLER_TYPE_PS5) {
        if (auto* off = static_cast<DualSenseOutputReport*>(SDL_malloc(sizeof(DualSenseOutputReport)))) {
            const uint8_t none[DS_EFFECT_PAYLOAD_SIZE] = {};
            *off = makeDualSenseTriggerReport(DS_EFFECT_RIGHT_TRIGGER | DS_EFFECT_LEFT_TRIGGER, 0x05, 0x05, none, none);
            sendDualSenseOutput(state->index, off); // Frees it.
        }
    }
#endif
    // The new one asks for motion again if it has sensors.
    setMotionEventState(state->index, LI_MOTION_TYPE_ACCEL, 0);
    setMotionEventState(state->index, LI_MOTION_TYPE_GYRO, 0);

    sendControllerArrival(state);

    // The new virtual controller starts without these.
    const auto power = SDL_JoystickCurrentPowerLevel(SDL_GameControllerGetJoystick(state->controller));
    if (power != SDL_JOYSTICK_POWER_UNKNOWN) sendGamepadBatteryState(state, power);
    attachDualSenseJack(state);
}
