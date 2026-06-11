//
// Example: point the RS 3 Pro at a GPS target from the PC.
//
// Usage:
//   point_to_gps <can-if> <self-lat> <self-lon> <self-alt>
//                <heading> <pitch> <roll>
//                <target-lat> <target-lon> <target-alt>
//
//   sudo ip link set can0 up type can bitrate 1000000
//   ./point_to_gps can0 37.5665 126.9780 30  90 0 0  37.5700 126.9820 60
//
#include <cstdio>
#include <cstdlib>
#include <memory>

#include "rs3/gimbal_controller.h"
#include "rs3/socketcan_link.h"

int main(int argc, char** argv) {
    if (argc != 11) {
        std::fprintf(stderr,
                     "usage: %s <can-if> <self-lat> <self-lon> <self-alt> "
                     "<heading> <pitch> <roll> <target-lat> <target-lon> "
                     "<target-alt>\n",
                     argv[0]);
        return 1;
    }

    auto link = std::make_shared<rs3::SocketCanLink>();
    if (!link->open(argv[1])) {
        std::fprintf(stderr, "failed to open CAN interface '%s'\n", argv[1]);
        return 1;
    }

    rs3::GpsPosition self{std::atof(argv[2]), std::atof(argv[3]), std::atof(argv[4])};
    rs3::Attitude platform{std::atof(argv[5]), std::atof(argv[6]), std::atof(argv[7])};
    rs3::GpsPosition target{std::atof(argv[8]), std::atof(argv[9]), std::atof(argv[10])};

    rs3::GimbalController gimbal(link);

    if (auto current = gimbal.getAttitude()) {
        std::printf("current gimbal attitude: yaw=%.1f roll=%.1f pitch=%.1f\n",
                    current->yawDeg, current->rollDeg, current->pitchDeg);
    } else {
        std::fprintf(stderr, "warning: no attitude reply from gimbal\n");
    }

    const auto cmd = gimbal.pointAtGps(self, platform, target, /*timeSec=*/1.0);
    if (!cmd) {
        std::fprintf(stderr, "failed to send pointing command\n");
        return 1;
    }
    std::printf("commanded gimbal angles: yaw=%.1f pitch=%.1f (bearing-based)\n",
                cmd->yawDeg, cmd->pitchDeg);
    return 0;
}
