#define BLYNK_TEMPLATE_ID "TMPL3Pcnr29MU"
#define BLYNK_TEMPLATE_NAME "Electric Fence Safety"
#define BLYNK_AUTH_TOKEN "QeNSKirPIXh4q9sFM4LjBcqtDn7P1iVq"

#define BLYNK_PRINT Serial

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

// WiFi credentials
char ssid[] = "Priya";
char pass[] = "12345678
";

// Hardware pins
#define PIR_PIN 27
#define RELAY_PIN 25
#define RED_LED 19
#define GREEN_LED 18
#define BUZZER_PIN 26

// Active LOW relay
#define RELAY_ON LOW
#define RELAY_OFF HIGH

// Timing
const unsigned long alertDelay = 5000;
const unsigned long pirWarmup = 60000;

unsigned long lastDetection = 0;
unsigned long pirReadyAt = 0;

bool alertActive = false;
bool fenceEnabled = false;

bool alertEventPending = false;
bool alertEventSent = false;

BlynkTimer timer;

// ----------------------------------
// BLYNK MOBILE SWITCH - V0
// ----------------------------------

BLYNK_WRITE(V0)
{
  fenceEnabled = param.asInt();

  Serial.print("Fence Control: ");
  Serial.println(fenceEnabled ? "ON" : "OFF");

  // Relay remains OFF for safe testing
  digitalWrite(RELAY_PIN, RELAY_OFF);
}

// ----------------------------------
// BLYNK CONNECTED
// ----------------------------------

BLYNK_CONNECTED()
{
  Serial.println("BLYNK CONNECTED SUCCESSFULLY!");

  Blynk.syncVirtual(V0);

  Blynk.virtualWrite(V1, alertActive ? 1 : 0);
  Blynk.virtualWrite(V2, fenceEnabled ? 1 : 0);
}

// ----------------------------------
// DANGER ALERT NOTIFICATION
// ----------------------------------

void sendDangerNotification()
{
  if (alertEventPending && Blynk.connected())
  {
    Serial.println("Sending Danger Alert...");

    Blynk.logEvent("danger_alert");

    alertEventPending = false;
    alertEventSent = true;

    Serial.println("DANGER NOTIFICATION SENT!");
  }
}

// ----------------------------------
// SEND STATUS TO BLYNK
// ----------------------------------

void sendBlynkStatus()
{
  if (Blynk.connected())
  {
    Blynk.virtualWrite(V1, alertActive ? 1 : 0);
    Blynk.virtualWrite(V2, fenceEnabled ? 1 : 0);
  }
}

// ----------------------------------
// PIR SENSOR SAFETY CHECK
// ----------------------------------

void checkSafety()
{
  if (millis() < pirReadyAt)
  {
    return;
  }

  int pirValue = digitalRead(PIR_PIN);

  Serial.print("PIR Value: ");
  Serial.println(pirValue);

  // Movement detected
  if (pirValue == HIGH)
  {
    lastDetection = millis();

    if (!alertActive)
    {
      alertActive = true;

      alertEventPending = true;
      alertEventSent = false;

      Serial.println("======================");
      Serial.println("!!! DANGER DETECTED !!!");
      Serial.println("======================");
    }
  }

  // Movement stopped
  if (alertActive &&
      millis() - lastDetection >= alertDelay)
  {
    alertActive = false;

    Serial.println("MOVEMENT STOPPED");
    Serial.println("SYSTEM NORMAL");
  }

  // DANGER CONDITION
  if (alertActive)
  {
    digitalWrite(RELAY_PIN, RELAY_OFF);

    digitalWrite(RED_LED, HIGH);
    digitalWrite(GREEN_LED, LOW);
    digitalWrite(BUZZER_PIN, HIGH);

    sendDangerNotification();
  }

  // NORMAL CONDITION
  else
  {
    digitalWrite(RED_LED, LOW);
    digitalWrite(GREEN_LED, HIGH);
    digitalWrite(BUZZER_PIN, LOW);

    digitalWrite(RELAY_PIN, RELAY_OFF);
  }
}

// ----------------------------------
// SETUP
// ----------------------------------

void setup()
{
  Serial.begin(115200);

  pinMode(PIR_PIN, INPUT);
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  // Initial safe condition
  digitalWrite(RELAY_PIN, RELAY_OFF);
  digitalWrite(RED_LED, LOW);
  digitalWrite(GREEN_LED, HIGH);
  digitalWrite(BUZZER_PIN, LOW);

  Serial.println("ELECTRIC FENCE SAFETY SYSTEM");
  Serial.println("SYSTEM INITIALIZING...");

  // PIR warmup
  pirReadyAt = millis() + pirWarmup;

  // Connect WiFi and Blynk
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  // Timers
  timer.setInterval(200L, checkSafety);
  timer.setInterval(1000L, sendBlynkStatus);

  Serial.println("BLYNK SYSTEM READY");
  Serial.println("WAITING FOR PIR SENSOR...");
}

// ----------------------------------
// MAIN LOOP
// ----------------------------------

void loop()
{
  Blynk.run();
  timer.run();

  // Fail-safe
  if (!Blynk.connected())
  {
    digitalWrite(RELAY_PIN, RELAY_OFF);
  }
}