/*
 * Arducam Mega 3MP + ESP8266: capture a JPEG and serve it over WiFi.
 *
 * Wiring (hardware SPI):
 *   Camera SCK  -> GPIO14 (D5)
 *   Camera MISO -> GPIO12 (D6)
 *   Camera MOSI -> GPIO13 (D7)
 *   Camera CS   -> GPIO4  (D2)   (avoids GPIO15's boot-level restriction)
 *   Camera VCC  -> 3V3,  GND -> GND
 *
 * Browse to http://<esp-ip>/         for a simple page
 *           http://<esp-ip>/capture  for a fresh JPEG
 */

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include "Arducam_Mega.h"

// ---------- Settings ----------
const char *WIFI_SSID = "lizid ppl";
const char *WIFI_PASS = "lyndonbj";

const uint8_t CAM_CS_PIN = 4;   // GPIO4 (D2)                      // GPIO4
const CAM_IMAGE_MODE IMAGE_SIZE = CAM_IMAGE_MODE_QVGA; // 320x240; try _VGA (640x480) later
const size_t CHUNK_SIZE = 255;                         // readBuff takes a uint8_t length
// ------------------------------

Arducam_Mega myCAM(CAM_CS_PIN);
ESP8266WebServer server(80);
bool cameraReady = false;

void handleRoot() {
  String html =
      "<!DOCTYPE html><html><head><meta name='viewport' "
      "content='width=device-width,initial-scale=1'><title>Arducam Mega</title></head>"
      "<body style='font-family:sans-serif;text-align:center'>"
      "<h2>Arducam Mega 3MP</h2>"
      "<img id='pic' src='/capture' style='max-width:100%'><br><br>"
      "<button onclick=\"document.getElementById('pic').src='/capture?t='+Date.now()\">"
      "Take photo</button></body></html>";
  server.send(200, "text/html", html);
}

void handleCapture() {
  if (!cameraReady) {
    server.send(500, "text/plain", "Camera not initialised");
    return;
  }

  // Take the picture (the camera stores it internally until we read it out)
  if (myCAM.takePicture(IMAGE_SIZE, CAM_IMAGE_PIX_FMT_JPG) != CAM_ERR_SUCCESS) {
    server.send(500, "text/plain", "Capture failed");
    return;
  }

  uint32_t total = myCAM.getTotalLength();
  if (total == 0) {
    server.send(500, "text/plain", "Empty image");
    return;
  }

  // Send headers first, then stream the image in small chunks so we never
  // need to hold the whole JPEG in the ESP8266's limited RAM.
  server.setContentLength(total);
  server.send(200, "image/jpeg", "");

  uint8_t buf[CHUNK_SIZE];
  while (myCAM.getReceivedLength() > 0) {
    uint8_t n = myCAM.readBuff(buf, CHUNK_SIZE);
    if (n == 0) break;
    server.sendContent((const char *)buf, n);
    yield(); // keep the WiFi stack and watchdog happy
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println();
  Serial.println("Booting...");

  // WiFi first
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("Connecting to WiFi");
  int tries = 0;
  while (WiFi.status() != WL_CONNECTED && tries < 40) {
    delay(500);
    Serial.print(".");
    tries++;
  }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Open http://");
    Serial.println(WiFi.localIP());
  } else {
    Serial.printf("WiFi failed, status %d\n", WiFi.status());
  }

  // Camera, with retries
  for (int i = 0; i < 3 && !cameraReady; i++) {
    Serial.println("Starting camera...");
    if (myCAM.begin() == CAM_ERR_SUCCESS) {
      cameraReady = true;
      Serial.println("Camera initialised");
      delay(500);
    } else {
      Serial.println("Camera init failed, retrying");
      delay(500);
    }
  }

  server.on("/", handleRoot);
  server.on("/capture", handleCapture);
  server.begin();
}

void loop() {
  server.handleClient();
}