// EWEADN (前行者) keyboards on the Compx 05AC:024F 2.4 GHz receiver.
//
// Tested on a 前行者 Z87 (receiver 05AC:024F, product string "2.4G Wireless Receiver",
// manufacturer "Compx", 2026-12-18). The receiver exposes two vendor collections:
//
//   FF02:0002  command channel, 20-byte input and output reports (report id 0x13 + 19 payload
//              bytes). Framing, checked with a read-only probe:
//                request  [cmd, b1..b6, checksum] zero-padded to 19 bytes,
//                         checksum = (report id 0x13 + sum of the command bytes) & 0xFF
//                reply    [cmd][packets][index][length][payload ...][checksum]
//                         checksum = (report id 0x13 + sum of the 18 bytes before it) & 0xFF
//              0x05 answers with the device UUID (03 00 00 00 00 34 on the test unit) and version,
//              0x41/0x42/0x43/0x44/0x49 with key map, lighting, macro and profile blocks. The 0x4A
//              power command of the vendor's M80 web driver is NOT implemented by this receiver,
//              and the unsolicited [0x0A][0x01][0x00][0x04][0x02][online] status frames only
//              arrive when the keyboard connects or wakes, so neither can be polled.
//   FF04:0002  status block, one 8-byte feature report (report id 0x06 + 7 payload bytes). Reading
//              it with HidD_GetFeature needs no write; writing a command to it only echoes that
//              command back in payload[0], so this driver never writes to the device.
//
// Feature report 0x06 payload on the test unit:  00 02 64 64 64 35 C5
//   [0] echo of the last command written to the report (0x00 when nobody wrote)
//   [1] 0x02   [2] 0x64   [3] 0x64   [4] 0x64   [5] 0x35   [6] 0xC5 (constant)
//
// The battery byte is inferred, not proven. The block carries three 100s and a 53, and this driver
// reads payload[2] (the first 100) because that is where the vendor's own 2.4 GHz dongle status
// block keeps the keyboard level once the echo byte is accounted for (see rongyuan.cpp, command
// 0xF7: r[0] canRead, r[1] keyboard level). Evidence for it: the block never changed while the
// keyboard slept, woke, or charged for ten minutes, which is what a full battery looks like, and
// payload[5] (53) is the only other value in range. If the widget ever shows a level that does not
// match the keyboard (its own indicator, the official app, or the same keyboard over Bluetooth,
// where Windows shows the level), change kBatteryOffset to 5 and rebuild.
#include "drivers.h"

namespace {

constexpr USHORT kVid = 0x05AC;
constexpr USHORT kPid = 0x024F;
constexpr BYTE   kFeatureReportId = 0x06;
constexpr int    kFeatureLen = 8;     // report id + 7 payload bytes
constexpr int    kBatteryOffset = 2;  // payload index of the keyboard level, see the note above

}  // namespace

void PollEweadn(PollContext& ctx) {
    if (ctx.IsClaimed(kVid, kPid)) return;

    // The status block lives on FF04:0002. The command channel (FF02:0002, 20-byte reports) has to
    // be there as well, so a different keyboard behind the same 05AC:024F dongle id - the SONiX
    // ones PollSonix handles, FF60:0061 with 33-byte reports - is never claimed here.
    auto status = ctx.Find(kVid, kPid, [](const HidColl& c) {
        return c.page() == 0xFF04 && c.usage() == 0x0002 && c.featLen() == kFeatureLen;
    });
    if (status.empty()) return;
    auto commands = ctx.Find(kVid, kPid, [](const HidColl& c) {
        return c.page() == 0xFF02 && c.usage() == 0x0002 && c.inLen() == 20 && c.outLen() == 20;
    });
    if (commands.empty()) return;

    int percent = -1;
    for (const HidColl* c : status) {
        HidDev d;
        if (!d.OpenFeatureOnly(*c)) continue;
        std::vector<BYTE> resp;
        if (!d.GetFeature(kFeatureReportId, resp)) continue;
        if (resp.size() < (size_t)(1 + kBatteryOffset + 1)) continue;
        int level = resp[1 + kBatteryOffset];
        if (level > 100) continue;
        percent = level;
        break;
    }
    if (percent < 0) return;

    DeviceStatus s;
    s.key = L"eweadn:" + Hex4(kVid) + L":" + Hex4(kPid);
    s.name = L"EWEADN keyboard";
    s.kind = DeviceKind::Keyboard;
    s.via = L"2.4 GHz receiver";
    // 0 means the receiver has no level for the keyboard (switched off or not paired yet), the
    // same convention the SONiX driver uses; a real 0% would look identical, so it is hidden.
    s.connected = percent >= 1;
    if (s.connected) s.percent = percent;
    s.graceSec = 1800;  // keep the last value while a sleeping keyboard stops answering
    ctx.Add(s, kVid, kPid);
}
