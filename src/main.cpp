#include <Arduino.h>
#include <FastLED.h>
#include <WiFi.h>
#include <WebSocketsServer.h>
#include <ArduinoJson.h>
#include "animations.h"

#define DATA_PIN 5
#define WS_PORT 81

const char *ssid = WIFI_SSID;
const char *password = WIFI_PASS;

CRGB leds[NUM_LEDS];
WebSocketsServer webSocket(WS_PORT);
bool manualMode = false;

int xyToIndex(int x, int y)
{
  return y * WIDTH + x;
}

void setPixel(int x, int y, CRGB color)
{
  if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT)
    return;
  leds[xyToIndex(x, y)] = color;
}

CRGB hexToCRGB(const char *hex)
{
  if (hex[0] == '#')
    hex++;
  long number = strtol(hex, NULL, 16);
  return CRGB((number >> 16) & 0xFF, (number >> 8) & 0xFF, number & 0xFF);
}

// --- State helpers ---

void buildState(String &out)
{
  JsonDocument doc;
  JsonArray arr = doc["leds"].to<JsonArray>();
  char hex[8];
  for (int i = 0; i < NUM_LEDS; i++)
  {
    sprintf(hex, "#%02x%02x%02x", leds[i].r, leds[i].g, leds[i].b);
    arr.add(hex);
  }
  doc["type"] = "state";
  doc["anim"] = manualMode ? "" : animations[currentAnim].name;
  serializeJson(doc, out);
}

void sendState(uint8_t clientNum)
{
  String out;
  buildState(out);
  webSocket.sendTXT(clientNum, out);
}

void broadcastState()
{
  String out;
  buildState(out);
  webSocket.broadcastTXT(out);
}

// --- WebSocket handlers ---

void handleSetPixel(JsonDocument &doc)
{
  int x = doc["x"];
  int y = doc["y"];
  const char *color = doc["color"];
  setPixel(x, y, hexToCRGB(color));
  Serial.printf("setPixel %d,%d -> %s\n", x, y, color);
}

void handlePixels(JsonDocument &doc)
{
  JsonArray pixels = doc["pixels"].as<JsonArray>();
  for (JsonObject pixel : pixels)
  {
    int x = pixel["x"];
    int y = pixel["y"];
    const char *color = pixel["color"];
    setPixel(x, y, hexToCRGB(color));
  }
  Serial.printf("set %d pixels\n", pixels.size());
}

void webSocketEvent(uint8_t num, WStype_t type, uint8_t *payload, size_t length)
{
  switch (type)
  {
  case WStype_DISCONNECTED:
    Serial.printf("[%u] Disconnected\n", num);
    break;

  case WStype_CONNECTED:
  {
    IPAddress ip = webSocket.remoteIP(num);
    Serial.printf("[%u] Connected from %d.%d.%d.%d\n", num, ip[0], ip[1], ip[2], ip[3]);
    sendState(num);
    break;
  }

  case WStype_TEXT:
  {
    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, payload, length);
    if (error)
    {
      Serial.printf("JSON error: %s\n", error.c_str());
      return;
    }

    if (doc["clear"].as<bool>())
    {
      FastLED.clear();
      manualMode = true;
      broadcastState();
      Serial.println("clear");
      break;
    }

    if (doc["getState"].as<bool>())
    {
      sendState(num);
      break;
    }

    if (doc["auto"].as<bool>())
    {
      manualMode = false;
      Serial.printf("auto mode: %s\n", animations[currentAnim].name);
      break;
    }

    if (doc.containsKey("animation"))
    {
      setAnimation(doc["animation"]);
      manualMode = false;
      break;
    }

    if (doc["nextAnim"].as<bool>())
    {
      currentAnim = (currentAnim + 1) % ANIM_COUNT;
      FastLED.clear();
      manualMode = false;
      Serial.printf("animation: %s\n", animations[currentAnim].name);
      break;
    }

    if (doc["prevAnim"].as<bool>())
    {
      currentAnim = (currentAnim - 1 + ANIM_COUNT) % ANIM_COUNT;
      FastLED.clear();
      manualMode = false;
      Serial.printf("animation: %s\n", animations[currentAnim].name);
      break;
    }

    if (doc.containsKey("brightness"))
    {
      int b = doc["brightness"];
      FastLED.setBrightness(constrain(b, 0, 255));
      Serial.printf("brightness %d\n", b);
      break;
    }

    if (doc.containsKey("pixels"))
    {
      manualMode = true;
      handlePixels(doc);
      broadcastState();
      break;
    }

    if (doc.containsKey("x") && doc.containsKey("y") && doc.containsKey("color"))
    {
      manualMode = true;
      handleSetPixel(doc);
      broadcastState();
      break;
    }

    Serial.printf("Unknown message: %s\n", (const char *)payload);
    break;
  }

  default:
    break;
  }
}

void setup()
{
  FastLED.addLeds<WS2812B, DATA_PIN, GRB>(leds, NUM_LEDS);
  FastLED.setBrightness(5);
  Serial.begin(115200);
  delay(1000);

  WiFi.begin(ssid, password);
  Serial.println("\nConnecting");

  while (WiFi.status() != WL_CONNECTED)
  {
    Serial.print(".");
    delay(100);
  }

  Serial.println("\nConnected to the WiFi network");
  Serial.print("Local ESP32 IP: ");
  Serial.println(WiFi.localIP());
  Serial.printf("WebSocket server on ws://%s:%d\n", WiFi.localIP().toString().c_str(), WS_PORT);

  webSocket.begin();
  webSocket.onEvent(webSocketEvent);
  Serial.println("WebSocket server started");
  Serial.printf("animation: %s\n", animations[currentAnim].name);
}

void loop()
{
  webSocket.loop();

  if (!manualMode)
  {
    Animation &anim = animations[currentAnim];
    EVERY_N_MILLISECONDS(anim.interval)
    {
      anim.draw();
    }

    EVERY_N_MILLISECONDS(200)
    {
      String out;
      buildState(out);
      webSocket.broadcastTXT(out);
    }
  }

  FastLED.show();
  delay(10);
}
