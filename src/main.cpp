#include <SPIFFS.h>
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>

// WiFi credentials
const char* ssid = "ESP32_Access_Point";
const char* password = "12345678";

// Web server running on port 80
WebServer server(80);

// LED pin
const int ledPin = 2;
bool ledState = false;

// Add variables to track start time and initial heap size
unsigned long startTime = 0;
size_t initialHeapSize = 0;

void handleTime() {
    String time = String((millis() - startTime) / 1000) + " seconds since page access";
    server.send(200, "text/plain", time);
}

void handleMemory() {
    String memory = String(ESP.getFreeHeap() - initialHeapSize) + " bytes allocated since page access";
    server.send(200, "text/plain", memory);
}

void handleToggleLED() {
    ledState = !ledState;
    digitalWrite(ledPin, ledState);
    server.send(200, "text/plain", "LED toggled");
}

void setup() {
    Serial.begin(115200);

    // Initialize LED pin
    pinMode(ledPin, OUTPUT);
    digitalWrite(ledPin, ledState);

    // Initialize SPIFFS
    if (!SPIFFS.begin(true)) {
        Serial.println("An error occurred while mounting SPIFFS");
        return;
    }

    // Configure ESP32 as an access point
    WiFi.softAP(ssid, password);
    WiFi.softAPConfig(IPAddress(10, 10, 10, 10), IPAddress(10, 10, 10, 1), IPAddress(255, 255, 255, 0));
    Serial.println("Access Point started");
    Serial.print("IP Address: ");
    Serial.println(WiFi.softAPIP());

    // Define server routes
    server.on("/", HTTP_GET, []() {
        // Reset start time and initial heap size
        startTime = millis();
        initialHeapSize = ESP.getFreeHeap();

        File file = SPIFFS.open("/index.html", "r");
        if (!file) {
            server.send(500, "text/plain", "Failed to open file");
            return;
        }
        server.streamFile(file, "text/html");
        file.close();
    });
    server.on("/time", handleTime);
    server.on("/memory", handleMemory);
    server.on("/toggleLED", handleToggleLED);

    // Start the server
    server.begin();
    Serial.println("HTTP server started");
}

void loop() {
    server.handleClient();
}