// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "streaming/bandwidth.h"
#include <cstdio>
#include <cstring>

namespace ExtrasStats {
// Adds our rows below the detailed statistics. Leaves the text alone when they do not fit.
inline void append(char* text, size_t size, BandwidthTracker& bandwidth)
{
    const size_t used = strlen(text);
    const int length = snprintf(text + used, size - used, "Received video peak (%u s): %.1f Mbps\n",
                                bandwidth.GetWindowSeconds(), bandwidth.GetPeakMbps());
    if (length < 0 || size_t(length) >= size - used) text[used] = 0;
}
}
