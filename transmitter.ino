/* ESP32 RC Car Transmitter */
#include <esp_now.h>
#include <WiFi.h>

// Pin Definitions
#define JOYSTICK_X_PIN 34
#define JOYSTICK_Y_PIN 35
#define JOYSTICK_SW_PIN 32

// YOUR VERIFIED RECEIVER MAC ADDRESS
uint8_t receiverMAC[] = {0x30, 0x76, 0xF5, 0xEA, 0xA8, 0xE8};

typedef struct struct_message {
  int xAxis;      
  int yAxis;      
  int speedLevel; 
  bool button;    
} struct_message;

struct_message myData;
int deadzone = 15;

// RESTORED: The correct callback signature for ESP32 Core 3.x
void OnDataSent(const wifi_tx_info_t *info, esp_now_send_status_t status) {
  Serial.print("Send Status: ");
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Success" : "Fail");
}

void setup() {
  Serial.begin(115200);
  pinMode(JOYSTICK_SW_PIN, INPUT_PULLUP);

  WiFi.mode(WIFI_STA);
  Serial.print("Transmitter MAC: ");
  Serial.println(WiFi.macAddress());

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW init failed");
    return;
  }

  // Register send callback
  esp_now_register_send_cb(OnDataSent);

  esp_now_peer_info_t peerInfo = {};
  memcpy(peerInfo.peer_addr, receiverMAC, 6);
  peerInfo.channel = 0;  
  peerInfo.encrypt = false;

  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("Failed to add peer");
    return;
  }
  Serial.println("Transmitter Ready!");
}

void loop() {
  int rawX = analogRead(JOYSTICK_X_PIN);
  int rawY = analogRead(JOYSTICK_Y_PIN);

  int x = map(rawX, 0, 4095, -100, 100);
  int y = map(rawY, 0, 4095, -100, 100);

  if (abs(x) < deadzone) x = 0;
  if (abs(y) < deadzone) y = 0;

  int speedLevel = 50; 
  bool btn = !digitalRead(JOYSTICK_SW_PIN);

  myData.xAxis = x;
  myData.yAxis = y;
  myData.speedLevel = speedLevel;
  myData.button = btn;

  esp_now_send(receiverMAC, (uint8_t*)&myData, sizeof(myData));

  Serial.print("X: "); Serial.print(x);
  Serial.print(" | Y: "); Serial.print(y);
  Serial.println();

  delay(50); 
}
