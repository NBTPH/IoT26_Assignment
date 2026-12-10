// #include <global.h>
// #define LED_PIN 2

// const char *ssid = WIFI_SSID; // Enter your WiFi name
// const char *password = WIFI_PASSWORD;  // Enter WiFi password

// WiFiClient netClient;
// CoreIOT coreiot(netClient);

// void on_change(const bool& param){
//     digitalWrite(LED_PIN, param);
// }

// void setup(){
//     //Connects WiFi
//     Serial.begin(115200);
//     WiFi.begin(ssid, password);
//     while (WiFi.status() != WL_CONNECTED) {
//         delay(500);
//         Serial.println("Connecting to WiFi..");
//     }

//     Serial.println("WiFi Connected!");
//     Serial.print("IP Address assigned: ");
//     Serial.println(WiFi.localIP());

//     //Initialize CoreIoT library
//     coreiot.begin();

//     //Make data keys and add it to the library (boolean type to control LED)
//     CIOT_DataKey<bool> led("LED", false, on_change, CIOT_PublishTarget::ATTRIBUTES);
//     coreiot.add_key(led);

//     pinMode(LED_PIN, OUTPUT);
// }

// void loop(){
//     //library service
//     coreiot.loop();
// }