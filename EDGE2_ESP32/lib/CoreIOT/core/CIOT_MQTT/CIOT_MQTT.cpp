
#include <CIOT_MQTT.h>
#include <CIOT_Debug.h>
#include <configs.h>

CIOT_MQTT::CIOT_MQTT(){
    mqtt.setServer(BROKER_URL, BROKER_PORT);
}

void CIOT_MQTT::setClient(Client& client){
    mqtt.setClient(client);
}

void CIOT_MQTT::setGateway(const char * ip, uint16_t port){
    mqtt.setServer(ip, port);
}

bool CIOT_MQTT::subscribe(const std::string& topic){
    if (!mqtt.connected() || topic.empty()) {
        return false;
    }

    const char* topic_raw_str = topic.c_str();
    const bool subscribed = mqtt.subscribe(topic_raw_str);
    
    if (subscribed ) {
        CIOT_MQTT_DEBUG("Successfully subcribed to %s", topic_raw_str);
        if (subscribe_callback) {
            subscribe_callback();
        }
    }
    return subscribed;
}

bool CIOT_MQTT::publish(const std::string& topic, const std::string& msg){
    if (!mqtt.connected() || topic.empty()) {
        return false;
    }

    const char* topic_raw_str = topic.c_str();
    const char* msg_raw_str = msg.c_str();
    const bool published = mqtt.publish(topic_raw_str , msg_raw_str);
    
    if (published) {
        CIOT_MQTT_DEBUG("Successfully published to %s with message: %s", topic_raw_str, msg_raw_str);
        if (publish_callback) {
            publish_callback();
        }
    }
    
    return published;
}

void CIOT_MQTT::set_credentials(const std::string& input_client_id, const std::string& input_username, const std::string& input_password){
    client_id = input_client_id;
    username = input_username;
    password = input_password;
}

void CIOT_MQTT::set_access_token(const std::string& input_access_token){
    access_token = input_access_token;
}

bool CIOT_MQTT::connect(){
    bool connect_result = false;
    if (USE_ACCESS_TOKEN) {
        if (access_token.empty()) {
            return false;
        }
        
        const char* token_raw_str = access_token.c_str();
        CIOT_MQTT_DEBUG("Attempt to connect to broker using access token: %s", token_raw_str);
        connect_result = mqtt.connect(client_id.c_str(), token_raw_str, "");
    } 
    else {
        if (client_id.empty() || username.empty()) {
            return false;
        }
        
        const char* cid_raw_str = client_id.c_str();
        const char* username_raw_str = username.c_str();
        const char* password_raw_str = password.c_str();

        CIOT_MQTT_DEBUG("Attempt to connect to broker using following credentials: \r\n - Client ID: %s\r\n - Username: %s\r\n - Password: %s\r", cid_raw_str, username_raw_str, password_raw_str);
        connect_result = mqtt.connect(client_id.c_str(), username.c_str(), password.c_str());
    }

    if (connect_result) {
        CIOT_MQTT_DEBUG("Connected to broker successfully!");
        if (connect_callback) {
            connect_callback();
        }
    }

    return connect_result;
}

bool CIOT_MQTT::is_connected(){
    return mqtt.connected();
}

void CIOT_MQTT::loop() {
    mqtt.loop();
}

void CIOT_MQTT::on_connect(std::function<void()> callback) {
    connect_callback = callback;
}

void CIOT_MQTT::on_message(std::function<void(char*, uint8_t*, unsigned int)> callback){
    mqtt.setCallback(callback);
}

void CIOT_MQTT::on_publish(std::function<void()> callback) {
    publish_callback = callback;
}

void CIOT_MQTT::on_subscribe(std::function<void()> callback) {
    subscribe_callback = callback;
}
