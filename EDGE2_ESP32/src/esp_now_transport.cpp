#include <esp_now_transport.h>
#include <communication.h>
#include <wifi_credentials.h>
#include <esp_wifi.h>

//adjust to the MAC address device you want to send data
uint8_t broadcastAddress[6] = {0xDC, 0x0A, 0x69, 0xC7, 0xE3, 0xCC};
// uint8_t broadcastAddress[6] = {0xdc, 0x0a, 0x69, 0xc7, 0xe3, 0xcc}; // esp32 s3
String success;

struct_message  incomingReadings;
struct_message myData;
esp_now_peer_info_t peerInfo = {};

uint8_t *receive_buffer = NULL;
int receive_buffer_size = 0;
static uint32_t last_successful_send = 0;

void onDataSent(const uint8_t *mac_addr, esp_now_send_status_t status){
    if(mac_addr == NULL || memcmp(mac_addr, broadcastAddress, sizeof(broadcastAddress)) != 0){
        return;
    }
    const uint32_t current_time = millis();

    // Serial.print("\r\nLast Packet Sent Status: \t");
    // Serial.println(status == ESP_NOW_SEND_SUCCESS ? "[SUCCESS] Delivery Success" : "[ERROR] Delivery fail");
    if(status == ESP_NOW_SEND_SUCCESS){
        last_successful_send = current_time;
        connected = true;
        success = "[SUCCESS] Delivery Success.";
    }
    else{
        if(current_time - last_successful_send > 10000U){
            connected = false;
        }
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
    connected = false;
    last_successful_send = 0;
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

    // Discover COLLECT's router channel without connecting to the router.
    const int16_t network_count = WiFi.scanNetworks(false, true);
    uint8_t channel = 0;
    for(int16_t i = 0; i < network_count; ++i){
        if(WiFi.SSID(i) == WIFI_SSID){
            channel = static_cast<uint8_t>(WiFi.channel(i));
            break;
        }
    }
    WiFi.scanDelete();

    if(channel == 0){
        Serial.println("[ESPNOW ERROR] Could not discover the configured Wi-Fi network channel");
        return;
    }
    if(esp_wifi_set_channel(channel, WIFI_SECOND_CHAN_NONE) != ESP_OK){
        Serial.println("[ESPNOW ERROR] Failed to set Wi-Fi channel");
        return;
    }
    Serial.printf("[ESPNOW] Using Wi-Fi channel: %u\r\n", static_cast<unsigned int>(channel));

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

    peerInfo.channel = channel;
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
