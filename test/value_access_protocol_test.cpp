#include "value_access_protocol.hpp"

#include <cstdint>
#include <limits>

int main() {
    unsigned char data[8]{};
    write_le<uint16_t>(0x1234, data + 1);

    if (odrive_can::classify_sdo_response(
            data, sizeof(data), 0x1234, odrive_can::SdoResponseStage::waiting_for_write_ack) !=
        odrive_can::SdoResponseKind::write_acknowledgement) {
        return 1;
    }
    if (odrive_can::classify_sdo_response(
            data, sizeof(data), 0x1234, odrive_can::SdoResponseStage::write_ack_received) !=
        odrive_can::SdoResponseKind::ignore) {
        return 1;
    }
    if (odrive_can::classify_sdo_response(
            data, sizeof(data), 0x1234, odrive_can::SdoResponseStage::waiting_for_read_value) !=
        odrive_can::SdoResponseKind::value) {
        return 1;
    }
    if (odrive_can::classify_sdo_response(
            data, sizeof(data), 0x4321, odrive_can::SdoResponseStage::waiting_for_read_value) !=
        odrive_can::SdoResponseKind::ignore) {
        return 1;
    }

    if (odrive_can::classify_sdo_response(
            data, 7, 0x1234, odrive_can::SdoResponseStage::waiting_for_read_value) !=
        odrive_can::SdoResponseKind::ignore) {
        return 1;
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
