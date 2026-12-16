#ifndef _CoreIOT_H_
#define _CoreIOT_H_

#include <Arduino.h>
#include <WiFi.h>
#include <core/CIOT_DataKey/CIOT_DataKey.h>
#include <core/CIOT_MQTT/CIOT_MQTT.h>
#include <configs.h>
#include <string>
#include <vector>

enum class CIOT_FSMState {
    NONE,
    INITIALIZED,
    CONNECTED,
    DISCONNECTED,
};

enum class CIOT_DeviceType{
    NONE,
    DEVICE,
    GATEWAY, //to be supported in the future
    EDGE
};

class CoreIOT {
private:
    std::vector<CIOT_DataKeyBase*> key_list;
    CIOT_FSMState state = CIOT_FSMState::NONE;
    CIOT_DeviceType device_type = CIOT_DeviceType::NONE;
    CIOT_MQTT mqtt;
    unsigned long publish_timer = 0;
    unsigned long reconnect_timer = 0;
    int reconnect_attempt = 0;
    bool init();
    bool subscribe_topics();
    void on_mqtt_connect();

public:
    CoreIOT(Client& client, CIOT_DeviceType input_device_type = CIOT_DeviceType::DEVICE);
    ~CoreIOT();

    CoreIOT(const CoreIOT&) = delete;
    CoreIOT& operator=(const CoreIOT&) = delete;

    template <typename T>
    bool add_key(CIOT_DataKey<T>& key);
    
    template <typename T>
    bool write_key(std::string name, T input_value);
    
    template <typename T>
    bool read_key(std::string name, T& value);

    void remove_key(const std::string& remove_name);
    void message_receive(char* topic, uint8_t* payload, unsigned int length);

    bool begin();
    void loop();
    bool is_connected() { return state == CIOT_FSMState::CONNECTED && mqtt.is_connected(); }
};

extern template bool CoreIOT::add_key(CIOT_DataKey<bool>& key);
extern template bool CoreIOT::add_key(CIOT_DataKey<int>& key);
extern template bool CoreIOT::add_key(CIOT_DataKey<unsigned int>& key);
extern template bool CoreIOT::add_key(CIOT_DataKey<float>& key);
extern template bool CoreIOT::add_key(CIOT_DataKey<double>& key);
extern template bool CoreIOT::add_key(CIOT_DataKey<std::string>& key);

extern template bool CoreIOT::write_key<bool>(std::string name, bool input_value);
extern template bool CoreIOT::write_key<int>(std::string name, int input_value);
extern template bool CoreIOT::write_key<unsigned int>(std::string name, unsigned int input_value);
extern template bool CoreIOT::write_key<float>(std::string name, float input_value);
extern template bool CoreIOT::write_key<double>(std::string name, double input_value);
extern template bool CoreIOT::write_key<std::string>(std::string name, std::string input_value);

extern template bool CoreIOT::read_key<bool>(std::string name, bool& value);
extern template bool CoreIOT::read_key<int>(std::string name, int& value);
extern template bool CoreIOT::read_key<unsigned int>(std::string name, unsigned int& value);
extern template bool CoreIOT::read_key<float>(std::string name, float& value);
extern template bool CoreIOT::read_key<double>(std::string name, double& value);
extern template bool CoreIOT::read_key<std::string>(std::string name, std::string& value);

#endif
