// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QObject>
#include <atomic>

// Preferences of our additions, kept apart from StreamingPreferences. They are
// stored in the same settings file, under "extras/". Stream threads may read
// them; only the UI thread writes.
class ExtrasSettings : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int controllerType READ controllerType WRITE setControllerType NOTIFY changed)
    Q_PROPERTY(int typeSwitchChord READ typeSwitchChord WRITE setTypeSwitchChord NOTIFY changed)
    Q_PROPERTY(int controllerAudio READ controllerAudio WRITE setControllerAudio NOTIFY changed)
    Q_PROPERTY(int speakerVolume READ speakerVolume WRITE setSpeakerVolume NOTIFY changed)
    Q_PROPERTY(bool batteryWarning READ batteryWarning WRITE setBatteryWarning NOTIFY changed)
    Q_PROPERTY(bool detailedStats READ detailedStats WRITE setDetailedStats NOTIFY changed)
    Q_PROPERTY(bool tenBitSdr READ tenBitSdr WRITE setTenBitSdr NOTIFY changed)

public:
    // Stored values: append only.
    enum ControllerType { TypeAuto, TypeXbox, TypeDualShock4, TypeDualSense };
    enum TypeSwitchChord { ChordOff, ChordShareOptions, ChordShareSticks };
    enum ControllerAudio { AudioFull, AudioHapticsOnly, AudioOff };

    // The first call must come after main() has set the application name.
    static ExtrasSettings* get();

    int controllerType() const { return m_ControllerType; }
    int typeSwitchChord() const { return m_TypeSwitchChord; }
    int controllerAudio() const { return m_ControllerAudio; }
    int speakerVolume() const { return m_SpeakerVolume; } // Percent
    bool batteryWarning() const { return m_BatteryWarning; }
    bool detailedStats() const { return m_DetailedStats; }
    bool tenBitSdr() const { return m_TenBitSdr; }

    void setControllerType(int value) { set(m_ControllerType, "controllertype", value, TypeDualSense); }
    void setTypeSwitchChord(int value) { set(m_TypeSwitchChord, "typeswitchchord", value, ChordShareSticks); }
    void setControllerAudio(int value) { set(m_ControllerAudio, "controlleraudio", value, AudioOff); }
    void setSpeakerVolume(int value) { set(m_SpeakerVolume, "speakervolume", value, 200); }
    void setBatteryWarning(bool value) { set(m_BatteryWarning, "batterywarning", value, 1); }
    void setDetailedStats(bool value) { set(m_DetailedStats, "detailedstats", value, 1); }
    void setTenBitSdr(bool value) { set(m_TenBitSdr, "tenbitsdr", value, 1); }

signals:
    void changed();

private:
    ExtrasSettings();
    void set(std::atomic<int>& option, const char* key, int value, int maximum);

    std::atomic<int> m_ControllerType, m_TypeSwitchChord, m_ControllerAudio;
    std::atomic<int> m_SpeakerVolume, m_BatteryWarning, m_DetailedStats, m_TenBitSdr;
};
