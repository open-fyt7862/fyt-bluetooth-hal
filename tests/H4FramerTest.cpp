// SPDX-License-Identifier: Apache-2.0
#include "H4Framer.h"

#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

namespace {

int failures = 0;

void Check(bool condition, const std::string& name) {
    if (!condition) {
        std::cerr << "FAIL: " << name << '\n';
        ++failures;
    }
}

void TestEventEverySplit() {
    const std::vector<std::uint8_t> wire = {0x04, 0x0e, 0x03, 0x01, 0x03, 0x0c};
    for (std::size_t split = 0; split <= wire.size(); ++split) {
        fyt::bluetooth::H4Framer framer(fyt::bluetooth::H4Direction::kControllerToHost);
        const auto first = framer.Feed(wire.data(), split);
        Check(first.status == fyt::bluetooth::H4Status::kOk, "event first status");
        Check(first.packets.empty() == (split < wire.size()), "event first packet count");
        const auto second = framer.Feed(wire.data() + split, wire.size() - split);
        const std::size_t total = first.packets.size() + second.packets.size();
        Check(total == 1U, "event reassembled at split " + std::to_string(split));
        const auto& packet = first.packets.empty() ? second.packets[0] : first.packets[0];
        Check(packet.type == fyt::bluetooth::H4Type::kEvent, "event type");
        Check(packet.payload == std::vector<std::uint8_t>({0x0e, 0x03, 0x01, 0x03, 0x0c}),
              "event payload excludes H4 byte");
        Check(framer.bufferedBytes() == 0U, "event buffer empty");
    }
}

void TestMultiplePacketTypes() {
    fyt::bluetooth::H4Framer framer(fyt::bluetooth::H4Direction::kAny);
    const std::vector<std::uint8_t> wire = {
            0x01, 0x03, 0x0c, 0x00,              // command
            0x02, 0x01, 0x20, 0x02, 0x00, 0xaa, 0xbb,  // ACL
            0x03, 0x01, 0x00, 0x01, 0xcc,        // SCO
            0x04, 0x0f, 0x00,                    // event
            0x05, 0x01, 0x00, 0x02, 0xc0, 0xdd, 0xee,  // ISO, top length bits ignored
    };
    const auto result = framer.Feed(wire);
    Check(result.status == fyt::bluetooth::H4Status::kOk, "all types status");
    Check(result.packets.size() == 5U, "all types parsed");
    Check(result.packets[0].type == fyt::bluetooth::H4Type::kCommand, "command type");
    Check(result.packets[1].payload.back() == 0xbb, "ACL body");
    Check(result.packets[2].payload.back() == 0xcc, "SCO body");
    Check(result.packets[3].payload == std::vector<std::uint8_t>({0x0f, 0x00}), "zero event body");
    Check(result.packets[4].payload.size() == 6U, "ISO length mask");
    Check(framer.bufferedBytes() == 0U, "all types buffer empty");
}

void TestByteAtATime() {
    fyt::bluetooth::H4Framer framer(fyt::bluetooth::H4Direction::kControllerToHost);
    const std::vector<std::uint8_t> wire = {0x02, 0x01, 0x20, 0x03, 0x00, 0x10, 0x11, 0x12};
    std::vector<fyt::bluetooth::H4Packet> packets;
    for (const std::uint8_t byte : wire) {
        const auto result = framer.Feed(&byte, 1U);
        packets.insert(packets.end(), result.packets.begin(), result.packets.end());
    }
    Check(packets.size() == 1U, "byte-at-a-time one packet");
    Check(packets[0].payload == std::vector<std::uint8_t>({0x01, 0x20, 0x03, 0x00, 0x10, 0x11, 0x12}),
          "byte-at-a-time payload");
}

void TestInvalidTypeIsStickyUntilReset() {
    fyt::bluetooth::H4Framer framer(fyt::bluetooth::H4Direction::kControllerToHost);
    const auto invalid = framer.Feed(std::vector<std::uint8_t>({0x00, 0x04, 0x0f, 0x00}));
    Check(invalid.status == fyt::bluetooth::H4Status::kInvalidType, "invalid type reported");
    Check(invalid.packets.empty(), "invalid batch emits no packet");
    Check(framer.bufferedBytes() == 0U, "invalid type clears buffer");

    const auto still_failed = framer.Feed(std::vector<std::uint8_t>({0x04, 0x0f, 0x00}));
    Check(still_failed.status == fyt::bluetooth::H4Status::kInvalidType,
          "framer stays failed after desync");
    Check(still_failed.packets.empty(), "failed framer cannot parse mid-stream bytes");

    framer.Reset();
    const auto recovered = framer.Feed(std::vector<std::uint8_t>({0x04, 0x0f, 0x00}));
    Check(recovered.status == fyt::bluetooth::H4Status::kOk, "reset clears sticky error");
    Check(recovered.packets.size() == 1U, "explicit reset permits recovery");
}

void TestControllerDirectionRejectsCommand() {
    fyt::bluetooth::H4Framer framer(fyt::bluetooth::H4Direction::kControllerToHost);
    const auto result = framer.Feed(std::vector<std::uint8_t>({0x01, 0x03, 0x0c, 0x00}));
    Check(result.status == fyt::bluetooth::H4Status::kInvalidType,
          "controller-to-host command is rejected");
}

void TestPacketsBeforeFatalByteAreReturned() {
    fyt::bluetooth::H4Framer framer(fyt::bluetooth::H4Direction::kControllerToHost);
    const auto result = framer.Feed(
            std::vector<std::uint8_t>({0x04, 0x10, 0x01, 0x00, 0x00}));
    Check(result.status == fyt::bluetooth::H4Status::kInvalidType, "trailing invalid type reported");
    Check(result.packets.size() == 1U, "hardware error event retained before fatal byte");
    Check(result.packets[0].payload == std::vector<std::uint8_t>({0x10, 0x01, 0x00}),
          "hardware error payload retained");
}

void TestEmptyFeed() {
    fyt::bluetooth::H4Framer framer(fyt::bluetooth::H4Direction::kControllerToHost);
    const auto result = framer.Feed(nullptr, 0U);
    Check(result.status == fyt::bluetooth::H4Status::kOk, "empty status");
    Check(result.packets.empty(), "empty has no packet");
}

}  // namespace

int main() {
    TestEventEverySplit();
    TestMultiplePacketTypes();
    TestByteAtATime();
    TestInvalidTypeIsStickyUntilReset();
    TestControllerDirectionRejectsCommand();
    TestPacketsBeforeFatalByteAreReturned();
    TestEmptyFeed();
    if (failures == 0) {
        std::cout << "PASS: H4Framer\n";
    }
    return failures == 0 ? 0 : 1;
}
