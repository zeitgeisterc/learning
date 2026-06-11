#include "rs3/gimbal_controller.h"

#include <algorithm>
#include <chrono>
#include <cmath>

namespace rs3 {

namespace {

// ctrl_byte of the position command (CmdID 0x00).
constexpr uint8_t kPosMoveModeAbsolute = 0x01;  // bit0: 0 relative / 1 absolute

// ctrl_byte of the speed command (CmdID 0x01): enable speed control with
// the gimbal's internal smoothing, as used by the official R SDK demo.
constexpr uint8_t kSpeedCtrlDefault = 0x88;

int16_t toDeci(double deg, double limit) {
    deg = std::clamp(deg, -limit, limit);
    return static_cast<int16_t>(std::lround(deg * 10.0));
}

void putI16(std::vector<uint8_t>& v, int16_t value) {
    v.push_back(static_cast<uint8_t>(value & 0xFF));
    v.push_back(static_cast<uint8_t>((value >> 8) & 0xFF));
}

int16_t getI16(const std::vector<uint8_t>& v, std::size_t off) {
    return static_cast<int16_t>(static_cast<uint16_t>(v[off]) |
                                (static_cast<uint16_t>(v[off + 1]) << 8));
}

}  // namespace

GimbalController::GimbalController(std::shared_ptr<Link> link)
    : link_(std::move(link)) {}

bool GimbalController::sendCommand(uint8_t cmdId, const std::vector<uint8_t>& payload) {
    if (!link_) return false;

    Frame frame;
    frame.cmdType = 0x00;  // command frame, reply required
    frame.seq = ++seq_;
    frame.cmdSet = kCmdSetGimbal;
    frame.cmdId = cmdId;
    frame.payload = payload;
    lastSeq_ = frame.seq;

    const std::vector<uint8_t> wire = encodeFrame(frame);
    return link_->send(wire.data(), wire.size());
}

std::optional<Frame> GimbalController::waitReply(uint8_t cmdId, uint16_t seq, int timeoutMs) {
    using clock = std::chrono::steady_clock;
    const auto deadline = clock::now() + std::chrono::milliseconds(timeoutMs);

    uint8_t buf[256];
    while (true) {
        while (auto f = parser_.next()) {
            if (f->isReply() && f->cmdSet == kCmdSetGimbal && f->cmdId == cmdId &&
                f->seq == seq) {
                return f;
            }
        }
        const auto remaining = std::chrono::duration_cast<std::chrono::milliseconds>(
                                   deadline - clock::now())
                                   .count();
        if (remaining <= 0) return std::nullopt;
        const int n = link_->receive(buf, sizeof(buf), static_cast<int>(remaining));
        if (n < 0) return std::nullopt;
        if (n > 0) parser_.feed(buf, static_cast<std::size_t>(n));
    }
}

bool GimbalController::setPosition(const GimbalAngles& target, bool absolute,
                                   double timeSec) {
    std::vector<uint8_t> payload;
    putI16(payload, toDeci(target.yawDeg, 180.0));
    putI16(payload, toDeci(target.rollDeg, 180.0));
    putI16(payload, toDeci(target.pitchDeg, 180.0));
    payload.push_back(absolute ? kPosMoveModeAbsolute : 0x00);
    const double t = std::clamp(timeSec, 0.0, 25.5);
    payload.push_back(static_cast<uint8_t>(std::lround(t * 10.0)));
    return sendCommand(kCmdIdPosition, payload);
}

bool GimbalController::setSpeed(double yawDps, double rollDps, double pitchDps) {
    std::vector<uint8_t> payload;
    putI16(payload, toDeci(yawDps, 360.0));
    putI16(payload, toDeci(rollDps, 360.0));
    putI16(payload, toDeci(pitchDps, 360.0));
    payload.push_back(kSpeedCtrlDefault);
    return sendCommand(kCmdIdSpeed, payload);
}

std::optional<GimbalAngles> GimbalController::getAttitude(int timeoutMs) {
    // ctrl_byte 0x01: request the current attitude once.
    if (!sendCommand(kCmdIdGetInfo, {0x01})) return std::nullopt;

    const auto reply = waitReply(kCmdIdGetInfo, lastSeq_, timeoutMs);
    // Reply payload: ret_code(1) + yaw(2) + roll(2) + pitch(2), 0.1°.
    if (!reply || reply->payload.size() < 7 || reply->payload[0] != 0x00)
        return std::nullopt;

    GimbalAngles a;
    a.yawDeg = getI16(reply->payload, 1) / 10.0;
    a.rollDeg = getI16(reply->payload, 3) / 10.0;
    a.pitchDeg = getI16(reply->payload, 5) / 10.0;
    return a;
}

GimbalAngles GimbalController::computePointing(const GpsPosition& self,
                                               const Attitude& platform,
                                               const GpsPosition& target,
                                               bool controlPitch) {
    const double bearing = geo::initialBearingDeg(self, target);

    GimbalAngles cmd;
    // Yaw needed in the gimbal frame: how far to turn from the platform's
    // forward axis (= gimbal mechanical zero) to face the target bearing.
    cmd.yawDeg = geo::wrapTo180(bearing - platform.headingDeg);
    cmd.rollDeg = 0.0;
    cmd.pitchDeg = controlPitch
                       ? geo::wrapTo180(geo::elevationDeg(self, target) -
                                        platform.pitchDeg)
                       : 0.0;
    return cmd;
}

std::optional<GimbalAngles> GimbalController::pointAtGps(const GpsPosition& self,
                                                         const Attitude& platform,
                                                         const GpsPosition& target,
                                                         double timeSec,
                                                         bool controlPitch) {
    const GimbalAngles cmd = computePointing(self, platform, target, controlPitch);
    if (!setPosition(cmd, /*absolute=*/true, timeSec)) return std::nullopt;
    return cmd;
}

}  // namespace rs3
