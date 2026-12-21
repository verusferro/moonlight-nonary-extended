QT = core qml testlib
CONFIG += console testcase c++17 link_pkgconfig
CONFIG -= app_bundle
TARGET = tst_extras
PKGCONFIG += sdl2
INCLUDEPATH += ../../app ../../app/extras ../../moonlight-common-c/moonlight-common-c/src
SOURCES += tst_extras.cpp ../../app/extras/extrassettings.cpp ../../app/streaming/bandwidth.cpp
HEADERS += ../../app/extras/extrassettings.h
