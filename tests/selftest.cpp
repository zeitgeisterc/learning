//
// Hardware-free self test: frame round-trip and GPS pointing math.
//
#include <cassert>
#include <cmath>
#include <cstdio>

#include "rs3/geo.h"
#include "rs3/gimbal_controller.h"
#include "rs3/protocol.h"

static bool near(double a, double b, double tol = 0.2) {
    return std::fabs(a - b) <= tol;
}

int main() {
    using namespace rs3;

    // --- Frame encode -> parse round-trip --------------------------------
    Frame f;
    f.cmdType = 0x00;
    f.seq = 0x1234;
    f.cmdSet = kCmdSetGimbal;
    f.cmdId = kCmdIdPosition;
    f.payload = {0x10, 0x00, 0x00, 0x00, 0x20, 0x00, 0x01, 0x0A};
    const auto wire = encodeFrame(f);
    assert(wire.size() == 18 + f.payload.size());
    assert(wire[0] == kSof);

    FrameParser parser;
    const uint8_t noise[] = {0x00, 0xAA, 0x01};  // leading garbage incl. fake SOF
    parser.feed(noise, sizeof(noise));
    parser.feed(wire.data(), wire.size());
    auto parsed = parser.next();
    assert(parsed.has_value());
    assert(parsed->seq == f.seq);
    assert(parsed->cmdSet == f.cmdSet && parsed->cmdId == f.cmdId);
    assert(parsed->payload == f.payload);
    assert(!parser.next().has_value());

    // --- Bearing / pointing math -----------------------------------------
    // Due north, ~1.1 km away.
    GpsPosition self{37.0000, 127.0000, 0.0};
    GpsPosition north{37.0100, 127.0000, 0.0};
    assert(near(geo::initialBearingDeg(self, north), 0.0));

    // Due east at the equator.
    GpsPosition eq{0.0, 0.0, 0.0};
    GpsPosition east{0.0, 0.0100, 0.0};
    assert(near(geo::initialBearingDeg(eq, east), 90.0));

    // Platform already faces east; target due north -> gimbal yaw -90°.
    Attitude platform{90.0, 0.0, 0.0};
    auto cmd = GimbalController::computePointing(self, platform, north);
    assert(near(cmd.yawDeg, -90.0));
    assert(near(cmd.pitchDeg, 0.0));

    // Target 100 m up at ~1.11 km ground distance -> pitch ≈ atan(100/1111).
    GpsPosition high{37.0100, 127.0000, 100.0};
    cmd = GimbalController::computePointing(self, Attitude{0, 0, 0}, high);
    const double expected =
        std::atan2(100.0, geo::groundDistanceM(self, high)) * 180.0 / M_PI;
    assert(near(cmd.yawDeg, 0.0));
    assert(near(cmd.pitchDeg, expected));

    // Wrap-around: heading 350°, bearing 10° -> shortest turn +20°.
    assert(near(geo::wrapTo180(10.0 - 350.0), 20.0));

    std::puts("selftest: all checks passed");
    return 0;
}
