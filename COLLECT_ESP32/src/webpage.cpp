#include <webpage.h>

#include <ArduinoJson.h>
#include <WebServer.h>
#include <cctype>
#include <cstring>
#include <string>

namespace {
constexpr unsigned int FAN_MAX_VALUE = 4095;

WebServer server(80);
bool routesInitialized = false;
bool serverStarted = false;

extern const char index_html_start[] asm("_binary_webpage_index_html_start");
extern const char style_css_start[] asm("_binary_webpage_style_css_start");
extern const char script_js_start[] asm("_binary_webpage_script_js_start");

bool isValidHexColor(const std::string& color) {
  if (color.size() != 7 || color[0] != '#') return false;
  for (size_t i = 1; i < color.size(); ++i) {
    if (!std::isxdigit(static_cast<unsigned char>(color[i]))) return false;
  }
  return true;
}

void sendJsonError(int statusCode, const char* message) {
  JsonDocument response;
  response["ok"] = false;
  response["error"] = message;
  String body;
  serializeJson(response, body);
  server.send(statusCode, "application/json; charset=utf-8", body);
}

void handleHome() {
  server.sendHeader("Cache-Control", "no-store");
  server.send_P(200, "text/html; charset=utf-8", index_html_start);
}

void handleStyle() {
  server.sendHeader("Cache-Control", "no-store");
  server.send_P(200, "text/css; charset=utf-8", style_css_start);
}

void handleScript() {
  server.sendHeader("Cache-Control", "no-store");
  server.send_P(200, "application/javascript; charset=utf-8", script_js_start);
}

void handleStatus() {
  JsonDocument status;
  JsonObject registered = status["registered"].to<JsonObject>();

  float temperature = 0.0f;
  if (coreiot.read_key<float>("temperature", temperature)) {
    status["temperature"] = temperature;
    registered["temperature"] = true;
  } else {
    status["temperature"] = nullptr;
    registered["temperature"] = false;
  }

  float humidity = 0.0f;
  if (coreiot.read_key<float>("humidity", humidity)) {
    status["humidity"] = humidity;
    registered["humidity"] = true;
  } else {
    status["humidity"] = nullptr;
    registered["humidity"] = false;
  }

  unsigned int gas = 0;
  if (coreiot.read_key<unsigned int>("gas", gas)) {
    status["gas"] = gas;
    registered["gas"] = true;
  } else {
    status["gas"] = nullptr;
    registered["gas"] = false;
  }

  float tinyml = 0.0f;
  if (coreiot.read_key<float>("tinyml", tinyml)) {
    status["tinyml"] = tinyml;
    registered["tinyml"] = true;
  } else {
    status["tinyml"] = nullptr;
    registered["tinyml"] = false;
  }

  bool light1 = false;
  if (coreiot.read_key<bool>("light1", light1)) {
    status["light1"] = light1;
    registered["light1"] = true;
  } else {
    status["light1"] = nullptr;
    registered["light1"] = false;
  }

  bool light2 = false;
  if (coreiot.read_key<bool>("light2", light2)) {
    status["light2"] = light2;
    registered["light2"] = true;
  } else {
    status["light2"] = nullptr;
    registered["light2"] = false;
  }

  unsigned int fan = 0;
  if (coreiot.read_key<unsigned int>("fan", fan)) {
    status["fan"] = fan;
    registered["fan"] = true;
  } else {
    status["fan"] = nullptr;
    registered["fan"] = false;
  }

  std::string neo;
  if (coreiot.read_key<std::string>("neo", neo)) {
    status["neo"] = neo.c_str();
    registered["neo"] = true;
  } else {
    status["neo"] = nullptr;
    registered["neo"] = false;
  }

  status["ip"] = WiFi.localIP().toString();

  String response;
  serializeJson(status, response);
  server.send(200, "application/json; charset=utf-8", response);
}

void handleControl() {
  JsonDocument command;
  if (deserializeJson(command, server.arg("plain")) || !command.is<JsonObject>()) {
    sendJsonError(400, "Invalid JSON");
    return;
  }

  bool hasLight1 = false;
  bool hasLight2 = false;
  bool hasFan = false;
  bool hasNeo = false;
  bool light1Value = false;
  bool light2Value = false;
  unsigned int fanValue = 0;
  std::string neoValue;

  for (JsonPairConst pair : command.as<JsonObjectConst>()) {
    const std::string key = pair.key().c_str();
    const JsonVariantConst value = pair.value();

    if (key == "light1" && value.is<bool>()) {
      hasLight1 = true;
      light1Value = value.as<bool>();
    } else if (key == "light2" && value.is<bool>()) {
      hasLight2 = true;
      light2Value = value.as<bool>();
    } else if (key == "fan" && (value.is<int>() || value.is<unsigned int>())) {
      const long parsedValue = value.as<long>();
      if (parsedValue < 0 || parsedValue > FAN_MAX_VALUE) {
        sendJsonError(400, "Fan value must be between 0 and 4095");
        return;
      }
      hasFan = true;
      fanValue = static_cast<unsigned int>(parsedValue);
    } else if (key == "neo" && value.is<const char*>()) {
      neoValue = value.as<std::string>();
      if (!isValidHexColor(neoValue)) {
        sendJsonError(400, "Neo color must use the #RRGGBB format");
        return;
      }
      hasNeo = true;
    } else {
      sendJsonError(400, "Unsupported control field or data type");
      return;
    }
  }

  if (!hasLight1 && !hasLight2 && !hasFan && !hasNeo) {
    sendJsonError(400, "No valid control fields provided");
    return;
  }

  bool currentLight1 = false;
  bool currentLight2 = false;
  unsigned int currentFan = 0;
  std::string currentNeo;
  if ((hasLight1 && !coreiot.read_key<bool>("light1", currentLight1)) ||
      (hasLight2 && !coreiot.read_key<bool>("light2", currentLight2)) ||
      (hasFan && !coreiot.read_key<unsigned int>("fan", currentFan)) ||
      (hasNeo && !coreiot.read_key<std::string>("neo", currentNeo))) {
    sendJsonError(503, "A requested EDGE2 key has not been registered");
    return;
  }

  bool writeOk = true;
  if (hasLight1 && currentLight1 != light1Value) {
    const bool result = coreiot.write_key<bool>("light1", light1Value);
    Serial.printf("[WEB] Control light1: %s\n", light1Value ? "true" : "false");
    writeOk = result && writeOk;
  }
  if (hasLight2 && currentLight2 != light2Value) {
    const bool result = coreiot.write_key<bool>("light2", light2Value);
    Serial.printf("[WEB] Control light2: %s\n", light2Value ? "true" : "false");
    writeOk = result && writeOk;
  }
  if (hasFan && currentFan != fanValue) {
    const bool result = coreiot.write_key<unsigned int>("fan", fanValue);
    Serial.printf("[WEB] Control fan: %u\n", fanValue);
    writeOk = result && writeOk;
  }
  if (hasNeo && currentNeo != neoValue) {
    const bool result = coreiot.write_key<std::string>("neo", neoValue);
    Serial.printf("[WEB] Control neo: %s\n", neoValue.c_str());
    writeOk = result && writeOk;
  }

  if (!writeOk) {
    sendJsonError(503, "Unable to update a requested key");
    return;
  }

  server.send(200, "application/json", "{\"ok\":true}");
}
}  // namespace

void Webpage_Init() {
  if (routesInitialized) return;
  server.on("/", HTTP_GET, handleHome);
  server.on("/style.css", HTTP_GET, handleStyle);
  server.on("/script.js", HTTP_GET, handleScript);
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/control", HTTP_POST, handleControl);
  routesInitialized = true;
}

void Webpage_HandleClient() {
  if (!routesInitialized) Webpage_Init();
  if (WiFi.status() != WL_CONNECTED) return;

  if (!serverStarted) {
    server.begin();
    serverStarted = true;
    vTaskDelay (pdMS_TO_TICKS(3000));
    Serial.printf("[T07] Web server started at http://%s/\n", WiFi.localIP().toString().c_str());
  }

  server.handleClient();
}
