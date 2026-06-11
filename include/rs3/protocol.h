#pragma once
//
// DJI R SDK (Ronin SDK) frame encoder / decoder.
//
// Frame layout (all multi-byte fields little-endian):
//
//   offset size  field
//   ------ ----  -----------------------------------------------
//   0      1     SOF, always 0xAA
//   1      2     Ver/Length: bits[9:0] = total frame length,
//                bits[15:10] = version (0)
//   3      1     CmdType: bit5 = 0 command frame / 1 reply frame,
//                low bits = reply policy (0 = reply required)
//   4      1     ENC: encryption, 0 = none
//   5      3     RES: reserved, 0
//   8      2     SEQ: sequence number
//   10     2     CRC-16 of bytes [0..9]
//   12     1     CmdSet
//   13     1     CmdID
//   14     n     payload
//   14+n   4     CRC-32 of bytes [0..13+n]
//

#include <cstdint>
#include <optional>
#include <vector>

namespace rs3 {

constexpr uint8_t kSof = 0xAA;
constexpr uint8_t kCmdTypeReplyBit = 0x20;

// Gimbal command set used by the RS 2 / RS 3 / RS 3 Pro handheld gimbals.
constexpr uint8_t kCmdSetGimbal = 0x0E;
constexpr uint8_t kCmdIdPosition = 0x00;  // handheld gimbal position control
constexpr uint8_t kCmdIdSpeed = 0x01;     // handheld gimbal speed control
constexpr uint8_t kCmdIdGetInfo = 0x02;   // get gimbal attitude information

struct Frame {
    uint8_t cmdType = 0;
    uint16_t seq = 0;
    uint8_t cmdSet = 0;
    uint8_t cmdId = 0;
    std::vector<uint8_t> payload;

    bool isReply() const { return (cmdType & kCmdTypeReplyBit) != 0; }
};

// Builds a complete wire frame (header + data + checksums).
std::vector<uint8_t> encodeFrame(const Frame& frame);

// Incremental parser: feed raw bytes from the link, pop complete frames.
// Bytes failing checksum validation are discarded by resynchronizing on
// the next SOF.
class FrameParser {
public:
    void feed(const uint8_t* data, std::size_t len);

    // Returns the next fully validated frame, or std::nullopt.
    std::optional<Frame> next();

private:
    std::vector<uint8_t> buf_;
};

}  // namespace rs3
