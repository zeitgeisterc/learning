#include "rs3/protocol.h"

#include "rs3/crc.h"

namespace rs3 {

namespace {
constexpr std::size_t kHeaderLen = 12;  // SOF .. CRC-16
constexpr std::size_t kCrc32Len = 4;
constexpr std::size_t kMinFrameLen = kHeaderLen + 2 + kCrc32Len;  // + CmdSet/CmdID
constexpr std::size_t kMaxFrameLen = 0x3FF;  // 10-bit length field
}  // namespace

std::vector<uint8_t> encodeFrame(const Frame& frame) {
    const std::size_t total = kMinFrameLen + frame.payload.size();
    std::vector<uint8_t> out;
    out.reserve(total);

    out.push_back(kSof);
    const uint16_t verLength = static_cast<uint16_t>(total & 0x3FF);  // version 0
    out.push_back(static_cast<uint8_t>(verLength & 0xFF));
    out.push_back(static_cast<uint8_t>(verLength >> 8));
    out.push_back(frame.cmdType);
    out.push_back(0x00);  // ENC: no encryption
    out.push_back(0x00);  // RES
    out.push_back(0x00);
    out.push_back(0x00);
    out.push_back(static_cast<uint8_t>(frame.seq & 0xFF));
    out.push_back(static_cast<uint8_t>(frame.seq >> 8));

    const uint16_t hcrc = crc16(out.data(), out.size());
    out.push_back(static_cast<uint8_t>(hcrc & 0xFF));
    out.push_back(static_cast<uint8_t>(hcrc >> 8));

    out.push_back(frame.cmdSet);
    out.push_back(frame.cmdId);
    out.insert(out.end(), frame.payload.begin(), frame.payload.end());

    const uint32_t fcrc = crc32(out.data(), out.size());
    out.push_back(static_cast<uint8_t>(fcrc & 0xFF));
    out.push_back(static_cast<uint8_t>((fcrc >> 8) & 0xFF));
    out.push_back(static_cast<uint8_t>((fcrc >> 16) & 0xFF));
    out.push_back(static_cast<uint8_t>(fcrc >> 24));
    return out;
}

void FrameParser::feed(const uint8_t* data, std::size_t len) {
    buf_.insert(buf_.end(), data, data + len);
}

std::optional<Frame> FrameParser::next() {
    while (true) {
        // Resynchronize on SOF.
        std::size_t start = 0;
        while (start < buf_.size() && buf_[start] != kSof) ++start;
        if (start > 0) buf_.erase(buf_.begin(), buf_.begin() + start);

        if (buf_.size() < kHeaderLen) return std::nullopt;

        const std::size_t frameLen =
            (static_cast<std::size_t>(buf_[1]) | (static_cast<std::size_t>(buf_[2]) << 8)) & 0x3FF;
        const uint16_t hcrc =
            static_cast<uint16_t>(buf_[10]) | (static_cast<uint16_t>(buf_[11]) << 8);

        if (frameLen < kMinFrameLen || frameLen > kMaxFrameLen ||
            crc16(buf_.data(), 10) != hcrc) {
            buf_.erase(buf_.begin());  // bad header: skip this SOF byte
            continue;
        }
        if (buf_.size() < frameLen) return std::nullopt;

        const uint32_t fcrc = static_cast<uint32_t>(buf_[frameLen - 4]) |
                              (static_cast<uint32_t>(buf_[frameLen - 3]) << 8) |
                              (static_cast<uint32_t>(buf_[frameLen - 2]) << 16) |
                              (static_cast<uint32_t>(buf_[frameLen - 1]) << 24);
        if (crc32(buf_.data(), frameLen - kCrc32Len) != fcrc) {
            buf_.erase(buf_.begin());
            continue;
        }

        Frame f;
        f.cmdType = buf_[3];
        f.seq = static_cast<uint16_t>(buf_[8]) | (static_cast<uint16_t>(buf_[9]) << 8);
        f.cmdSet = buf_[12];
        f.cmdId = buf_[13];
        f.payload.assign(buf_.begin() + 14, buf_.begin() + (frameLen - kCrc32Len));
        buf_.erase(buf_.begin(), buf_.begin() + frameLen);
        return f;
    }
}

}  // namespace rs3
