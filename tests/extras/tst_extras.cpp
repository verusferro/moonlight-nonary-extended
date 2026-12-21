// SPDX-License-Identifier: GPL-3.0-or-later
#include "controllerpolicy.h"
#include "extrasstats.h"
#include "extrasvideo.h"
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>

using namespace ControllerPolicy;

class ExtrasTest : public QObject
{
    Q_OBJECT
    QTemporaryDir m_Config;

private slots:
    void initTestCase()
    {
        QCoreApplication::setOrganizationName("MoonlightExtrasTest");
        QCoreApplication::setApplicationName("Isolated");
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, m_Config.path());
        QSettings().setValue("extras/speakervolume", 5000);  // Out of range: use the default.
        QSettings().setValue("extras/controllertype", 3);
    }

    void settings()
    {
        auto* s = ExtrasSettings::get();
        QCOMPARE(s->speakerVolume(), 100);
        QCOMPARE(s->controllerType(), int(ExtrasSettings::TypeDualSense));
        QCOMPARE(s->typeSwitchChord(), int(ExtrasSettings::ChordShareOptions));
        QVERIFY(s->batteryWarning() && !s->detailedStats());
        QSignalSpy changed(s, &ExtrasSettings::changed);
        s->setSpeakerVolume(250);
        s->setSpeakerVolume(200);
        QCOMPARE(s->speakerVolume(), 200);
        QCOMPARE(changed.count(), 1);
        QCOMPARE(QSettings().value("extras/speakervolume").toInt(), 200);
    }

    void controllerType()
    {
        using S = ExtrasSettings;
        QCOMPARE(int(announcedType(S::TypeAuto, false, LI_CTYPE_NINTENDO)), LI_CTYPE_NINTENDO);
        QCOMPARE(int(announcedType(S::TypeXbox, false, LI_CTYPE_PS)), LI_CTYPE_XBOX);
        QCOMPARE(int(announcedType(S::TypeDualShock4, false, LI_CTYPE_PS)), 0xD4);
        QCOMPARE(int(announcedType(S::TypeDualSense, false, LI_CTYPE_XBOX)), LI_CTYPE_PS);
        // The switch: any type to Xbox, and Xbox to automatic.
        for (int type : {S::TypeAuto, S::TypeDualShock4, S::TypeDualSense})
            QCOMPARE(int(announcedType(type, true, LI_CTYPE_PS)), LI_CTYPE_XBOX);
        QCOMPARE(int(announcedType(S::TypeXbox, true, LI_CTYPE_PS)), LI_CTYPE_PS);
    }

    void battery()
    {
        int warned = SDL_JOYSTICK_POWER_MEDIUM;
        QVERIFY(!batteryNeedsWarning(warned, SDL_JOYSTICK_POWER_FULL));
        QVERIFY(!batteryNeedsWarning(warned, SDL_JOYSTICK_POWER_UNKNOWN));
        QVERIFY(batteryNeedsWarning(warned, SDL_JOYSTICK_POWER_LOW));
        QVERIFY(!batteryNeedsWarning(warned, SDL_JOYSTICK_POWER_LOW));
        QVERIFY(batteryNeedsWarning(warned, SDL_JOYSTICK_POWER_EMPTY));
        QVERIFY(!batteryNeedsWarning(warned, SDL_JOYSTICK_POWER_LOW));
        QVERIFY(!batteryNeedsWarning(warned, SDL_JOYSTICK_POWER_WIRED));
        QVERIFY(batteryNeedsWarning(warned, SDL_JOYSTICK_POWER_LOW)); // Again after a charge.
    }

    void holdChord()
    {
        const uint32_t chord = BACK_FLAG | PLAY_FLAG;
        HoldChord hold;
        QCOMPARE(hold.button(chord, 0, BACK_FLAG, true), HoldChord::Pass);
        QCOMPARE(hold.button(chord, BACK_FLAG, PLAY_FLAG, true), HoldChord::Arm);
        QVERIFY(hold.fire(chord));
        QVERIFY(!hold.fire(chord)); // Once per hold.
        // The caller has cleared the buttons; both releases stay local.
        QCOMPARE(hold.button(chord, 0, A_FLAG, true), HoldChord::Pass);
        QCOMPARE(hold.button(chord, A_FLAG, PLAY_FLAG, false), HoldChord::Swallow);
        QCOMPARE(hold.button(chord, A_FLAG, BACK_FLAG, false), HoldChord::Swallow);
        QCOMPARE(hold.button(chord, 0, BACK_FLAG, true), HoldChord::Pass);
        QCOMPARE(hold.button(chord, BACK_FLAG, BACK_FLAG, false), HoldChord::Pass);
        // Let go early, or extended to the quit combo.
        for (bool pressed : {false, true}) {
            HoldChord early;
            QCOMPARE(early.button(chord, PLAY_FLAG, BACK_FLAG, true), HoldChord::Arm);
            QCOMPARE(early.button(chord, chord, pressed ? LB_FLAG : BACK_FLAG, pressed), HoldChord::Disarm);
            QVERIFY(!early.fire(chord));
        }
        HoldChord off;
        QCOMPARE(off.button(0, BACK_FLAG, PLAY_FLAG, true), HoldChord::Pass);
        QCOMPARE(off.button(0, BACK_FLAG, BACK_FLAG, false), HoldChord::Pass);
    }

    void tenBitSdr()
    {
        const auto video = [](bool hdr, bool enabled) {
            return ExtrasVideo::withTenBitSdr({QSize(1920, 1080), 60, 20000, hdr, false, false}, enabled);
        };
        QVERIFY(!video(false, false).hdr && !video(false, false).tenBitSdr);
        QVERIFY(video(false, true).hdr && video(false, true).tenBitSdr);
        QVERIFY(video(true, true).hdr && !video(true, true).tenBitSdr); // Real HDR wins.
        QVERIFY(!ExtrasSettings::get()->tenBitSdr());
    }

    void volume()
    {
        QCOMPARE(int(scaleSample(-1000, 50)), -500);
        QCOMPARE(int(scaleSample(1000, 0)), 0);
        QCOMPARE(int(scaleSample(30000, 200)), 32767);
        QCOMPARE(int(scaleSample(-30000, 200)), -32768);
    }

    void stats()
    {
        BandwidthTracker bandwidth;
        char text[64] = "Video\n";
        ExtrasStats::append(text, sizeof(text), bandwidth);
        QCOMPARE(QString(text), QString("Video\nReceived video peak (10 s): 0.0 Mbps\n"));
        char small[20] = "Video\n";
        ExtrasStats::append(small, sizeof(small), bandwidth);
        QCOMPARE(QString(small), QString("Video\n")); // No partial row.
    }
};

QTEST_GUILESS_MAIN(ExtrasTest)
#include "tst_extras.moc"
