// SPDX-License-Identifier: GPL-3.0-or-later
#include "extrassettings.h"

#include <QCoreApplication>
#include <QQmlEngine>
#include <QSettings>

static QString path(const char* key) { return QStringLiteral("extras/") + QLatin1String(key); }

static int load(const char* key, int fallback, int maximum)
{
    bool ok = false;
    const int value = QSettings().value(path(key), fallback).toInt(&ok);
    return ok && value >= 0 && value <= maximum ? value : fallback;
}

ExtrasSettings::ExtrasSettings()
    : m_ControllerType(load("controllertype", TypeAuto, TypeDualSense)),
      m_TypeSwitchChord(load("typeswitchchord", ChordShareOptions, ChordShareSticks)),
      m_ControllerAudio(load("controlleraudio", AudioFull, AudioOff)),
      m_SpeakerVolume(load("speakervolume", 100, 200)),
      m_BatteryWarning(load("batterywarning", 1, 1)),
      m_DetailedStats(load("detailedstats", 0, 1)),
      m_TenBitSdr(load("tenbitsdr", 0, 1))
{
}

ExtrasSettings* ExtrasSettings::get()
{
    static ExtrasSettings settings;
    return &settings;
}

void ExtrasSettings::set(std::atomic<int>& option, const char* key, int value, int maximum)
{
    value = qBound(0, value, maximum);
    if (option.exchange(value) == value) return;
    QSettings().setValue(path(key), value);
    emit changed();
}

// Registers without touching main.cpp. The object itself is created on first use.
static void registerExtras()
{
    qmlRegisterSingletonType<ExtrasSettings>("ExtrasSettings", 1, 0, "ExtrasSettings",
        [](QQmlEngine*, QJSEngine*) -> QObject* {
            QQmlEngine::setObjectOwnership(ExtrasSettings::get(), QQmlEngine::CppOwnership);
            return ExtrasSettings::get();
        });
}
Q_COREAPP_STARTUP_FUNCTION(registerExtras)
