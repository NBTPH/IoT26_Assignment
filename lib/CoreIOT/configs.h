#define EXTERNAL_GATEWAY false

//Broker platform
#define BROKER_URL "app.coreiot.io"
#define BROKER_PORT 1883U
#define USE_ACCESS_TOKEN true

//Credentials config
#define ACCESS_TOKEN ""
#define CLIENT_ID ""
#define USERNAME ""
#define PASSWORD ""

//IoT platforms
#define TELEMETRY_TOPIC "v1/devices/me/telemetry"
#define CONTROL_TOPIC "v1/devices/me/rpc/request/+"
#define UPDATE_TOPIC "v1/devices/me/rpc/response/"
#define ATTRIBUTES_TOPIC "v1/devices/me/attributes"

//Timing configs
#define PUBLISH_INTERVAL_MS 1000U
#define INSTANT_PUBLISH false

//Library config
#define MAX_DATA_KEYS 10
#define DEBUG_LEVEL 0
#define MQTT_CONNECT_RETRY_NUM 5
#define MQTT_CONNECT_RETRY_INTERVAL_MS 1000