// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "SDL_compat.h"
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>

// Watches the 3.5 mm jack and mute state in the controller's input reports.
// SDL does not expose them. Linux delivers every report to each hidraw reader,
// so a second handle does not take input away from SDL.
class DualSenseJack {
public:
    // Called on the watcher thread with ML_DS_AUDIO_* flags: once for the first
    // state, then on changes. Return false to be called again with that state.
    using Changed = std::function<bool(uint8_t flags)>;

    // Returns null when the controller is not a DualSense or cannot be opened.
    static std::unique_ptr<DualSenseJack> open(SDL_GameController* controller, Changed changed);

    // Takes ownership of a nonblocking descriptor.
    DualSenseJack(int device, Changed changed);
    ~DualSenseJack();

    // ML_DS_AUDIO_* flags of a full USB or Bluetooth input report, otherwise -1.
    static int parse(const uint8_t* report, size_t size);

private:
    void run();

    const int m_Device;
    const Changed m_Changed;
    std::mutex m_Mutex;
    std::condition_variable m_Wake;
    bool m_Stopped = false;
    std::thread m_Worker;
};
