#include "value_access_protocol.hpp"

#include <cstdint>
#include <iostream>
#include <limits>

int main() {
    unsigned char data[8]{};
    write_le<uint16_t>(0x1234, data + 1);

    using Stage = odrive_can::SdoResponseStage;
    using Kind = odrive_can::SdoResponseKind;
    struct ResponseCase {
        const char* name;
        uint8_t length;
        uint16_t endpoint;
        Stage stage;
        uint32_t data_type;
        Kind expected;
    };

    const ResponseCase cases[] = {
        {"short write acknowledgement", 4, 0x1234, Stage::waiting_for_write_ack, 2, Kind::write_acknowledgement},
        {"padded write acknowledgement", 8, 0x1234, Stage::waiting_for_write_ack, 2, Kind::write_acknowledgement},
        {"acknowledgement is not a value", 4, 0x1234, Stage::waiting_for_read_value, 2, Kind::ignore},
        {"acknowledgement already consumed", 8, 0x1234, Stage::write_ack_received, 2, Kind::ignore},
        {"int32 value", 8, 0x1234, Stage::waiting_for_read_value, 2, Kind::value},
        {"short int32 value", 7, 0x1234, Stage::waiting_for_read_value, 2, Kind::ignore},
        {"float value", 8, 0x1234, Stage::waiting_for_read_value, 1, Kind::value},
        {"uint32 value", 8, 0x1234, Stage::waiting_for_read_value, 4, Kind::value},
        {"bool value", 5, 0x1234, Stage::waiting_for_read_value, 0, Kind::value},
        {"padded bool value", 8, 0x1234, Stage::waiting_for_read_value, 0, Kind::value},
        {"uint8 value", 5, 0x1234, Stage::waiting_for_read_value, 6, Kind::value},
        {"uint16 value", 6, 0x1234, Stage::waiting_for_read_value, 5, Kind::value},
        {"short uint16 value", 5, 0x1234, Stage::waiting_for_read_value, 5, Kind::ignore},
        {"wrong endpoint", 8, 0x4321, Stage::waiting_for_read_value, 2, Kind::ignore},
        {"wrong acknowledgement endpoint", 4, 0x4321, Stage::waiting_for_write_ack, 2, Kind::ignore},
        {"truncated header", 2, 0x1234, Stage::waiting_for_write_ack, 2, Kind::ignore},
        {"late response after timeout", 8, 0x1234, Stage::idle, 2, Kind::ignore},
        {"duplicate response", 8, 0x1234, Stage::read_value_received, 2, Kind::ignore},
        {"unsupported uint64", 8, 0x1234, Stage::waiting_for_read_value, 3, Kind::ignore},
    };
    for (const auto& test : cases) {
        if (odrive_can::classify_sdo_response(
                data, test.length, test.endpoint, test.stage, test.data_type) != test.expected) {
            std::cerr << "Failed: " << test.name << '\n';
            return 1;
        }
    }

    const unsigned char negative_int32[] = {0xfe, 0xff, 0xff, 0xff};
    if (odrive_can::read_sdo_int32(negative_int32) !=
        std::numeric_limits<uint64_t>::max() - 1) {
        return 1;
    }
    if (!odrive_can::is_supported_sdo_data_type(2) ||
        odrive_can::is_supported_sdo_data_type(3)) {
        return 1;
    }
}
