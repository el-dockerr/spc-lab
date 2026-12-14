#pragma once
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

// CCSDS Space Packet (CCSDS 133.0-B): 6-byte primary header + data field
namespace twin::ccsds {

struct Header {
  bool isTelecommand = false;  // type bit: 0 = telemetry, 1 = telecommand
  uint16_t apid = 0;           // application process ID, 11 bits
  uint16_t seqCount = 0;       // packet sequence count, 14 bits
};

struct Packet {
  Header header;
  std::vector<uint8_t> data;
};

// data must hold at least 1 byte (the standard forbids an empty data field)
inline std::vector<uint8_t> encode(const Header& h, std::span<const uint8_t> data) {
  const uint16_t id = (h.isTelecommand ? 1u << 12 : 0u) | (h.apid & 0x7FFu);  // version 0, no 2nd header
  const uint16_t seq = (0b11u << 14) | (h.seqCount & 0x3FFFu);                // 0b11 = unsegmented
  const uint16_t len = static_cast<uint16_t>(data.size() - 1);
  std::vector<uint8_t> out{static_cast<uint8_t>(id >> 8), static_cast<uint8_t>(id),
                           static_cast<uint8_t>(seq >> 8), static_cast<uint8_t>(seq),
                           static_cast<uint8_t>(len >> 8), static_cast<uint8_t>(len)};
  out.insert(out.end(), data.begin(), data.end());
  return out;
}

inline std::optional<Packet> decode(std::span<const uint8_t> buf) {
  if (buf.size() < 7) return std::nullopt;
  const uint16_t id = static_cast<uint16_t>(buf[0] << 8 | buf[1]);
  const uint16_t seq = static_cast<uint16_t>(buf[2] << 8 | buf[3]);
  const size_t len = static_cast<size_t>(buf[4] << 8 | buf[5]) + 1;
  if ((id >> 13) != 0 || buf.size() != 6 + len) return std::nullopt;  // wrong version or length
  Packet p;
  p.header.isTelecommand = (id >> 12) & 1u;
  p.header.apid = id & 0x7FFu;
  p.header.seqCount = seq & 0x3FFFu;
  p.data.assign(buf.begin() + 6, buf.end());
  return p;
}

}  // namespace twin::ccsds