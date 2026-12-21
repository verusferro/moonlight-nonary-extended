// SPDX-License-Identifier: GPL-3.0-or-later
#include "dualsensejack.h"
#include <ControllerDualSense.h>

int DualSenseJack::parse(const uint8_t* report, size_t size)
{
    // Bluetooth starts with a short report 0x01 that has no status byte.
    if (size >= 64 && report[0] == 0x01) return report[54] & ML_DS_AUDIO_STATUS_MASK;
    if (size >= 78 && report[0] == 0x31) return report[55] & ML_DS_AUDIO_STATUS_MASK;
    return -1;
}

#if defined(__linux__) && SDL_VERSION_ATLEAST(2, 24, 0)
#include <cerrno>
#include <chrono>
#include <fcntl.h>
#include <linux/hidraw.h>
#include <sys/ioctl.h>
#include <unistd.h>

std::unique_ptr<DualSenseJack> DualSenseJack::open(SDL_GameController* controller, Changed changed)
{
    const char* path = controller ? SDL_GameControllerPath(controller) : nullptr;
    if (!path) return nullptr;
    const int device = ::open(path, O_RDONLY | O_CLOEXEC | O_NONBLOCK);
    if (device < 0) return nullptr;
    hidraw_devinfo info {};
    // Fails for evdev nodes, which SDL uses when hidraw is not accessible.
    if (ioctl(device, HIDIOCGRAWINFO, &info) < 0 || info.vendor != 0x054c ||
        (info.product != 0x0ce6 && info.product != 0x0df2)) {
        close(device);
        return nullptr;
    }
    return std::make_unique<DualSenseJack>(device, std::move(changed));
}

DualSenseJack::DualSenseJack(int device, Changed changed)
    : m_Device(device), m_Changed(std::move(changed)), m_Worker([this] { run(); }) {}

DualSenseJack::~DualSenseJack()
{
    { std::lock_guard<std::mutex> lock(m_Mutex); m_Stopped = true; }
    m_Wake.notify_all();
    m_Worker.join();
    close(m_Device);
}

void DualSenseJack::run()
{
    // Reports arrive up to 1000 times a second and the kernel keeps the oldest
    // 64. Emptying that queue a few times a second is enough for a plug.
    int reported = -1;
    std::unique_lock<std::mutex> lock(m_Mutex);
    do {
        int status = -1;
        uint8_t report[128];
        ssize_t size;
        while ((size = read(m_Device, report, sizeof(report))) > 0) {
            const int flags = parse(report, size_t(size));
            if (flags >= 0) status = flags;
        }
        if (size == 0 || (errno != EAGAIN && errno != EINTR)) return; // Unplugged.
        if (status >= 0 && status != reported && m_Changed(uint8_t(status))) reported = status;
    } while (!m_Wake.wait_for(lock, std::chrono::milliseconds(250), [this] { return m_Stopped; }));
}
#else
std::unique_ptr<DualSenseJack> DualSenseJack::open(SDL_GameController*, Changed) { return nullptr; }
DualSenseJack::DualSenseJack(int device, Changed changed) : m_Device(device), m_Changed(std::move(changed)) {}
DualSenseJack::~DualSenseJack() {}
void DualSenseJack::run() {}
#endif
