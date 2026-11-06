#include <CoreIOT.h>
#include <CIOT_Debug.h>
#include <ArduinoJson.h>
#include <cstring>
#include <functional>
#include <new>

CoreIOT::CoreIOT(Client& client) {
    mqtt.setClient(client);
}

CoreIOT::~CoreIOT() {
    for (CIOT_DataKeyBase* key : key_list) {
        delete key;
    }
    key_list.clear();
}

bool CoreIOT::init() {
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
    state = INITIALIZED;

    CORE_IOT_DEBUG("Initialized!");

    return true;
}

bool CoreIOT::subscribe_topics() {
    return mqtt.subscribe(CONTROL_TOPIC);
}

void CoreIOT::on_mqtt_connect() {
    if (subscribe_topics()) {
        state = CONNECTED;
        publish_timer = millis();
    } else {
        state = DISCONNECTED;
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

void CoreIOT::loop() {
    const unsigned long current_time = millis();

    switch (state) {
        case INITIALIZED:
            if(reconnect_attempt > MQTT_CONNECT_RETRY_NUM){
                //handler here
            }
            else{
                state = DISCONNECTED;
            }
            break;
        
        
        case DISCONNECTED:
            if (current_time - reconnect_timer < MQTT_CONNECT_RETRY_INTERVAL_MS) {
                break;
            }
            
            if (reconnect_attempt > MQTT_CONNECT_RETRY_NUM){
                state = INITIALIZED;
            }
            
            reconnect_attempt++;
            reconnect_timer = current_time;
            CORE_IOT_DEBUG("Attempts to connect to MQTT Broker %d", reconnect_attempt);
            if (!mqtt.connect()) {
                state = DISCONNECTED;
            }
            break;

        
        case CONNECTED: {
            mqtt.loop();
            
            if (!mqtt.is_connected()) {
                state = DISCONNECTED;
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

                //List of json keys that's going to be publish to each topic accordingly  
                JsonDocument telemetry_container;
                JsonDocument attributes_container;
                JsonObject telemetry = telemetry_container.to<JsonObject>();
                JsonObject attributes = attributes_container.to<JsonObject>();
                
                //List of keys that's going to be publish to each topic accordingly  
                std::vector<CIOT_DataKeyBase*> telemetry_published_keys;
                std::vector<CIOT_DataKeyBase*> attributes_published_keys;

                //Construct key-value pairs list of keys that's going to be publish to each topic accordingly in JsonObject 
                for (const auto& key : key_list) {
                    if (key->is_dirty()) {

                        CIOT_PublishTarget key_publish_topics = key->get_publish_topics();

                        bool publish_to_telemetry = (key_publish_topics == CIOT_PublishTarget::BOTH) || (key_publish_topics == CIOT_PublishTarget::TELEMETRY);
                        bool publish_to_attributes = (key_publish_topics == CIOT_PublishTarget::BOTH) || (key_publish_topics == CIOT_PublishTarget::ATTRIBUTES);
                        
                        if (publish_to_telemetry) {
                            telemetry[key->get_name().c_str()] = key->to_str();
                            telemetry_published_keys.push_back(key);
                        }
                        if (publish_to_attributes) {
                            attributes[key->get_name().c_str()] = key->to_str();
                            attributes_published_keys.push_back(key);
                        }
                    }
                }

                //Construct string from the list of json elements and publish accordingly
                std::string telemetry_message;
                std::string attributes_message;

                if (!telemetry_published_keys.empty()) {
                    String payload;
                    serializeJson(telemetry_container, payload);
                    telemetry_message.assign(payload.c_str(), payload.length());
                    
                    if (mqtt.publish(TELEMETRY_TOPIC, telemetry_message)) {
                        for (CIOT_DataKeyBase* key : telemetry_published_keys) {
                            key->set_dirty(false);
                        }
                    }

                }
                if (!attributes_published_keys.empty()) {
                    String payload;
                    serializeJson(attributes_container, payload);
                    attributes_message.assign(payload.c_str(), payload.length());
                    
                    if (mqtt.publish(ATTRIBUTES_TOPIC, attributes_message)) {
                        for (CIOT_DataKeyBase* key : attributes_published_keys) {
                            key->set_dirty(false);
                        }
                    }

                }
            }
            break;
        }

        case NONE:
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
bool write_json_key(CIOT_DataKeyBase* key, JsonVariantConst params){
    CIOT_DataKey<T>* typed_key = static_cast<CIOT_DataKey<T>*>(key);
    return typed_key->write(params.as<T>());
}

// Dispatch the write through the key's runtime type.
bool write_json_key(CIOT_DataKeyBase* key, JsonVariantConst params) {
    switch (key->get_type()) {
        case CIOT_DataKeyType::BOOL:
            return write_json_key<bool>(key, params);
        case CIOT_DataKeyType::INT:
            return write_json_key<int>(key, params);
        case CIOT_DataKeyType::UNSIGNED_INT:
            return write_json_key<unsigned int>(key, params);
        case CIOT_DataKeyType::FLOAT:
            return write_json_key<float>(key, params);
        case CIOT_DataKeyType::DOUBLE:
            return write_json_key<double>(key, params);
        case CIOT_DataKeyType::STRING:
            return write_json_key<std::string>(key, params);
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
    std::string response = "null";

    // Find the matching key; null params read it, and typed params update it.
    for (const auto& key : key_list) {
        if (key->get_name() == key_name) {

            //If params is not null, which means this is a control request, so we have to write the control value into the current key
            if (!params.isNull() && key_params_type_check(key, params)){
                write_json_key(key, params);
            }
            
            //Construct reponse (raw string has to be comparmentalized into valid json string)
            response = key->to_str();
            if (key->get_type() == CIOT_DataKeyType::STRING) {
                JsonDocument response_document;
                response_document.set(response.c_str());

                String serialized_response;
                serializeJson(response_document, serialized_response);
                response.assign(serialized_response.c_str(), serialized_response.length());
            }
                    
            break;
        }
    }

    const std::string response_topic = std::string(UPDATE_TOPIC) + (request_id_separator + 1);
    mqtt.publish(response_topic, response);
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
