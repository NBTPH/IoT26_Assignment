#include "ble_client.h"
#include <receive.h>
#include <communication.h>

#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>
#include <BLEClient.h>
#include <BLERemoteService.h>
#include <BLERemoteCharacteristic.h>
#include <string.h>

// UUID must match BLE Server
#define SERVICE_UUID \
"3fd443fc-3fbb-4bb0-9e59-cad3e8fee8f8"

#define CHARACTERISTIC_UUID \
"c41ef23f-c6a1-4df4-939b-7f37eb9cb828"

static constexpr uint16_t BLE_MTU = MAX_PAYLOAD_LENGTH + 6 + 3; // Protocol frame + ATT notification overhead.

static BLEClient *pClient = nullptr;

static BLERemoteCharacteristic *pRemoteCharacteristic = nullptr;

static BLEUUID serviceUUID(SERVICE_UUID);
static BLEUUID characteristicUUID(CHARACTERISTIC_UUID);

static bool deviceConnected = false;

CommunicationContext ble_communication_context;

// ================= NOTIFICATION CALLBACK =================

static void notifyCallback(
    BLERemoteCharacteristic *pCharacteristic,
    uint8_t *pData,
    size_t length,
    bool isNotify
) {

    writeBuffer(&ble_communication_context, pData, length);

    // Serial.print("Received from Server: ");
    // Serial.println(receivedData);
}


// ================= CONNECT TO SERVER =================

static bool connectToServer(BLEAddress serverAddress) {

    Serial.println("Connecting to BLE Server...");

    if (pClient == nullptr) {
        pClient = BLEDevice::createClient();
    }

    if (!pClient->connect(serverAddress)) {
        Serial.println("Connection failed");
        return false;
    }

    Serial.println("Connected to BLE Server!");

    // Find service
    BLERemoteService *pRemoteService =
        pClient->getService(serviceUUID);

    if (pRemoteService == nullptr) {
        Serial.println("Service not found");
        pClient->disconnect();
        return false;
    }

    // Find characteristic
    pRemoteCharacteristic =
        pRemoteService->getCharacteristic(characteristicUUID);

    if (pRemoteCharacteristic == nullptr) {
        Serial.println("Characteristic not found");
        pClient->disconnect();
        return false;
    }

    // The client library requests the configured MTU automatically on connection.
    // Wait before subscribing, since subscription allows EDGE1 to send registration.
    const uint32_t mtu_start = millis();
    while(pClient->isConnected() && pClient->getMTU() < BLE_MTU && millis() - mtu_start < 5000){
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    if(!pClient->isConnected() || pClient->getMTU() < BLE_MTU){
        Serial.println("[BLE] Negotiated MTU is too small for protocol frames");
        pClient->disconnect();
        return false;
    }
    Serial.printf("[BLE] Negotiated MTU: %u\r\n", static_cast<unsigned int>(pClient->getMTU()));

    // Register notification callback
    if (pRemoteCharacteristic->canNotify()) {

        pRemoteCharacteristic->registerForNotify(
            notifyCallback
        );

        Serial.println("Subscribed to notifications!");
    }
    else {
        Serial.println("Notification not supported");
        pClient->disconnect();
        return false;
    }

    deviceConnected = true;

    return true;
}


// ================= SCAN FOR SERVER =================

static bool scanAndConnect() {

    BLEScan *pScan = BLEDevice::getScan();

    pScan->setActiveScan(true);

    Serial.println("[BLE] Scanning for BLE Server...");

    BLEScanResults results = pScan->start(5, false);

    for (int i = 0; i < results.getCount(); i++) {

        BLEAdvertisedDevice device = results.getDevice(i);

        if (device.haveServiceUUID() &&
            device.isAdvertisingService(serviceUUID)) {

            Serial.println("[BLE] BLE Server found!");

            BLEAddress serverAddress = device.getAddress();

            pScan->stop();
            pScan->clearResults();

            return connectToServer(serverAddress);
        }
    }

    pScan->clearResults();

    Serial.println("[BLE] BLE Server not found");

    return false;
}


// ================= BLE CLIENT TASK =================

void TaskBLEClient(void *pvParameters) {

    BLEDevice::init("ESP32_RECEIVER");
    if(BLEDevice::setMTU(BLE_MTU) != ESP_OK){
        Serial.println("[BLE] Failed to configure MTU");
        vTaskDelete(NULL);
        return;
    }

    //wait until receive buffer queue is established by esp_now_module
    while(Receive_Buffer_Queue == NULL){
        vTaskDelay(1000);
    }; 

    ble_communication_context.delivery_check = false;
    ble_communication_context.send = NULL;

    while (1) {

        if(!simulation_run){
            if (!deviceConnected) {

                scanAndConnect();

            }

            // Check connection status
            if (pClient != nullptr && deviceConnected) {

                if (!pClient->isConnected()) {

                    deviceConnected = false;

                    pRemoteCharacteristic = nullptr;

                    Serial.println("Server disconnected!");
                }
            }
        }

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
