// === Tombol Navigasi dan Darurat ===
#define BTN_RIGHT     A2
#define BTN_LEFT      A3
#define BTN_UP        A1
#define BTN_DOWN      A5
#define BTN_OK        A4
#define BTN_EMERGENCY A6   // Tombol darurat

// === Sensor depan & bawah ===
#define TRIG_PIN_FRONT   4
#define ECHO_PIN_FRONT   5
#define TRIG_PIN_BOTTOM  2
#define ECHO_PIN_BOTTOM  3

#define MOTOR_PIN 6   // Motor getar tunggal (PWM)

// === Konstanta ===
const unsigned long debounceDelay = 50;
float distanceFront, distanceBottom;

// === Struktur data tombol ===
struct Button {
  int pin;
  int lastState;
  int currentState;
  unsigned long lastDebounceTime;
  String name;
};

// === Daftar tombol ===
Button buttons[6] = {
  {BTN_RIGHT, HIGH, HIGH, 0, "RIGHT"},
  {BTN_LEFT,  HIGH, HIGH, 0, "LEFT"},
  {BTN_UP,    HIGH, HIGH, 0, "UP"},
  {BTN_DOWN,  HIGH, HIGH, 0, "DOWN"},
  {BTN_OK,    HIGH, HIGH, 0, "OK"},
  {BTN_EMERGENCY, HIGH, HIGH, 0, "EMERGENCY"}
};

// === Setup ===
void setup() {
  Serial.begin(115200); // Komunikasi dengan DFRobot ESP32-S3

  // Setup pin tombol
  for (int i = 0; i < 6; i++) {
    pinMode(buttons[i].pin, INPUT_PULLUP);
  }

  // Setup sensor
  pinMode(TRIG_PIN_FRONT, OUTPUT);
  pinMode(ECHO_PIN_FRONT, INPUT);
  pinMode(TRIG_PIN_BOTTOM, OUTPUT);
  pinMode(ECHO_PIN_BOTTOM, INPUT);

  // Setup motor getar
  pinMode(MOTOR_PIN, OUTPUT);

  Serial.println("Sistem siap: Sensor + Tombol + Komunikasi ESP32-S3");
}

// === Fungsi baca jarak ultrasonic ===
float readDistance(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 30000); // timeout 30 ms
  float distance = (duration * 0.0343) / 2.0; // cm
  return distance;
}

// === Fungsi pembacaan tombol dengan debounce (sekali tekan) ===
void checkButtons() {
  unsigned long currentMillis = millis();

  for (int i = 0; i < 6; i++) {
    int reading = digitalRead(buttons[i].pin);

    // Jika status berubah, mulai timer debounce
    if (reading != buttons[i].lastState) {
      buttons[i].lastDebounceTime = currentMillis;
    }

    // Jika sudah melewati waktu debounce
    if ((currentMillis - buttons[i].lastDebounceTime) > debounceDelay) {
      // Jika ada perubahan status yang stabil
      if (reading != buttons[i].currentState) {
        buttons[i].currentState = reading;

        // Hanya cetak saat tombol baru ditekan (HIGH → LOW)
        if (buttons[i].currentState == LOW) {
          Serial.print("BTN:");
          Serial.println(buttons[i].name);

          // Jika tombol darurat ditekan
          if (buttons[i].pin == BTN_EMERGENCY) {
            Serial.println("⚠️ EMERGENCY BUTTON PRESSED ⚠️");
            // Aksi darurat tambahan dapat dimasukkan di sini
            // contoh: digitalWrite(MOTOR_PIN, HIGH); delay(500);
          }
        }
      }
    }

    // Simpan pembacaan terakhir
    buttons[i].lastState = reading;
  }
}

// === Loop utama ===
void loop() {
  // Baca sensor ultrasonic
  distanceFront = readDistance(TRIG_PIN_FRONT, ECHO_PIN_FRONT);
  distanceBottom = readDistance(TRIG_PIN_BOTTOM, ECHO_PIN_BOTTOM);

  // === Kirim data ke ESP32-S3 dalam format JSON-like ===
  Serial.print("SENSOR:{");
  Serial.print("\"front\":");
  Serial.print(distanceFront, 2);
  Serial.print(",\"bottom\":");
  Serial.print(distanceBottom, 2);
  Serial.println("}");

  // === Logika motor getar ===
  int pwmValue = 0;

  if (distanceFront > 0 && distanceFront < 200) {
    int pwmFront = map(distanceFront, 200, 0, 0, 255);
    pwmValue = max(pwmValue, constrain(pwmFront, 0, 255));
  }

  if (distanceBottom > 0 && distanceBottom < 200) {
    int pwmBottom = map(distanceBottom, 200, 0, 0, 255);
    pwmValue = max(pwmValue, constrain(pwmBottom, 0, 255));
  }

  analogWrite(MOTOR_PIN, pwmValue);

  // Baca tombol (sekali tekan)
  checkButtons();

  delay(200);
}
