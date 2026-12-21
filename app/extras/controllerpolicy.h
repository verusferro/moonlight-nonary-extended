// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "extrassettings.h"
#include "SDL_compat.h"
#include <Limelight.h>
#include <algorithm>
#include <cstdint>

// Arrival type of our own: asks the host for a DualShock 4. Our Vibepollo fork
// understands it. Other hosts see an unknown type and choose by capabilities.
#define LI_CTYPE_EXT_DUALSHOCK4 0xD4

// The decisions of our controller additions, without SDL or stream state.
namespace ControllerPolicy {

// The switch goes to Xbox, or back to automatic when Xbox is the chosen type.
inline int effectiveSetting(int setting, bool switched)
{
    if (!switched) return setting;
    return setting == ExtrasSettings::TypeXbox ? ExtrasSettings::TypeAuto : ExtrasSettings::TypeXbox;
}

// The LI_CTYPE_* to announce for a controller that is detected as `detected`.
inline uint8_t announcedType(int setting, bool switched, uint8_t detected)
{
    switch (effectiveSetting(setting, switched)) {
    case ExtrasSettings::TypeXbox: return LI_CTYPE_XBOX;
    case ExtrasSettings::TypeDualShock4: return LI_CTYPE_EXT_DUALSHOCK4;
    case ExtrasSettings::TypeDualSense: return LI_CTYPE_PS;
    default: return detected;
    }
}

inline int16_t scaleSample(int16_t sample, int percent)
{
    return int16_t(std::clamp(int(sample) * percent / 100, -32768, 32767));
}

// True when this level deserves a new warning. warned holds the last level that
// was warned about and starts at SDL_JOYSTICK_POWER_MEDIUM.
inline bool batteryNeedsWarning(int& warned, SDL_JoystickPowerLevel level)
{
    if (level == SDL_JOYSTICK_POWER_UNKNOWN) return false;
    if (level >= SDL_JOYSTICK_POWER_MEDIUM) { // Also while charging.
        warned = SDL_JOYSTICK_POWER_MEDIUM;
        return false;
    }
    if (level >= warned) return false;
    warned = level;
    return true;
}

// One controller's "hold these buttons" shortcut. The caller owns the clock:
// it starts a timer when the chord becomes armed and calls fire() afterwards.
class HoldChord
{
public:
    enum Action { Pass, Arm, Disarm, Swallow };

    // buttons: the state before this event. A chord is armed only by exactly
    // its own buttons, so longer combos that contain it do not trigger it.
    Action button(uint32_t chord, uint32_t buttons, uint32_t flag, bool pressed)
    {
        if (m_Swallow & flag) {
            // Already released on the host when the chord fired.
            if (!pressed) m_Swallow &= ~flag;
            return Swallow;
        }
        const uint32_t next = pressed ? buttons | flag : buttons & ~flag;
        const bool wasArmed = m_Armed;
        m_Armed = chord && next == chord;
        if (m_Armed) return wasArmed ? Pass : Arm;
        return wasArmed ? Disarm : Pass;
    }

    // Returns false when the chord was let go in the meantime.
    bool fire(uint32_t chord)
    {
        if (!m_Armed) return false;
        m_Armed = false;
        m_Swallow = chord;
        return true;
    }

private:
    uint32_t m_Swallow = 0;
    bool m_Armed = false;
};

}
