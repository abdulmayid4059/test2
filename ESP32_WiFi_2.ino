/*************************************************************
  Project: 3-Step Running Light with WiFiManager & Blynk
  Author: Gemini AI
  
  Logic:
  1. Boot up -> Check for saved WiFi.
  2. If connection fails OR user triggers (via startConfigPortal) -> Create Hotspot "Golf_Setup_WiFi".
  3. User connects to Hotspot -> Captive Portal forces setup page.
  4. User configures WiFi -> ESP32 connects and saves new credentials.
  5. Connect to Blynk -> Start LED logic.
 *************************************************************/

/* Fill in information from Blynk Device Info here */
#define BLYNK_TEMPLATE_ID "TMPL6i2vWQPeV"
//
#define BLYNK_TEMPLATE_NAME "mayid"
#define BLYNK_AUTH_TOKEN "QCc6s3WGrahIgZFyp3-axFWLokh8y9Kr"

#define BLYNK_PRINT Serial

#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>
#include <WiFiManager.h> // Requires Library: WiFiManager by tzapu

// -----------------------------------------------------------------
// LED Pin Configuration
// -----------------------------------------------------------------
const int LED_PIN_1 = 2;
const int LED_PIN_2 = 16;
const int LED_PIN_3 = 18;

// Variables for timer and sequence control
BlynkTimer timer;
int currentStep = 1;
bool isRunning = false;

// Function to handle the running light sequence (1 second interval)
void runningLightSequence() {
  if (isRunning) {
    // Turn off all LEDs first to ensure clean state
    digitalWrite(LED_PIN_1, LOW);
    digitalWrite(LED_PIN_2, LOW);
    digitalWrite(LED_PIN_3, LOW);

    if (currentStep == 1) {
      digitalWrite(LED_PIN_1, HIGH);
      Serial.println("LED 1 ON");
      currentStep = 2;
    } 
    else if (currentStep == 2) {
      digitalWrite(LED_PIN_2, HIGH);
      Serial.println("LED 2 ON");
      currentStep = 3;
    } 
    else if (currentStep == 3) {
      digitalWrite(LED_PIN_3, HIGH);
      Serial.println("LED 3 ON");
      currentStep = 1;
    }
  }
}

// BLYNK_WRITE(V0) - Function to receive commands from Blynk App
// This function triggers when you press the Switch button on V0
BLYNK_WRITE(V0) {
  int pinValue = param.asInt(); // Get value as integer (0 or 1)
  
  if (pinValue == 1) {
    // === TURN ON SYSTEM ===
    Serial.println("System STARTED");
    isRunning = true;
    currentStep = 1; // Always start from step 1
    runningLightSequence(); // Run immediately without waiting for the timer
  } else {
    // === TURN OFF SYSTEM ===
    Serial.println("System STOPPED");
    isRunning = false;
    // Turn off all LEDs immediately
    digitalWrite(LED_PIN_1, LOW);
    digitalWrite(LED_PIN_2, LOW);
    digitalWrite(LED_PIN_3, LOW);
  }
}

void setup() {
  // IMPORTANT: Set your Serial Monitor to 115200 baud to see messages clearly
  Serial.begin(115200); 

  // Configure Pins
  pinMode(LED_PIN_1, OUTPUT);
  pinMode(LED_PIN_2, OUTPUT);
  pinMode(LED_PIN_3, OUTPUT);
  
  // Initialize LEDs to OFF
  digitalWrite(LED_PIN_1, LOW);
  digitalWrite(LED_PIN_2, LOW);
  digitalWrite(LED_PIN_3, LOW);

  // ---------------------------------------------------------
  // WiFiManager Configuration Portal Section
  // ---------------------------------------------------------
  WiFiManager wm;
  
  // Force the configuration portal to start, immediately making the ESP32 its own AP.
  // This will block (wait) until a successful configuration is made and ESP32 connects.
  Serial.println("Starting WiFi Configuration Portal (Access Point will be created).");
  
  // Hotspot Name: Golf_Setup_WiFi, Password: password (optional)
  if (!wm.startConfigPortal("mayid_wifi", "12345678")) {
    // This code runs only if configuration fails (e.g., reset button pressed during setup)
    Serial.println("Configuration Portal failed, restarting...");
    delay(3000);
    ESP.restart();
  } 
  
  // If execution reaches here, configuration was successful and the board is connected.
  Serial.println("WiFi Configuration SUCCESSFUL!");
  Serial.print("Connected to: ");
  Serial.println(WiFi.SSID());
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  // ---------------------------------------------------------
  // Blynk Section (Connects after WiFi is established)
  // ---------------------------------------------------------
  // Use Blynk.config instead of Blynk.begin because WiFiManager handles WiFi
  Blynk.config(BLYNK_AUTH_TOKEN);
  
  // Try to connect to Blynk
  bool result = Blynk.connect();
  if (result) {
    Serial.println("Blynk Connected!");
  } else {
    Serial.println("Blynk Connection Failed");
  }

  // Set timer to call runningLightSequence every 1000ms (1 second)
  timer.setInterval(1000L, runningLightSequence);
}

void loop() {
  // Check if Blynk is connected before running Blynk tasks
  if (Blynk.connected()) {
    Blynk.run();
  }
  
  timer.run(); // Keeps the timer running
}
