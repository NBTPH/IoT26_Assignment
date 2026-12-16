//Light weight implementation of ModbusMaster

#ifndef TINYMODBUSMASTER_H
#define TINYMODBUSMASTER_H

#include <Arduino.h>
#include <vector>

enum class TinyModbusMaster_ret{
    OK,
    // Modbus specific response
    ILLEGAL_FUNC = 0x01,
    ILLEGAL_DATA_ADDRESS = 0x02,
    ILLEGAL_DATA_VALUE = 0x03,
    SLAVE_DEVICE_FAILURE = 0x04,
    ACKNOWLEDGE = 0x05,
    SLAVE_DEVICE_BUSY = 0x06,
    MEMORY_PARITY_ERROR = 0x08,
    GATEWAY_PATH_UNAVAILABLE = 0x0A,
    GATEWAY_TARGET_FAILED_TO_RESPOND = 0x0B,

    RESPONSE_TIMEOUT,
    BUFFER_ALLOCATION_FAILED,
    INVALID_SLAVE_ADDRESS,
    INVALID_RESPONSE,
    INVALID_CRC,
};

class TinyModbusMaster{
private:
    // uint8_t device_list[256] = {0}; //A master can only address slave from 1 to 247 slave devices on the bus
    uint16_t *buffer = NULL;
    uint16_t buffer_allocated = 0;
    Stream* serial = NULL; ///< reference to serial port object
    uint32_t timeout_ms = 2000;
    void (*spin)(unsigned int ms) = NULL; // delay function pointer for timeout, paramter has to be in ms
    int16_t direction_pin = -1;
public:
    
    TinyModbusMaster(Stream &input_serial, void (*input_spin)(unsigned int ms) = NULL);

    TinyModbusMaster_ret read_holding_register(uint8_t slave_id, uint16_t start_address, uint16_t num_registers);

    uint16_t get_response(uint16_t idx) { return (buffer == NULL || (idx >= buffer_allocated)) ? 0 : buffer[idx];}

    void set_timeout(uint32_t ms) { timeout_ms = ms; }

    void set_direction_pin(int16_t pinNumber = -1);
};

#endif
