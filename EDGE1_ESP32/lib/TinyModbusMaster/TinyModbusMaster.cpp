#include <TinyModbusMaster.h>

uint16_t crc_16(uint8_t *data, size_t length){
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

TinyModbusMaster::TinyModbusMaster(Stream &input_serial, void (*input_spin)(unsigned int ms)){
    serial = &input_serial;
    if(input_spin != NULL){
        spin = input_spin;
    }
}

TinyModbusMaster_ret TinyModbusMaster::read_holding_register(uint8_t slave_address, uint16_t start_address, uint16_t num_registers){
    // A read request cannot use the broadcast address, and function 0x03
    // permits at most 125 registers in one request.
    if(slave_address == 0 || slave_address > 247){
        return TinyModbusMaster_ret::INVALID_SLAVE_ADDRESS;
    }

    if(num_registers == 0 || num_registers > 125){
        return TinyModbusMaster_ret::INVALID_RESPONSE;
    }

    if(buffer != NULL){
        delete[] buffer;
        buffer = NULL;
        buffer_allocated = 0;
    }

    buffer = new uint16_t[num_registers];
    if(buffer == NULL){
        return TinyModbusMaster_ret::BUFFER_ALLOCATION_FAILED;
    }

    uint8_t message[8] = {slave_address, 0x03, 0, 0, 0, 0, 0, 0};

    message[2] = (uint8_t)((start_address >> 8) & 0xFF);
    message[3] = (uint8_t)(start_address & 0xFF);

    message[4] = (uint8_t)((num_registers >> 8) & 0xFF);
    message[5] = (uint8_t)(num_registers & 0xFF);

    uint16_t crc = crc_16(&message[0], 6);

    //CRC is lsb first
    message[6] = (uint8_t)((crc & 0xFF));
    message[7] = (uint8_t)((crc >> 8) & 0xFF);

    // Discard bytes left by an earlier transaction before sending this request.
    while(serial->available()){
        serial->read();
    }

    if(direction_pin >= 0){
        digitalWrite(direction_pin, HIGH);
    }

    serial->write(message, sizeof(message));

    serial->flush();

    if(direction_pin >= 0){
        digitalWrite(direction_pin, LOW);
    }

    uint32_t ms_count = 0;
    // Wait for the address, function, and byte-count fields.
    while(serial->available() < 3 && ms_count < timeout_ms){
        if(spin != NULL){
            spin(1); // allows a FreeRTOS-aware delay function (or custom kernel sleep function) to be supplied
        }else{
            delay(1);
        }
        ms_count++;
    }

    if(serial->available() < 3){
        return TinyModbusMaster_ret::RESPONSE_TIMEOUT;
    }

    uint8_t header[3];
    for(uint8_t i = 0; i < sizeof(header); i++){
        header[i] = (uint8_t)serial->read();
    }

    // An exception response is 5 bytes total. A normal 0x03 response must
    // contain exactly two data bytes per requested register, plus its header
    // and CRC, before it is safe to index the data below.
    uint16_t response_length;
    if(header[1] == (uint8_t)(0x03 | 0x80)){
        response_length = 5;
    }else if(header[1] == 0x03 && header[2] == (uint8_t)(num_registers * 2)){
        response_length = (uint16_t)(5 + header[2]);
    }else{
        return TinyModbusMaster_ret::INVALID_RESPONSE;
    }

    uint8_t *received_buffer = new uint8_t[response_length];

    if(received_buffer == NULL){
        return TinyModbusMaster_ret::BUFFER_ALLOCATION_FAILED;
    }

    received_buffer[0] = header[0];
    received_buffer[1] = header[1];
    received_buffer[2] = header[2];

    // Receive the remaining data and CRC within the configured timeout.
    for(uint16_t i = 3; i < response_length; i++){
        while(!serial->available() && ms_count < timeout_ms){
            if(spin != NULL){
                spin(1);
            }else{
                delay(1);
            }
            ms_count++;
        }

        if(!serial->available()){
            delete[] received_buffer;
            return TinyModbusMaster_ret::RESPONSE_TIMEOUT;
        }
        received_buffer[i] = (uint8_t)serial->read();
    }

    //check if address matched
    if(received_buffer[0] != slave_address){
        delete[] received_buffer;
        return TinyModbusMaster_ret::INVALID_RESPONSE;
    }

    uint16_t calculated_crc = crc_16(received_buffer, response_length - 2);
    uint16_t received_crc = (uint16_t)received_buffer[response_length - 2] | ((uint16_t)received_buffer[response_length - 1] << 8);

    //check if crc matched
    if(calculated_crc != received_crc){
        delete[] received_buffer;
        return TinyModbusMaster_ret::INVALID_CRC;
    }

    //check if function matched
    if(received_buffer[1] == (uint8_t)(0x03 | 0x80)){
        uint8_t exception_code = received_buffer[2];
        delete[] received_buffer;
        switch(exception_code){
            case (uint8_t)TinyModbusMaster_ret::ILLEGAL_FUNC:
            case (uint8_t)TinyModbusMaster_ret::ILLEGAL_DATA_ADDRESS:
            case (uint8_t)TinyModbusMaster_ret::ILLEGAL_DATA_VALUE:
            case (uint8_t)TinyModbusMaster_ret::SLAVE_DEVICE_FAILURE:
            case (uint8_t)TinyModbusMaster_ret::ACKNOWLEDGE:
            case (uint8_t)TinyModbusMaster_ret::SLAVE_DEVICE_BUSY:
            case (uint8_t)TinyModbusMaster_ret::MEMORY_PARITY_ERROR:
            case (uint8_t)TinyModbusMaster_ret::GATEWAY_PATH_UNAVAILABLE:
            case (uint8_t)TinyModbusMaster_ret::GATEWAY_TARGET_FAILED_TO_RESPOND:
                return (TinyModbusMaster_ret)exception_code;
            default:
                return TinyModbusMaster_ret::INVALID_RESPONSE;
        }
    }
    if(received_buffer[1] != 0x03){
        delete[] received_buffer;
        return TinyModbusMaster_ret::INVALID_RESPONSE;
    }

    //after all checks passed, assign it to receive buffer
    for(uint16_t i = 0; i < num_registers; i++){
        uint16_t value = ((uint16_t)received_buffer[3 + (i * 2)] << 8) | received_buffer[4 + (i * 2)];
        buffer[i] = value;
    }

    delete[] received_buffer;
    buffer_allocated = num_registers;
    return TinyModbusMaster_ret::OK;
}

void TinyModbusMaster::set_direction_pin(int16_t pinNumber){
    if(pinNumber < 0){
        return;
    }

    pinMode(pinNumber, OUTPUT);
    digitalWrite(pinNumber, LOW); // receive mode
    direction_pin = pinNumber;
}
