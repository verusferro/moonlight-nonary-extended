// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "settings/streamingpreferences.h"

namespace ExtrasVideo {
// 10-bit SDR negotiates the same codecs as HDR. The host is told to stay in SDR. Real HDR wins.
inline StreamingPreferences::StreamVideoSettings withTenBitSdr(StreamingPreferences::StreamVideoSettings video, bool enabled)
{
    video.tenBitSdr = enabled && !video.hdr;
    video.hdr |= video.tenBitSdr;
    return video;
}
}
