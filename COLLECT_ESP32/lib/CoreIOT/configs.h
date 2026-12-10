// Device identity used by the ThingsBoard MQTT gateway connector.
#define DEVICE_NAME "COLLECT_ESP32"
#define DEVICE_PROFILE "default"

//Broker platform
#define BROKER_URL "app.coreiot.io"
#define BROKER_PORT 1883U
#define USE_ACCESS_TOKEN true
#define GATEWAY_IP "192.168.1.28"
#define GATEWAY_PORT 1883U

//Credentials config
#define ACCESS_TOKEN "SeOeD56tDpZdhrR1EbRT"
#define CLIENT_ID "ESP32-NODEMCU"
#define USERNAME "esp32"
#define PASSWORD "7678"

//IoT platforms
#define TELEMETRY_TOPIC "v1/devices/me/telemetry"
#define CONTROL_TOPIC "v1/devices/me/rpc/request/+"
#define UPDATE_TOPIC "v1/devices/me/rpc/response/"
#define ATTRIBUTES_TOPIC "v1/devices/me/attributes"

#define GATEWAY_DATA_TOPIC "sensor/data"
#define GATEWAY_CONTROL_TOPIC "sensor/" DEVICE_NAME "/request/+/+"
#define GATEWAY_UPDATE_TOPIC "sensor/" DEVICE_NAME "/response/"

//Timing configs
#define PUBLISH_INTERVAL_MS 1000U
#define INSTANT_PUBLISH false //use with caution when device is an edge

//Library config
#define MAX_DATA_KEYS 10
#define DEBUG_LEVEL 4
#define MQTT_CONNECT_RETRY_NUM 5
#define MQTT_CONNECT_RETRY_INTERVAL_MS 1000
