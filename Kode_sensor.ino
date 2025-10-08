// === Sensor depan ===
#define TRIG_PIN_FRONT 4
#define ECHO_PIN_FRONT 5

// === Sensor bawah ===
#define TRIG_PIN_BOTTOM 2
#define ECHO_PIN_BOTTOM 3

#define MOTOR_PIN 6   // motor getar tunggal (PWM)

float distanceFront, distanceBottom;

void setup() {
  Serial.begin(115200); // komunikasi ke ESP32-S3

  pinMode(TRIG_PIN_FRONT, OUTPUT);
  pinMode(ECHO_PIN_FRONT, INPUT);

  pinMode(TRIG_PIN_BOTTOM, OUTPUT);
  pinMode(ECHO_PIN_BOTTOM, INPUT);

  pinMode(MOTOR_PIN, OUTPUT);
}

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

void loop() {
  distanceFront = readDistance(TRIG_PIN_FRONT, ECHO_PIN_FRONT);
  distanceBottom = readDistance(TRIG_PIN_BOTTOM, ECHO_PIN_BOTTOM);

  // === Kirim data ke ESP32-S3 ===
  Serial.print(distanceFront, 2);
  Serial.println(" cm");

  // === Logika kontrol motor getar tunggal ===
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

  delay(200);
}
