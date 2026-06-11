#include "rs3/crc.h"

namespace rs3 {

uint16_t crc16(const uint8_t* data, std::size_t len) {
    uint16_t crc = 0x496C;  // DJI R SDK seed
    for (std::size_t i = 0; i < len; ++i) {
        crc ^= data[i];
        for (int b = 0; b < 8; ++b) {
            crc = (crc & 0x0001) ? static_cast<uint16_t>((crc >> 1) ^ 0x8408)
                                 : static_cast<uint16_t>(crc >> 1);
        }
    }
    return crc;
}

uint32_t crc32(const uint8_t* data, std::size_t len) {
    uint32_t crc = 0x564F580A;  // DJI R SDK seed
    for (std::size_t i = 0; i < len; ++i) {
        crc ^= data[i];
        for (int b = 0; b < 8; ++b) {
            crc = (crc & 0x00000001u) ? (crc >> 1) ^ 0xEDB88320u : crc >> 1;
        }
    }
    return crc;
}

}  // namespace rs3
