#include <ble_server.h>
#include <BLE2902.h>
#include <SimpleProtocol.h>
#include <string.h>

#define BLE_Device_name "ESP32(1)"

static constexpr uint16_t BLE_MTU = MAX_PAYLOAD_LENGTH + 6 + 3; // Protocol frame + ATT notification overhead.

QueueHandle_t SHT35_Queue = nullptr;
BLECharacteristic *pCharacteristics = nullptr;
std::atomic<bool> deviceConnect{false};
std::atomic<bool> ble_registration_pending{false};
std::atomic<bool> ble_notifications_enabled{false};

class NotificationCallbacks : public BLEDescriptorCallbacks {
    void onWrite(BLEDescriptor *descriptor) override {
        ble_notifications_enabled = static_cast<BLE2902 *>(descriptor)->getNotifications();
    }
};

void MyServerCallbacks::onConnect(BLEServer *pvServer){
    ble_notifications_enabled = false;
    ble_registration_pending = true;
    deviceConnect = true;
    Serial.println("[BLE] Client connected");
}

void MyServerCallbacks::onDisconnect(BLEServer *pvServer){
    deviceConnect  =false;
    ble_notifications_enabled = false;
    BLEDevice::startAdvertising();
}

void BLE_Init(){

    BLEDevice::init(BLE_Device_name);
    if(BLEDevice::setMTU(BLE_MTU) != ESP_OK){
        Serial.println("[BLE] Failed to configure MTU");
        return;
    }

    BLEServer *pServer = BLEDevice::createServer();
    pServer->setCallbacks(new MyServerCallbacks());

    BLEService *pService = pServer->createService(SERVICE_UUID);

    pCharacteristics = pService->createCharacteristic(CHARACTERISTIC_UUID, BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY);

    BLE2902 *notifications = new BLE2902();
    notifications->setCallbacks(new NotificationCallbacks());
    pCharacteristics->addDescriptor(notifications);

    pCharacteristics->setValue("11/12/2005");

    pService->start();

    BLEAdvertising *pAdvertising  = BLEDevice::getAdvertising();

    pAdvertising->addServiceUUID(SERVICE_UUID);
    
    pAdvertising->setScanResponse(true);
    pAdvertising->setMinPreferred(0x06);
    pAdvertising->setMaxPreferred(0x12);

    BLEDevice::startAdvertising();
    Serial.println("[BLE] BLE Server is ready");
}

bool BLE_Send(const uint8_t *p_data, size_t length){
    if(!deviceConnect || !ble_notifications_enabled || pCharacteristics == nullptr){
        return false;
    }

    pCharacteristics->setValue(std::string(reinterpret_cast<const char *>(p_data), length));
    pCharacteristics->notify();
    return true;
}
