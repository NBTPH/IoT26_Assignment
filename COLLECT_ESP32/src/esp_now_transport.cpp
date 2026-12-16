#include <esp_now_transport.h>
#include <receive.h>
// dc:0a:69:c7:e3:cc

//adjust to the MAC address device you want to send data
uint8_t broadcastAddress[6] = {0xA4, 0xCB, 0x8F, 0xF1, 0x93, 0xF0};
// uint8_t broadcastAddress[6] = {0xdc, 0x0a, 0x69, 0xc7, 0xe3, 0xcc}; // esp32 s3
String success;

struct_message  incomingReadings;
struct_message myData;
esp_now_peer_info_t peerInfo = {};

uint8_t *receive_buffer = NULL;
int receive_buffer_size = 0;

CommunicationContext espnow_communication_context;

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
    
    writeBuffer(&espnow_communication_context, incomingData, (size_t)len);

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

    if(Receive_Buffer_Queue == NULL){
        Receive_Buffer_Queue = xQueueCreate(5, sizeof(Buffer_t));
    }

    espnow_communication_context.delivery_check = true;
    espnow_communication_context.send = sendData;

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

// int recvData(uint8_t *p_buffer, size_t max_length){
//     //Check if buffer is provided and enough to consume all data in the receive buffer
//     if(p_buffer == NULL || max_length < receive_buffer_size){
//         return 0;
//     }

//     memcpy(p_buffer, receive_buffer, receive_buffer_size);
//     int return_length = receive_buffer_size;

//     //reset buffer and other stuff after consumed
//     delete[] receive_buffer;
//     receive_buffer = NULL;
//     receive_buffer_size = 0;

//     return return_length;
// }
