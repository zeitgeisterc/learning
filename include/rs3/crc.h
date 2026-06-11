#pragma once
//
// DJI R SDK checksum routines.
//
// The DJI R SDK frame uses two checksums:
//   - CRC-16 over the frame header (SOF .. SEQ), reflected CCITT polynomial
//     (0x8408) with the DJI seed 0x496C.
//   - CRC-32 over the whole frame except the trailing CRC-32 itself,
//     reflected polynomial 0xEDB88320 with the DJI seed 0x564F580A.
//

#include <cstddef>
#include <cstdint>

namespace rs3 {

uint16_t crc16(const uint8_t* data, std::size_t len);
uint32_t crc32(const uint8_t* data, std::size_t len);

}  // namespace rs3
