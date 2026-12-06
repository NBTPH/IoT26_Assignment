#ifndef SIMPLEPROTOCOL_H
#define SIMPLEPROTOCOL_H

#include <Arduino.h>

constexpr size_t MAX_PAYLOAD_LENGTH = 256U;

typedef struct{
    uint16_t msg_id;
    uint16_t length;
    uint8_t payload[MAX_PAYLOAD_LENGTH];
    uint16_t crc;
}SimpleProtocol_frame;

enum class SimpleProtocol_ret{
    OK,
    PARAMETER_ERROR,
    FRAME_ERROR,
    CRC_ERROR,
};

SimpleProtocol_ret serialize_frame(const SimpleProtocol_frame *frame, uint8_t* const buffer, size_t max_buffer_length);

SimpleProtocol_ret parse_frame(SimpleProtocol_frame *frame, const uint8_t *buffer, size_t buffer_length);

#endif
