#pragma once
//
// Linux SocketCAN transport for the DJI R SDK.
//
// The R SDK byte stream is segmented into classic CAN frames of up to
// 8 bytes. The PC transmits with CAN ID 0x223 and the gimbal answers
// with CAN ID 0x222.
//

#include <string>

#include "rs3/link.h"

namespace rs3 {

class SocketCanLink : public Link {
public:
    static constexpr uint32_t kTxId = 0x223;
    static constexpr uint32_t kRxId = 0x222;

    SocketCanLink() = default;
    ~SocketCanLink() override;

    SocketCanLink(const SocketCanLink&) = delete;
    SocketCanLink& operator=(const SocketCanLink&) = delete;

    // ifname: CAN interface name, e.g. "can0".
    bool open(const std::string& ifname);
    void close();
    bool isOpen() const { return fd_ >= 0; }

    bool send(const uint8_t* data, std::size_t len) override;
    int receive(uint8_t* buf, std::size_t maxLen, int timeoutMs) override;

private:
    int fd_ = -1;
};

}  // namespace rs3
