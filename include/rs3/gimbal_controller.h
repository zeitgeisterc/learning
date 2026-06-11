#pragma once
//
// High-level controller for a DJI RS 3 Pro handheld gimbal driven from a
// PC through the DJI R SDK (CmdSet 0x0E).
//
// Frames of reference
// -------------------
// The gimbal's absolute yaw is measured from its own mechanical zero
// (the recenter position). This class assumes that zero is aligned with
// the carrying platform's forward axis, so:
//
//   gimbal yaw (absolute) = bearing-to-target - platform heading
//
// The platform attitude (heading/pitch/roll) is supplied by the caller
// as parameters — e.g. from an external GNSS/INS unit.
//

#include <cstdint>
#include <memory>
#include <optional>

#include "rs3/geo.h"
#include "rs3/link.h"
#include "rs3/protocol.h"

namespace rs3 {

// Platform (vehicle/tripod) attitude in degrees. Heading is clockwise
// from true north; pitch is positive up; roll positive right-side down.
struct Attitude {
    double headingDeg = 0.0;
    double pitchDeg = 0.0;
    double rollDeg = 0.0;
};

// Gimbal joint angles in degrees as reported/commanded over the R SDK.
struct GimbalAngles {
    double yawDeg = 0.0;
    double rollDeg = 0.0;
    double pitchDeg = 0.0;
};

class GimbalController {
public:
    // The controller does not own the link's connection lifecycle beyond
    // using it; open the link before calling any command.
    explicit GimbalController(std::shared_ptr<Link> link);

    // --- Low-level R SDK commands -------------------------------------

    // Position control (CmdSet 0x0E, CmdID 0x00).
    // Angles are clamped to ±180°, resolution 0.1°. `absolute` selects
    // absolute (recenter-referenced) vs relative movement; `timeSec` is
    // the time the gimbal takes to reach the target (0.1 s resolution,
    // max 25.5 s).
    bool setPosition(const GimbalAngles& target, bool absolute, double timeSec);

    // Speed control (CmdSet 0x0E, CmdID 0x01), in degrees per second
    // (resolution 0.1°/s). Send zeros to stop.
    bool setSpeed(double yawDps, double rollDps, double pitchDps);

    // Queries the current gimbal attitude (CmdSet 0x0E, CmdID 0x02).
    std::optional<GimbalAngles> getAttitude(int timeoutMs = 500);

    // --- GPS pointing ---------------------------------------------------

    // Points the camera at `target`, given the gimbal's own GPS position
    // and the platform attitude (parameters, e.g. from an external INS).
    //
    // Computes the great-circle bearing from `self` to `target`, converts
    // it into a gimbal-frame absolute yaw using the platform heading, and
    // optionally sets pitch from the altitude difference.
    //
    // Returns the commanded angles, or std::nullopt if sending failed.
    std::optional<GimbalAngles> pointAtGps(const GpsPosition& self,
                                           const Attitude& platform,
                                           const GpsPosition& target,
                                           double timeSec = 1.0,
                                           bool controlPitch = true);

    // Computes the same gimbal-frame command without sending it
    // (useful for testing and for feeding other control loops).
    static GimbalAngles computePointing(const GpsPosition& self,
                                        const Attitude& platform,
                                        const GpsPosition& target,
                                        bool controlPitch = true);

private:
    bool sendCommand(uint8_t cmdId, const std::vector<uint8_t>& payload);
    std::optional<Frame> waitReply(uint8_t cmdId, uint16_t seq, int timeoutMs);

    std::shared_ptr<Link> link_;
    FrameParser parser_;
    uint16_t seq_ = 0;
    uint16_t lastSeq_ = 0;
};

}  // namespace rs3
