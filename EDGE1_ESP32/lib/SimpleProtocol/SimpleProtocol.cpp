#include <SimpleProtocol.h>

static uint16_t crc_16(const uint8_t *data, size_t length){
    uint16_t crc = 0xFFFF;
    for(size_t i = 0; i < length; i++){
        crc ^= data[i];
        for(uint8_t bit = 0; bit < 8; bit++){
            if(crc & 0x0001){
                crc = (crc >> 1) ^ 0xA001;
            }else{
                crc >>= 1;
            }
        }
    }
    return crc;
}

SimpleProtocol_ret serialize_frame(const SimpleProtocol_frame *frame, uint8_t* const buffer, size_t max_buffer_length){
    if(frame == NULL || buffer == NULL || max_buffer_length == 0){
        return SimpleProtocol_ret::PARAMETER_ERROR;
    }

    if(frame->length > MAX_PAYLOAD_LENGTH){
        return SimpleProtocol_ret::FRAME_ERROR;
    }

    size_t buffer_length = frame->length + (3 * 2); //payload and 16 bit message_id, 16 bit length and 16 bit crc 

    if(buffer_length > max_buffer_length){
        return SimpleProtocol_ret::PARAMETER_ERROR;
    }

    //MSB first
    buffer[0] = (uint8_t)(frame->msg_id >> 8);
    buffer[1] = (uint8_t)(frame->msg_id & 0x00FF);
    buffer[2] = (uint8_t)(frame->length >> 8);
    buffer[3] = (uint8_t)(frame->length & 0x00FF);

    if(frame->length > 0){
        memcpy(&buffer[4], frame->payload, frame->length);
    }

    uint16_t msg_crc = crc_16(buffer, buffer_length - 2); //calculate crc of message id, length and payload

    buffer[buffer_length - 2] = (uint8_t)(msg_crc >> 8);
    buffer[buffer_length - 1] = (uint8_t)(msg_crc & 0x00FF); //append crc as the last 2 bytes

    return SimpleProtocol_ret::OK;
}

SimpleProtocol_ret parse_frame(SimpleProtocol_frame *frame, const uint8_t *buffer, size_t buffer_length){
    if(buffer == NULL || buffer_length == 0){
        return SimpleProtocol_ret::PARAMETER_ERROR; //parameter errors
    }

    if(buffer_length < 6){
        return SimpleProtocol_ret::FRAME_ERROR;
    }
    
    else if(buffer_length == 6){ //if receive a message with data length 0 and is exactly 6 bytes, it is an acknowledge message

        uint16_t payload_length = (buffer[2] << 8) | (buffer[3]); //extract payload length

        if(payload_length != 0){
            return SimpleProtocol_ret::FRAME_ERROR;
        }

        uint8_t ack_message[6] = {
            buffer[0],
            buffer[1],
            0, 0,
        };

        uint16_t ack_crc = crc_16(&ack_message[0], 4);
        uint16_t received_ack_crc = (buffer[4] << 8) | (buffer[5]);

        if(ack_crc != received_ack_crc){
            return SimpleProtocol_ret::CRC_ERROR;
        }

        //if frame pointer is provided
        if(frame != NULL){
            frame->msg_id = (buffer[0] << 8) | (buffer[1]);
            frame->length = 0;
            frame->crc = received_ack_crc;
        }
    }
    
    else{ //if not then we have received a message

        if(frame == NULL || frame->payload != NULL){
            return SimpleProtocol_ret::PARAMETER_ERROR; //an empty frame pointer should be provided for this one
        }

        size_t payload_length = (buffer[2] << 8) | (buffer[3]);
        if(payload_length > MAX_PAYLOAD_LENGTH || payload_length + (3 * 2) != buffer_length){
            return SimpleProtocol_ret::FRAME_ERROR;
        }

        //check crc of message
        uint16_t calculated_crc = crc_16(&buffer[0], buffer_length - 2);
        uint16_t message_crc = (buffer[buffer_length - 2] << 8) | (buffer[buffer_length - 1]);

        if(calculated_crc != message_crc){
            return SimpleProtocol_ret::CRC_ERROR;
        }

        //assign all parsed credientials and payload data into provided frame pointer
        frame->msg_id = (buffer[0] << 8) | (buffer[1]);
        frame->length = payload_length;
        frame->crc = message_crc;
        memcpy(frame->payload, &buffer[4], payload_length);
    }

    return SimpleProtocol_ret::OK; //no errors occurs
}
