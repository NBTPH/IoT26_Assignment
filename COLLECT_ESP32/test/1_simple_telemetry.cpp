// #include <global.h>

// const char *ssid = WIFI_SSID; // Enter your WiFi name
// const char *password = WIFI_PASSWORD;  // Enter WiFi password

// WiFiClient netClient;
// CoreIOT coreiot(netClient);

// unsigned int timer = millis();

// // void setup(){
// //     //Create random engine
// //     randomSeed(analogRead(0));
    
// //     //Connects WiFi
// //     Serial.begin(115200);
// //     WiFi.begin(ssid, password);
// //     while (WiFi.status() != WL_CONNECTED) {
// //         delay(500);
// //         Serial.println("Connecting to WiFi..");
// //     }

// //     Serial.println("WiFi Connected!");
// //     Serial.print("IP Address assigned: ");
// //     Serial.println(WiFi.localIP());

// //     //Initialize CoreIoT library
// //     coreiot.begin();

// //     //Make data keys and add it to the library (one interger type and one float type)
// //     CIOT_DataKey<int> ran_int("RANINT", 0, nullptr, CIOT_PublishTarget::TELEMETRY);
// //     CIOT_DataKey<float> ran_float("RANFLOAT", 0, nullptr, CIOT_PublishTarget::TELEMETRY);
// //     coreiot.add_key(ran_int);
// //     coreiot.add_key(ran_float);
// // }

// // void loop(){
// //     unsigned int current_time = millis();

// //     //Generate random value every 5 seconds and assign them to the library keys
// //     if(current_time - timer > 2000){
// //         timer = current_time;

// //         int int_value = random(0, 100);
// //         float f_value = static_cast<float>(random(0, 10000)) / 100.0f;

// //         coreiot.write_key("RANINT", int_value);
// //         coreiot.write_key("RANFLOAT", f_value);
// //     }

// //     //library service
// //     coreiot.loop();
// // }