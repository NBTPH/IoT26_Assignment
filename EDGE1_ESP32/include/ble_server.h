#ifndef BLE_SERVER_H
#define BLE_SERVER_H

#include <global.h>
#include <atomic>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLEDevice.h>

#define SERVICE_UUID "3fd443fc-3fbb-4bb0-9e59-cad3e8fee8f8"
#define CHARACTERISTIC_UUID "c41ef23f-c6a1-4df4-939b-7f37eb9cb828"

extern BLECharacteristic *pCharacteristics;
extern std::atomic<bool> deviceConnect;
extern std::atomic<bool> ble_registration_pending;
extern std::atomic<bool> ble_notifications_enabled;

class MyServerCallbacks : public BLEServerCallbacks{
    public : 
        void onConnect(BLEServer *pServer);
        void onDisconnect(BLEServer *pServer);
};

void BLE_Init();

bool BLE_Send(const uint8_t *p_data, size_t length);

#endif
