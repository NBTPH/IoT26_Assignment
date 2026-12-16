#include <CoreIOT.h>
#include <CIOT_Debug.h>
#include <ArduinoJson.h>
#include <topics.h>
#include <cstring>
#include <functional>
#include <new>

CoreIOT::CoreIOT(Client& client, CIOT_DeviceType input_device_type) {
    mqtt.setClient(client);
    device_type = input_device_type;
}

CoreIOT::~CoreIOT() {
    for (CIOT_DataKeyBase* key : key_list) {
        delete key;
    }
    key_list.clear();
}

bool CoreIOT::init() {
    if (device_type == CIOT_DeviceType::EDGE && std::strcmp(GATEWAY_IP, "0.0.0.0") != 0) {
        mqtt.setGateway(GATEWAY_IP, GATEWAY_PORT);
    }
    
    if (USE_ACCESS_TOKEN) {
        mqtt.set_access_token(ACCESS_TOKEN);
    } else {
        mqtt.set_credentials(CLIENT_ID, USERNAME, PASSWORD);
    }

    //register callback (we have to use std::bind because the function uses object's attribute)
    mqtt.on_message(std::bind(&CoreIOT::message_receive, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
    mqtt.on_connect(std::bind(&CoreIOT::on_mqtt_connect, this));

    publish_timer = reconnect_timer = millis();
    reconnect_attempt = 0;
    state = CIOT_FSMState::INITIALIZED;

    CORE_IOT_DEBUG("Initialized!");

    return true;
}

bool CoreIOT::subscribe_topics() {
    return (device_type == CIOT_DeviceType::EDGE) ? mqtt.subscribe(GATEWAY_CONTROL_TOPIC) : mqtt.subscribe(CONTROL_TOPIC);
}

void CoreIOT::on_mqtt_connect() {
    if (subscribe_topics()) {
        if (reconnect_attempt != 0) {
            reconnect_attempt = 0;
        }
        state = CIOT_FSMState::CONNECTED;
        publish_timer = millis();
    } else {
        state = CIOT_FSMState::DISCONNECTED;
        reconnect_timer = millis();
    }
}

template <typename T>
bool CoreIOT::add_key(CIOT_DataKey<T>& key){
    if (key_list.size() >= MAX_DATA_KEYS || key.get_name().empty()) {
        return false;
    }

    //every data key has to have a unique name
    for (const auto& existing_key : key_list) {
        if (existing_key->get_name() == key.get_name()) {
            return false;
        }
    }

    CIOT_DataKeyBase* key_copy = new (std::nothrow) CIOT_DataKey<T>(key);
    if (key_copy == nullptr) {
        return false;
    }

    key_list.push_back(key_copy);
    return true;
}

void CoreIOT::remove_key(const std::string& remove_name) {
    for (auto key = key_list.begin(); key != key_list.end(); key++) {
        if ((*key)->get_name() == remove_name) {
            delete *key;
            key = key_list.erase(key);
            return;
        }
    }
}

template <typename T>
bool CoreIOT::write_key(std::string name, T input_value) {
    for (CIOT_DataKeyBase* key : key_list) {
        if (key->get_name() == name) {
            return key->write(input_value);
        }
    }

    return false;
}

template <typename T>
bool CoreIOT::read_key(std::string name, T& value) {
    for (CIOT_DataKeyBase* key : key_list) {
        if (key->get_name() == name) {
            return key->read(value);
        }
    }

    return false;
}

bool CoreIOT::begin() {
    return init();
}

namespace{
    template <typename T>
    bool write_key_to_json_template(JsonVariant target, const CIOT_DataKeyBase* key) {
        if (key == nullptr) {
            target.set(nullptr);
            return false;
        }

        const CIOT_DataKey<T>* typed_key = static_cast<const CIOT_DataKey<T>*>(key);

        return target.set(typed_key->read());
    }

    bool write_key_to_json(JsonVariant target, const CIOT_DataKeyBase* key) {
        switch(key->get_type()){
            case CIOT_DataKeyType::BOOL:
                return write_key_to_json_template<bool>(target, key);
            case CIOT_DataKeyType::INT:
                return write_key_to_json_template<int>(target, key);
            case CIOT_DataKeyType::UNSIGNED_INT:
                return write_key_to_json_template<unsigned int>(target, key);
            case CIOT_DataKeyType::FLOAT:
                return write_key_to_json_template<float>(target, key);
            case CIOT_DataKeyType::DOUBLE:
                return write_key_to_json_template<double>(target, key);
            case CIOT_DataKeyType::STRING:
                return write_key_to_json_template<std::string>(target, key);
            case CIOT_DataKeyType::NONE:
            default:
                return false;
        }
    }
}

void CoreIOT::loop() {
    const unsigned long current_time = millis();

    switch (state) {
        case CIOT_FSMState::INITIALIZED:
            if(reconnect_attempt > MQTT_CONNECT_RETRY_NUM){
                //handler here
            }
            else{
                state = CIOT_FSMState::DISCONNECTED;
            }
            break;
        
        
        case CIOT_FSMState::DISCONNECTED:
            if (current_time - reconnect_timer < MQTT_CONNECT_RETRY_INTERVAL_MS) {
                break;
            }
            
            if (reconnect_attempt > MQTT_CONNECT_RETRY_NUM){
                state = CIOT_FSMState::INITIALIZED;
            }
            
            reconnect_attempt++;
            reconnect_timer = current_time;
            CORE_IOT_DEBUG("Attempts to connect to MQTT Broker %d", reconnect_attempt);
            if (!mqtt.connect()) {
                state = CIOT_FSMState::DISCONNECTED;
            }
            //state transition to CONNECTED will be managed by topic subsribe callback
            break;

        
        case CIOT_FSMState::CONNECTED: {
            mqtt.loop();
            
            if (!mqtt.is_connected()) {
                state = CIOT_FSMState::DISCONNECTED;
                reconnect_timer = current_time;
                break;
            }

            bool publish_pending = false;
            if (INSTANT_PUBLISH) {
                publish_pending = true;
            }
            else if (current_time - publish_timer >= PUBLISH_INTERVAL_MS) {
                publish_timer = current_time;
                publish_pending = true;
            }

            if (publish_pending) {
                
                if (device_type == CIOT_DeviceType::EDGE) {
                    JsonDocument data_container;
                    JsonObject data = data_container.to<JsonObject>();
                    std::vector<CIOT_DataKeyBase*> data_published_keys;

                    //The connector uses these fields to identify the child
                    //device and its profile from the JSON message.
                    data["serialNumber"] = DEVICE_NAME;
                    data["sensorType"] = DEVICE_PROFILE;
                    // data["sensorModel"] = "esp32-edge";

                    for (const auto& key : key_list) {
                        if (key->is_dirty() || (key->get_publish_topics() == CIOT_PublishTarget::ATTRIBUTES || key->get_publish_topics() == CIOT_PublishTarget::BOTH)) {
                            const char* name = key->get_name().c_str();
                            data[name] = nullptr;
                            write_key_to_json(data[name], key);
                            data_published_keys.push_back(key);
                        }
                    }

                    std::string data_message;
                    String payload;
                    serializeJson(data_container, payload);
                    data_message.assign(payload.c_str(), payload.length());
                    
                    //even if there's no dirty keys, edge device should still publish to the gateway for keep alive status
                    if (mqtt.publish(GATEWAY_DATA_TOPIC, data_message)) {
                        for (CIOT_DataKeyBase* key : data_published_keys) {
                            key->set_dirty(false);
                        }
                    }
                }
                
                else {
                    JsonDocument telemetry_container;
                    JsonDocument attributes_container;
                    JsonObject telemetry = telemetry_container.to<JsonObject>();
                    JsonObject attributes = attributes_container.to<JsonObject>();
                    std::vector<CIOT_DataKeyBase*> telemetry_published_keys;
                    std::vector<CIOT_DataKeyBase*> attributes_published_keys;

                    for (const auto& key : key_list) {
                        if (key->is_dirty()) {
                            CIOT_PublishTarget key_publish_topics = key->get_publish_topics();
                            bool publish_to_telemetry = (key_publish_topics == CIOT_PublishTarget::BOTH) || (key_publish_topics == CIOT_PublishTarget::TELEMETRY);
                            bool publish_to_attributes = (key_publish_topics == CIOT_PublishTarget::BOTH) || (key_publish_topics == CIOT_PublishTarget::ATTRIBUTES);

                            if (publish_to_telemetry) {
                                const char* name = key->get_name().c_str();
                                telemetry[name] = nullptr;
                                write_key_to_json(telemetry[name], key);
                                telemetry_published_keys.push_back(key);
                            }
                            if (publish_to_attributes) {
                                const char* name = key->get_name().c_str();
                                attributes[name] = nullptr;
                                write_key_to_json(attributes[name], key);
                                attributes_published_keys.push_back(key);
                            }
                        }
                    }

                    if (!telemetry_published_keys.empty()) {
                        String payload;
                        serializeJson(telemetry_container, payload);
                        const std::string message(payload.c_str(), payload.length());
                        if (mqtt.publish(TELEMETRY_TOPIC, message)) {
                            for (CIOT_DataKeyBase* key : telemetry_published_keys) {
                                key->set_dirty(false);
                            }
                        }
                    }
                    if (!attributes_published_keys.empty()) {
                        String payload;
                        serializeJson(attributes_container, payload);
                        const std::string message(payload.c_str(), payload.length());
                        if (mqtt.publish(ATTRIBUTES_TOPIC, message)) {
                            for (CIOT_DataKeyBase* key : attributes_published_keys) {
                                key->set_dirty(false);
                            }
                        }
                    }
                }
            }
            break;
        }

        case CIOT_FSMState::NONE:
        default:
            break;
    }
}

//stupid template stuff section
namespace {

//Check if params is the same type as key
bool key_params_type_check(CIOT_DataKeyBase* key, JsonVariantConst params){
    switch (key->get_type()) {
        case CIOT_DataKeyType::BOOL:
            return params.is<bool>();
        case CIOT_DataKeyType::INT:
            return params.is<int>();
        case CIOT_DataKeyType::UNSIGNED_INT:
            return params.is<unsigned int>();
        case CIOT_DataKeyType::FLOAT:
            return params.is<float>();
        case CIOT_DataKeyType::DOUBLE:
            return params.is<double>();
        case CIOT_DataKeyType::STRING:
            return params.is<std::string>();
        case CIOT_DataKeyType::NONE:
        default:
            return false;
    }
}

//Cast base key object into key with specific type
template <typename T>
bool write_json_to_key_template(CIOT_DataKeyBase* key, JsonVariantConst params){
    CIOT_DataKey<T>* typed_key = static_cast<CIOT_DataKey<T>*>(key);
    return typed_key->write(params.as<T>());
}

// Dispatch the write through the key's runtime type.
bool write_json_to_key(CIOT_DataKeyBase* key, JsonVariantConst params) {
    switch (key->get_type()) {
        case CIOT_DataKeyType::BOOL:
            return write_json_to_key_template<bool>(key, params);
        case CIOT_DataKeyType::INT:
            return write_json_to_key_template<int>(key, params);
        case CIOT_DataKeyType::UNSIGNED_INT:
            return write_json_to_key_template<unsigned int>(key, params);
        case CIOT_DataKeyType::FLOAT:
            return write_json_to_key_template<float>(key, params);
        case CIOT_DataKeyType::DOUBLE:
            return write_json_to_key_template<double>(key, params);
        case CIOT_DataKeyType::STRING:
            return write_json_to_key_template<std::string>(key, params);
        case CIOT_DataKeyType::NONE:
        default:
            return false;
    }
}

}

void CoreIOT::message_receive(char* topic, uint8_t* payload, unsigned int length) {
    if (topic == nullptr || payload == nullptr || length == 0) {
        return;
    }

    CIOT_MQTT_DEBUG(
        "Received payload from %s (%u bytes), message is: %.*s",
        topic,
        length,
        static_cast<int>(length),
        reinterpret_cast<const char*>(payload)
    );

    //pointer points to the character right after the last '/' which is the request ID
    const char* request_id_separator = std::strrchr(topic, '/');
    if (request_id_separator == nullptr || request_id_separator[1] == '\0') {
        return;
    }

    //The gateway RPC topic carries the method in the topic.
    if (device_type == CIOT_DeviceType::EDGE) {

        //Parsing device name, method and request_id stuff

        //Get positions of each tokens
        const std::string full_topic(topic == nullptr ? "" : topic);
        const std::string request_marker = "/request/";
        const std::size_t request_position = full_topic.find(request_marker); //request token position
        if (request_position == std::string::npos || request_position < 7U) {
            return;
        }

        const std::size_t method_position = request_position + request_marker.length(); //method is after request so plus the length of request
        const std::size_t id_position = full_topic.find('/', method_position); //the last '/' is the position of id
        if (id_position == std::string::npos || id_position == method_position || id_position + 1U >= full_topic.length()) {
            return;
        }

        //Extract each tokens into strings
        std::string device_name = full_topic.substr(7U, request_position - 7U); // after "sensor/"
        std::string method = full_topic.substr(method_position, id_position - method_position);
        std::string request_id = full_topic.substr(id_position + 1U);
        if (device_name.empty() || method.empty() || request_id.empty()) {
            CORE_IOT_DEBUG("Invalid gateway RPC topic: %s", topic);
            return;
        }
        else if (device_name != DEVICE_NAME) {
            CORE_IOT_DEBUG("RPC request not for this device: %s", device_name.c_str());
            return;
        }

        // The MQTT connector might sends ${params} as the payload.  It is therefore
        // a JSON value (true, 12, null, or an object), rather than the normal
        // ThingsBoard device-RPC envelope containing method and params.
        JsonDocument params_document;
        JsonVariantConst params;
        bool unresolved_params = false;
        if (deserializeJson(params_document, payload, length)) {
            CORE_IOT_DEBUG("Invalid gateway RPC payload for %s", method.c_str());
            return;
        }

        params = params_document.as<JsonVariantConst>();

        // If payload is a string, then cast to a char array and check if it's "${params}" (with quotes)
        if (params.is<const char*>()) {
            const char* value = params.as<const char*>();

            if (value != nullptr && strcmp(value, "${params}") == 0) {
                unresolved_params = true;
            }
        }

        std::string key_name = method;
        JsonDocument response_document;
        JsonVariant response = response_document.to<JsonVariant>();

        // Find the matching key; null params read it, and typed params update it.
        for (const auto& key : key_list) {
            if (key->get_name() == key_name) {
                if (!params.isNull() && !unresolved_params && key_params_type_check(key, params)) {
                    write_json_to_key(key, params);
                }

                write_key_to_json(response, key);
                break;
            }
        }

        const std::string response_topic = GATEWAY_UPDATE_TOPIC + method + "/" + request_id;
        String serialized;
        serializeJson(response_document, serialized);

        mqtt.publish(response_topic, std::string(serialized.c_str(), serialized.length()));
    
    }
    else {
        
        //Parse the receive message
        JsonDocument request;
        if (deserializeJson(request, payload, length)) {
            return;
        }

        //get key_name in the method field
        const char* key_name  = request["method"] | "";
        if (key_name [0] == '\0') {
            return;
        }

        //get the param field
        const JsonVariantConst params = request["params"];
        JsonDocument response_document;
        JsonVariant response = response_document.to<JsonVariant>();

        // Find the matching key; null params read it, and typed params update it.
        for (const auto& key : key_list) {
            if (key->get_name() == key_name) {
                if (!params.isNull() && key_params_type_check(key, params)) {
                    write_json_to_key(key, params);
                }

                write_key_to_json(response, key);
                break;
            }
        }

        const std::string response_topic = std::string(UPDATE_TOPIC) + (request_id_separator + 1);
        String serialized;
        serializeJson(response_document, serialized);

        mqtt.publish(response_topic, std::string(serialized.c_str(), serialized.length()));
    
    }
}


template bool CoreIOT::add_key(CIOT_DataKey<bool>& key);
template bool CoreIOT::add_key(CIOT_DataKey<int>& key);
template bool CoreIOT::add_key(CIOT_DataKey<unsigned int>& key);
template bool CoreIOT::add_key(CIOT_DataKey<float>& key);
template bool CoreIOT::add_key(CIOT_DataKey<double>& key);
template bool CoreIOT::add_key(CIOT_DataKey<std::string>& key);

template bool CoreIOT::write_key<bool>(std::string name, bool input_value);
template bool CoreIOT::write_key<int>(std::string name, int input_value);
template bool CoreIOT::write_key<unsigned int>(std::string name, unsigned int input_value);
template bool CoreIOT::write_key<float>(std::string name, float input_value);
template bool CoreIOT::write_key<double>(std::string name, double input_value);
template bool CoreIOT::write_key<std::string>(std::string name, std::string input_value);

template bool CoreIOT::read_key<bool>(std::string name, bool& value);
template bool CoreIOT::read_key<int>(std::string name, int& value);
template bool CoreIOT::read_key<unsigned int>(std::string name, unsigned int& value);
template bool CoreIOT::read_key<float>(std::string name, float& value);
template bool CoreIOT::read_key<double>(std::string name, double& value);
template bool CoreIOT::read_key<std::string>(std::string name, std::string& value);
