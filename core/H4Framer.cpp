// SPDX-License-Identifier: Apache-2.0
#include "H4Framer.h"

#include <algorithm>
#include <optional>

namespace fyt::bluetooth {
namespace {

struct PacketSize {
    H4Type type;
    std::size_t total_bytes;
};

std::optional<PacketSize> GetPacketSize(const std::uint8_t* bytes, std::size_t size,
                                        H4Direction direction, bool* invalid_type) {
    *invalid_type = false;
    if (size == 0U) {
        return std::nullopt;
    }

    const auto type = static_cast<H4Type>(bytes[0]);
    if (direction == H4Direction::kControllerToHost && type == H4Type::kCommand) {
        *invalid_type = true;
        return std::nullopt;
    }
    std::size_t header_bytes = 0;
    switch (type) {
        case H4Type::kCommand:
            header_bytes = 3;
            break;
        case H4Type::kAcl:
        case H4Type::kIso:
            header_bytes = 4;
            break;
        case H4Type::kSco:
            header_bytes = 3;
            break;
        case H4Type::kEvent:
            header_bytes = 2;
            break;
        default:
            *invalid_type = true;
            return std::nullopt;
    }

    if (size < 1U + header_bytes) {
        return std::nullopt;
    }

    std::size_t body_bytes = 0;
    switch (type) {
        case H4Type::kCommand:
            body_bytes = bytes[3];
            break;
        case H4Type::kAcl:
            body_bytes = static_cast<std::size_t>(bytes[3]) |
                         (static_cast<std::size_t>(bytes[4]) << 8U);
            break;
        case H4Type::kSco:
            body_bytes = bytes[3];
            break;
        case H4Type::kEvent:
            body_bytes = bytes[2];
            break;
        case H4Type::kIso:
            body_bytes = (static_cast<std::size_t>(bytes[3]) |
                          (static_cast<std::size_t>(bytes[4]) << 8U)) &
                         0x3fffU;
            break;
    }
    return PacketSize{type, 1U + header_bytes + body_bytes};
}

}  // namespace

H4FeedResult H4Framer::Feed(const std::uint8_t* data, std::size_t size) {
    H4FeedResult result;
    if (failed_) {
        result.status = H4Status::kInvalidType;
        return result;
    }
    if (size != 0U) {
        buffer_.insert(buffer_.end(), data, data + size);
    }

    std::size_t consumed = 0;
    while (consumed < buffer_.size()) {
        const std::uint8_t* pending = buffer_.data() + consumed;
        const std::size_t pending_size = buffer_.size() - consumed;
        bool invalid_type = false;
        const std::optional<PacketSize> packet_size =
                GetPacketSize(pending, pending_size, direction_, &invalid_type);
        if (invalid_type) {
            buffer_.clear();
            failed_ = true;
            result.status = H4Status::kInvalidType;
            return result;
        }
        if (!packet_size.has_value() || pending_size < packet_size->total_bytes) {
            break;
        }

        H4Packet packet{packet_size->type, {}};
        packet.payload.assign(pending + 1, pending + packet_size->total_bytes);
        result.packets.push_back(std::move(packet));
        consumed += packet_size->total_bytes;
    }

    if (consumed != 0U) {
        buffer_.erase(buffer_.begin(), buffer_.begin() + static_cast<std::ptrdiff_t>(consumed));
    }
    return result;
}

void H4Framer::Reset() {
    buffer_.clear();
    failed_ = false;
}

}  // namespace fyt::bluetooth
