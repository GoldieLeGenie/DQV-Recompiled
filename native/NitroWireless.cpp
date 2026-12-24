#include "NitroWireless.hpp"
#include "ov006/mp/WH.hpp"
#include <algorithm>
#include <array>
#include <cstring>
#include <deque>

namespace pc {
namespace {
// Room for the largest WM callback structure (WMStartScanCallback).
using Reply = std::array<std::uint8_t, 0x100>;

struct Pending {
    unsigned due;
    void (*callback)(void*);
    Reply reply;
};

struct Radio {
    unsigned frame = 0;
    std::deque<Pending> pending;
    void (*indication)(void*) = nullptr;
    void (*parent)(void*) = nullptr;
    unsigned beaconFrames = 12, nextBeacon = 0;
};

Radio& radio() {
    static Radio value;
    return value;
}

unsigned frames(unsigned milliseconds) {
    return std::max(1u, (milliseconds * 60 + 999) / 1000);
}

Reply reply(WMErrCode errcode) {
    Reply value{};
    std::memcpy(value.data() + 2, &errcode, 2);
    return value;
}

template <class T> void field(Reply& value, unsigned offset, T data) {
    std::memcpy(value.data() + offset, &data, sizeof data);
}

WMErrCode queue(void (*callback)(void*), Reply value, unsigned delay = 1) {
    if (callback) {
        radio().pending.push_back({radio().frame + delay, callback, value});
    }
    return WM_ERRCODE_OPERATING;
}
} // namespace

void advanceWireless() {
    auto& r = radio();
    ++r.frame;
    if (r.parent && r.frame >= r.nextBeacon) {
        // A parent reports each beacon it sends (state 2); nobody answers.
        auto value = reply(WM_ERRCODE_SUCCESS);
        field<u16>(value, 8, 2);
        r.pending.push_back({r.frame, r.parent, value});
        r.nextBeacon = r.frame + r.beaconFrames;
    }
    // Callbacks may queue further requests: deliver only those already due.
    for (std::size_t count = r.pending.size(); count && !r.pending.empty(); --count) {
        auto next = r.pending.front();
        r.pending.pop_front();
        if (next.due > r.frame) {
            r.pending.push_back(next);
            continue;
        }
        next.callback(next.reply.data());
    }
}
} // namespace pc

using pc::field;
using pc::queue;
using pc::reply;
extern "C" {
WMErrCode func_0207a138(void (*callback)(void* arg)) {
    pc::radio().indication = callback;
    return WM_ERRCODE_SUCCESS;
}

u16 func_0207a2c8(void) {
    return 0x2082;
} // channels 1, 7 and 13

u16 func_0207a3d4(void) {
    static u16 tgid = 0;
    return ++tgid;
}

int func_0207a2e4(void) {
    return 0;
}

u16 func_0207a344(void) {
    return 200;
}

u16 func_0207a38c(void) {
    return 30;
}

WMErrCode func_0207a41c(void*, void (*callback)(void* arg), u16) {
    auto& r = pc::radio();
    r.pending.clear();
    r.parent = nullptr;
    return queue(callback, reply(WM_ERRCODE_SUCCESS));
}

WMErrCode func_0207a464(void (*callback)(void* arg)) {
    pc::radio().parent = nullptr;
    return queue(callback, reply(WM_ERRCODE_SUCCESS));
}

WMErrCode func_0207a488(void (*callback)(void* arg)) {
    pc::radio().parent = nullptr;
    return queue(callback, reply(WM_ERRCODE_SUCCESS));
}

WMErrCode func_0207a4b0(void (*callback)(void* arg), WMParentParam* param) {
    if (param) {
        pc::radio().beaconFrames = pc::frames(param->beaconPeriod ? param->beaconPeriod : 200);
    }
    return queue(callback, reply(WM_ERRCODE_SUCCESS));
}

WMErrCode func_0207a5ac(void (*callback)(void* arg)) {
    auto& r = pc::radio();
    auto value = reply(WM_ERRCODE_SUCCESS);
    field<u16>(value, 8, WM_STATECODE_PARENT_START);
    r.parent = callback;
    r.nextBeacon = r.frame + 1 + r.beaconFrames;
    return queue(callback, value);
}

WMErrCode func_0207a5b8(void (*callback)(void* arg)) {
    pc::radio().parent = nullptr;
    return queue(callback, reply(WM_ERRCODE_SUCCESS));
}

WMErrCode func_0207a5e0(void (*callback)(void* arg), WMScanParam* param) {
    // The channel is listened to for its whole time; no parent is found (state 4).
    auto value = reply(WM_ERRCODE_SUCCESS);
    field<u16>(value, 8, 4);
    if (param) {
        field<u16>(value, 0x10, param->channel);
    }
    return queue(callback, value, pc::frames(param && param->maxChannelTime ? param->maxChannelTime : 30));
}

WMErrCode func_0207a664(void (*callback)(void* arg)) {
    return queue(callback, reply(WM_ERRCODE_SUCCESS));
}

WMErrCode func_0207a68c(void (*callback)(void* arg), WMBssDesc*, u8*, BOOL, u16) {
    // The parent is out of range: the connection attempt fails.
    return queue(callback, reply(WM_ERRCODE_FAILED), pc::frames(1000));
}

WMErrCode func_0207a710(void (*callback)(void* arg), u16) {
    return queue(callback, reply(WM_ERRCODE_SUCCESS));
}

WMErrCode func_0207a89c(void (*callback)(void* arg), u16*, u16, u16*, u16, u16) {
    auto value = reply(WM_ERRCODE_SUCCESS);
    field<u16>(value, 4, WM_STATECODE_MP_START);
    return queue(callback, value);
}

WMErrCode func_0207a9a4(void (*callback)(void* arg)) {
    return queue(callback, reply(WM_ERRCODE_SUCCESS));
}

WMErrCode func_0207a9ec(WMDataSharingInfo* info, u16, u16, u16, BOOL) {
    if (info) {
        std::memset(info, 0, sizeof *info);
    }
    return WM_ERRCODE_SUCCESS;
}

WMErrCode func_0207abb4(WMDataSharingInfo*) {
    return WM_ERRCODE_SUCCESS;
}

// No partner data ever arrives (7: no data set yet).
WMErrCode func_0207abe8(WMDataSharingInfo*, const u16*, WMDataSet*) {
    return 7;
}

u16* func_0207b1b0(WMDataSharingInfo*, WMDataSet*, u16) {
    return nullptr;
}

WMErrCode func_0207b20c(WMKeySetBuf* buf, u16) {
    if (buf) {
        std::memset(buf, 0, sizeof *buf);
    }
    return WM_ERRCODE_SUCCESS;
}

WMErrCode func_0207b220(WMKeySetBuf*) {
    return WM_ERRCODE_SUCCESS;
}

WMErrCode func_0207b228(void (*callback)(void* arg), u16, const u16*) {
    return queue(callback, reply(WM_ERRCODE_SUCCESS));
}

int func_0207b270(void (*callback)(void* arg), void*, u16, u32, u16, u8) {
    return queue(callback, reply(WM_ERRCODE_SUCCESS));
}

WMErrCode func_0207b2e0(void (*callback)(void* arg), u16, u16, u16 channel, u16 measureTime) {
    // A quiet channel: no traffic measured.
    auto value = reply(WM_ERRCODE_SUCCESS);
    field<u16>(value, 8, channel);
    field<u16>(value, 10, 0);
    return queue(callback, value, pc::frames(measureTime));
}
}
