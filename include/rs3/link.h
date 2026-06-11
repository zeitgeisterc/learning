#pragma once
//
// Transport abstraction between the PC and the gimbal.
//
// The RS 3 Pro is driven over CAN bus (1 Mbit/s) through its focus-motor
// (RSS) port, typically via a USB-CAN adapter. SocketCanLink covers Linux
// adapters exposed through SocketCAN (slcan / gs_usb / candleLight, ...).
// Implement this interface for other transports (e.g. a vendor serial
// protocol) if needed.
//

#include <cstddef>
#include <cstdint>

namespace rs3 {

class Link {
public:
    virtual ~Link() = default;

    // Sends a complete R SDK frame (chunked by the transport as needed).
    virtual bool send(const uint8_t* data, std::size_t len) = 0;

    // Reads available raw bytes, waiting at most timeoutMs.
    // Returns the number of bytes written to buf, 0 on timeout, -1 on error.
    virtual int receive(uint8_t* buf, std::size_t maxLen, int timeoutMs) = 0;
};

}  // namespace rs3
