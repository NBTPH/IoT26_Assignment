#include <esp_now.h>
#include "esp_now_transport.h"
// dc:0a:69:c7:e3:cc

//adjust to the MAC address device you want to send data
uint8_t broadcastAddress[6] = {0x94, 0xE6, 0x86, 0x0D, 0xF0, 0x50};
// uint8_t broadcastAddress[6] = {0xdc, 0x0a, 0x69, 0xc7, 0xe3, 0xcc}; // esp32 s3
String success;

struct_message  incomingReadings;
struct_message myData;
esp_now_peer_info_t peerInfo = {};

uint8_t *receive_buffer = NULL;
int receive_buffer_size = 0;

void onDataSent(const uint8_t *mac_addr, esp_now_send_status_t status){

    // Serial.print("\r\nLast Packet Sent Status: \t");
    // Serial.println(status == ESP_NOW_SEND_SUCCESS ? "[SUCCESS] Delivery Success" : "[ERROR] Delivery fail");
    if(status == 0){
        success = "[SUCCESS] Delivery Success.";
    }
    else{
        success = "[ERROR] Delivery fail";
    }

}

void onDataRecv(const uint8_t *mac, const uint8_t *incomingData, int len){
    //Bullshit design but this should work? If receive buffer is not consumed yet, then append any incomming bytes
    
    size_t buffer_length = (receive_buffer == NULL) ? len : receive_buffer_size + len;
    uint8_t *new_buffer = new uint8_t[buffer_length];

    if(new_buffer == NULL){
        Serial.println("[ESPNOW ERROR] RX Buffer not allocated");
        return;
    }

    if(receive_buffer == NULL && receive_buffer_size == 0){ //if the buffer is consumed, then just copy the data over
        memcpy(new_buffer, incomingData, len);
    }
    else{
        memcpy(new_buffer, receive_buffer, receive_buffer_size); //copy old data over
        memcpy(&new_buffer[receive_buffer_size], incomingData, len); //append new data
        delete[] receive_buffer; //clear to avoid memory leak
    }
    receive_buffer = new_buffer; //assign new buffer pointer to the global buffer
    receive_buffer_size = buffer_length;

    // Serial.print("ESPNOW] Byte received: ");
    // Serial.println(len);
}

void initESPNOW(){
    WiFi.mode(WIFI_STA);
    
    // unsigned int last_print = millis();
    // while(1){
    //     const unsigned int current_time = millis();
    //     if(millis() - last_print > 2000){
    //         last_print = current_time;
    //         Serial.print("My MAC: ");
    //         Serial.println(WiFi.macAddress());
    //     }
    // }

    Serial.print("My MAC: ");
    Serial.println(WiFi.macAddress());

    if(esp_now_init() != ESP_OK){
        Serial.println("[ERROR] Failed to initializing ESP-NOW");
        return;
    }

    // Once ESPNow is successfully Init, we will register for Send CB to
    // get the status of Trasnmitted packet
    esp_now_register_send_cb(esp_now_send_cb_t(onDataSent));
    esp_now_register_recv_cb(esp_now_recv_cb_t(onDataRecv));

    //register peer
    memcpy(peerInfo.peer_addr, broadcastAddress, 6);

    peerInfo.channel = 0;
    peerInfo.encrypt = false;

    // add peer
    if(esp_now_add_peer(&peerInfo) != ESP_OK){
        Serial.println("[ERROR] Failed to add peer");
        return;
    }

    // Register for a callback function that will be called when data is received
    esp_now_register_recv_cb(esp_now_recv_cb_t(onDataRecv));
}

// TESTING FUNCTION
bool sendData(uint8_t *p_data, size_t length){
    esp_err_t result = esp_now_send(
        broadcastAddress,
        p_data,
        length
    );

    if (result != ESP_OK) {
        Serial.println("[ERROR] Send request failed");
        return false;
    }

    return true;
}

int recvData(uint8_t *p_buffer, size_t max_length){
    //Check if buffer is provided and enough to consume all data in the receive buffer
    if(p_buffer == NULL || max_length < receive_buffer_size){
        return 0;
    }

    memcpy(p_buffer, receive_buffer, receive_buffer_size);
    int return_length = receive_buffer_size;

    //reset buffer and other stuff after consumed
    delete[] receive_buffer;
    receive_buffer = NULL;
    receive_buffer_size = 0;

    return return_length;
}
