// Device identity used by the ThingsBoard MQTT gateway connector.
#define DEVICE_NAME "COLLECT_ESP32"
#define DEVICE_PROFILE "default"

//Broker platform
#define BROKER_URL "app.coreiot.io"
#define BROKER_PORT 0U
#define USE_ACCESS_TOKEN true
#define GATEWAY_IP "0.0.0.0"
#define GATEWAY_PORT 0U

//Credentials config
#define ACCESS_TOKEN ""
#define CLIENT_ID ""
#define USERNAME ""
#define PASSWORD ""

//Timing configs
#define PUBLISH_INTERVAL_MS 0U
#define INSTANT_PUBLISH false //use with caution when device is an edge

//Library config
#define MAX_DATA_KEYS 10
#define DEBUG_LEVEL 4
#define MQTT_CONNECT_RETRY_NUM 5
#define MQTT_CONNECT_RETRY_INTERVAL_MS 1000
