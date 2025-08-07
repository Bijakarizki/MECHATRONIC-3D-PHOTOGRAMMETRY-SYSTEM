#include <WiFiS3.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

// --- KONFIGURASI JARINGAN & MQTT ---
char ssid[] = "mals";
char password[] = "inipassword";
const char* mqtt_server = "172.20.10.3"; // GANTI DENGAN IP RASPBERRY PI ANDA
const int mqtt_port = 1883;
const char* mqtt_command_topic = "motor/perintah";

int status = WL_IDLE_STATUS;

// --- KONFIGURASI HARDWARE ---
const int ENCODER_A = 2, ENCODER_B = 4;
const int PWM_PIN = 8, RPWM_PIN = 10, LPWM_PIN = 11;
const int PULSES_PER_REVOLUTION = 2367;

// --- Variabel Global ---
volatile long encoderCount = 0;
WiFiClient wifiClient;
PubSubClient client(wifiClient);


// =======================================================
// === URUTAN FUNGSI SUDAH DIPERBAIKI (DEKLARASI DULU) ===
// =======================================================

// --- Fungsi Level 1: Kontrol Hardware Dasar ---

void updateEncoder() { 
  if (digitalRead(ENCODER_A) == digitalRead(ENCODER_B)) {
    encoderCount++; 
  } else {
    encoderCount--; 
  }
}

void setMotorSpeed(int speed) {
  speed = constrain(speed, -255, 255);
  if (speed > 0) {
    analogWrite(PWM_PIN, speed);
    digitalWrite(RPWM_PIN, HIGH);
    digitalWrite(LPWM_PIN, LOW);
  } else if (speed < 0) {
    analogWrite(PWM_PIN, -speed);
    digitalWrite(RPWM_PIN, LOW);
    digitalWrite(LPWM_PIN, HIGH);
  } else {
    analogWrite(PWM_PIN, 0);
    digitalWrite(RPWM_PIN, LOW);
    digitalWrite(LPWM_PIN, LOW);
  }
}

// --- Fungsi Level 2: Logika Tugas ---

void executeRotationTask(int rotations, int speed) {
  if (rotations == 0) return;
  
  // <-- PERBAIKAN: Menggunakan Serial.print dan Serial.println
  Serial.print("Menjalankan tugas: ");
  Serial.print(rotations);
  Serial.print(" putaran @ speed ");
  Serial.println(speed);

  long targetPulses = (long)rotations * PULSES_PER_REVOLUTION;
  encoderCount = 0;
  int motorSpeed = rotations > 0 ? speed : -speed;

  setMotorSpeed(motorSpeed);
  while (abs(encoderCount) < abs(targetPulses)) { 
    delay(1); 
  }
  setMotorSpeed(0);
  
  Serial.println("Tugas putaran selesai.");
}

// --- Fungsi Level 3: Logika Komunikasi (Callback) ---

void callback(char* topic, byte* payload, unsigned int length) {
  Serial.print("Pesan diterima di topik: ");
  Serial.println(topic);

  StaticJsonDocument<200> doc;
  deserializeJson(doc, payload, length);
  
  int rotations = doc["rotations"];
  int speed = doc["speed"];
  
  executeRotationTask(rotations, speed);
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Mencoba koneksi ke MQTT Broker...");
    String clientId = "ArduinoR4Client-"; 
    clientId += String(random(0xffff), HEX);

    if (client.connect(clientId.c_str())) {
      Serial.println("Terhubung!");
      client.subscribe(mqtt_command_topic);
    } else {
      Serial.print("Gagal, rc="); 
      Serial.print(client.state());
      Serial.println(" Coba lagi dalam 5 detik");
      delay(5000);
    }
  }
}


// --- FUNGSI UTAMA ARDUINO: setup() dan loop() ---

void setup() {
  Serial.begin(115200);
  while (!Serial);

  // Setup hardware
  pinMode(ENCODER_A, INPUT_PULLUP);
  pinMode(ENCODER_B, INPUT_PULLUP);
  pinMode(PWM_PIN, OUTPUT);
  pinMode(RPWM_PIN, OUTPUT);
  pinMode(LPWM_PIN, OUTPUT);
  attachInterrupt(digitalPinToInterrupt(ENCODER_A), updateEncoder, CHANGE);
  
  if (WiFi.status() == WL_NO_MODULE) {
    Serial.println("Modul WiFi tidak ditemukan!");
    while (true);
  }

  // Koneksi Wi-Fi
  // <-- PERBAIKAN: Menggunakan Serial.print dan Serial.println
  Serial.print("Menyambung ke ");
  Serial.println(ssid);

  while (status != WL_CONNECTED) {
    status = WiFi.begin(ssid, password);
    delay(5000);
  }

  Serial.println("Wi-Fi terhubung!");
  Serial.print("Alamat IP: ");
  Serial.println(WiFi.localIP());

  // Setup koneksi ke MQTT Broker
  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback); // Fungsi callback sudah dideklarasikan di atas, jadi ini aman
}

void loop() {
  if (!client.connected()) {
    reconnect(); // Fungsi reconnect sudah dideklarasikan di atas, jadi ini aman
  }
  client.loop(); 
}