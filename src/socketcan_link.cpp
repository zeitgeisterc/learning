#include "rs3/socketcan_link.h"

#include <linux/can.h>
#include <linux/can/raw.h>
#include <net/if.h>
#include <poll.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>

#include <algorithm>

namespace rs3 {

SocketCanLink::~SocketCanLink() { close(); }

bool SocketCanLink::open(const std::string& ifname) {
    close();

    fd_ = ::socket(PF_CAN, SOCK_RAW, CAN_RAW);
    if (fd_ < 0) return false;

    struct ifreq ifr {};
    std::snprintf(ifr.ifr_name, sizeof(ifr.ifr_name), "%s", ifname.c_str());
    if (::ioctl(fd_, SIOCGIFINDEX, &ifr) < 0) {
        close();
        return false;
    }

    // Only listen to frames coming from the gimbal.
    struct can_filter filter {};
    filter.can_id = kRxId;
    filter.can_mask = CAN_SFF_MASK;
    ::setsockopt(fd_, SOL_CAN_RAW, CAN_RAW_FILTER, &filter, sizeof(filter));

    struct sockaddr_can addr {};
    addr.can_family = AF_CAN;
    addr.can_ifindex = ifr.ifr_ifindex;
    if (::bind(fd_, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) < 0) {
        close();
        return false;
    }
    return true;
}

void SocketCanLink::close() {
    if (fd_ >= 0) {
        ::close(fd_);
        fd_ = -1;
    }
}

bool SocketCanLink::send(const uint8_t* data, std::size_t len) {
    if (fd_ < 0) return false;

    std::size_t off = 0;
    while (off < len) {
        struct can_frame frame {};
        frame.can_id = kTxId;
        frame.can_dlc = static_cast<__u8>(std::min<std::size_t>(8, len - off));
        ::memcpy(frame.data, data + off, frame.can_dlc);
        if (::write(fd_, &frame, sizeof(frame)) != static_cast<ssize_t>(sizeof(frame)))
            return false;
        off += frame.can_dlc;
    }
    return true;
}

int SocketCanLink::receive(uint8_t* buf, std::size_t maxLen, int timeoutMs) {
    if (fd_ < 0) return -1;

    struct pollfd pfd {};
    pfd.fd = fd_;
    pfd.events = POLLIN;
    const int rc = ::poll(&pfd, 1, timeoutMs);
    if (rc < 0) return -1;
    if (rc == 0) return 0;

    std::size_t total = 0;
    // Drain everything currently queued without blocking again.
    while (total + 8 <= maxLen) {
        struct can_frame frame {};
        const ssize_t n = ::recv(fd_, &frame, sizeof(frame), MSG_DONTWAIT);
        if (n != static_cast<ssize_t>(sizeof(frame))) break;
        ::memcpy(buf + total, frame.data, frame.can_dlc);
        total += frame.can_dlc;
    }
    return static_cast<int>(total);
}

}  // namespace rs3
