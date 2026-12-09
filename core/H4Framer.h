// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace fyt::bluetooth {

enum class H4Type : std::uint8_t {
    kCommand = 0x01,
    kAcl = 0x02,
    kSco = 0x03,
    kEvent = 0x04,
    kIso = 0x05,
};

struct H4Packet {
    H4Type type;
    // HCI packet bytes without the one-byte H4 type, matching the AIDL callback/send methods.
    std::vector<std::uint8_t> payload;
};

enum class H4Status {
    kOk,
    kInvalidType,
};

struct H4FeedResult {
    H4Status status = H4Status::kOk;
    std::vector<H4Packet> packets;
};

enum class H4Direction {
    kAny,
    kControllerToHost,
};

class H4Framer {
  public:
    explicit H4Framer(H4Direction direction) : direction_(direction) {}
    H4FeedResult Feed(const std::uint8_t* data, std::size_t size);
    H4FeedResult Feed(const std::vector<std::uint8_t>& data) {
        return Feed(data.data(), data.size());
    }
    void Reset();
    std::size_t bufferedBytes() const { return buffer_.size(); }

  private:
    const H4Direction direction_;
    bool failed_ = false;
    std::vector<std::uint8_t> buffer_;
};

}  // namespace fyt::bluetooth
