#ifndef VALUE_ACCESS_PROTOCOL_HPP
#define VALUE_ACCESS_PROTOCOL_HPP

#include "byte_swap.hpp"
#include <chrono>
#include <cstdint>

namespace odrive_can {

enum class SdoResponseStage {
    idle,
    waiting_for_write_ack,
    write_ack_received,
    waiting_for_read_value,
    read_value_received
};

enum class SdoResponseKind {
    ignore,
    write_acknowledgement,
    value
};

// All state transitions must be protected by the node's value_access_mutex_.
class SdoPollState {
public:
    using TimePoint = std::chrono::steady_clock::time_point;

    bool try_start_poll() {
        if (access_in_progress_ || poll_pending_) return false;
        poll_pending_ = true;
        return true;
    }

    void finish_poll() { poll_pending_ = false; }
    void record_response(TimePoint now) {
        poll_pending_ = false;
        last_response_ = now;
        has_response_ = true;
    }
    bool response_is_fresh(TimePoint now, std::chrono::steady_clock::duration max_age) const {
        return has_response_ && now >= last_response_ && now - last_response_ <= max_age;
    }
    bool poll_pending() const { return poll_pending_; }
    void begin_access() { access_in_progress_ = true; }
    void finish_access() { access_in_progress_ = false; }

    bool expire_poll() {
        if (!poll_pending_ || access_in_progress_) return false;
        poll_pending_ = false;
        return true;
    }

private:
    bool poll_pending_ = false;
    bool access_in_progress_ = false;
    bool has_response_ = false;
    TimePoint last_response_{};
};

inline bool supports_detailed_disarm_reason(const unsigned char* data, uint8_t data_length) {
    return data_length == 8 &&
           data[1] == 4 && data[2] == 4 && data[3] == 58 &&
           data[4] == 0 && data[5] == 6 && data[6] == 12;
}

inline bool is_supported_sdo_data_type(uint32_t data_type) {
    return data_type == 0 || data_type == 1 || data_type == 2 ||
           data_type == 4 || data_type == 5 || data_type == 6;
}

inline uint64_t read_sdo_int32(const unsigned char* data) {
    return static_cast<uint64_t>(read_le<int32_t>(data));
}

inline SdoResponseKind classify_sdo_response(
    const unsigned char* data,
    uint8_t data_length,
    uint16_t expected_endpoint_id,
    SdoResponseStage stage,
    uint32_t data_type) {
    if (data_length < 4 || data_length > 8 ||
        read_le<uint16_t>(data + 1) != expected_endpoint_id) {
        return SdoResponseKind::ignore;
    }

    if (stage == SdoResponseStage::waiting_for_write_ack) {
        return SdoResponseKind::write_acknowledgement;
    }
    if (stage == SdoResponseStage::waiting_for_read_value) {
        uint8_t value_length;
        switch (data_type) {
            case 0:
            case 6:
                value_length = 1;
                break;
            case 5:
                value_length = 2;
                break;
            case 1:
            case 2:
            case 4:
                value_length = 4;
                break;
            default:
                return SdoResponseKind::ignore;
        }
        if (data_length >= 4 + value_length) {
            return SdoResponseKind::value;
        }
    }
    return SdoResponseKind::ignore;
}

}  // namespace odrive_can

#endif  // VALUE_ACCESS_PROTOCOL_HPP
