#ifndef _CIOT_MQTT_H_
#define _CIOT_MQTT_H_

#include <Arduino.h>
#include <PubSubClient.h>
#include <functional>
#include <string>

class CIOT_MQTT {
private:
    PubSubClient mqtt;
    std::string client_id;
    std::string username;
    std::string password;
    std::string access_token;
    std::function<void()> connect_callback;
    std::function<void()> publish_callback;
    std::function<void()> subscribe_callback;
public:
    CIOT_MQTT();
    void setClient(Client& client);
    void setGateway(const char * ip, uint16_t port);

    bool subscribe(const std::string& topic);
    bool publish(const std::string& topic, const std::string& msg);

    void set_credentials(const std::string& client_id, const std::string& username, const std::string& password);
    void set_access_token(const std::string& access_token);
    bool connect();
    bool is_connected();
    void loop();

    void on_connect(std::function<void()> callback);
    void on_message(std::function<void(char*, uint8_t*, unsigned int)> callback);
    void on_publish(std::function<void()> callback);
    void on_subscribe(std::function<void()> callback);
};

#endif
