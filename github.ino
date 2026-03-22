#include <WiFi.h>
#include <WebServer.h>

const char* ssid = "ZENITH";
const char* password = "12345678";

WebServer server(80);

// ================= SAME PINS =================
#define TRIG 13
#define ECHO_FRONT 27
#define ECHO_LEFT 26
#define ECHO_RIGHT 25

#define IR_LEFT 34
#define IR_RIGHT 35

// Motor Driver
#define IN1 18
#define IN2 5
#define IN3 17
#define IN4 16

// Brush
#define B_IN1 23
#define B_IN2 22
#define B_IN3 21
#define B_IN4 19

#define RELAY 32

bool robotRunning = false;

// ================= SENSOR FUNCTION =================
long getDistance(int echoPin) {

  digitalWrite(TRIG, LOW);
  delayMicroseconds(5);

  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);

  long duration = pulseIn(echoPin, HIGH, 30000);

  if (duration == 0) return 999;

  return duration * 0.034 / 2;
}

#define LEFT_SPEED 150
#define RIGHT_SPEED 140   // slight balance fix

// ================= MOTOR =================
void stopMotors() {
  analogWrite(IN1, 0); analogWrite(IN2, 0);
  analogWrite(IN3, 0); analogWrite(IN4, 0);
}

// ✅ FIXED FORWARD (NO MORE CIRCLE)
void moveForward() {
  // LEFT MOTOR
  analogWrite(IN1, LEFT_SPEED); 
  analogWrite(IN2, 0);

  // RIGHT MOTOR (REVERSED)
  analogWrite(IN3, 0);     
  analogWrite(IN4, RIGHT_SPEED);
}

// ✅ FIXED BACKWARD
void moveBackward() {
  analogWrite(IN1, 0); 
  analogWrite(IN2, LEFT_SPEED);

  analogWrite(IN3, RIGHT_SPEED); 
  analogWrite(IN4, 0);
}

// ✅ TURN LEFT
void turnLeft() {
  analogWrite(IN1, 0); 
  analogWrite(IN2, LEFT_SPEED);

  analogWrite(IN3, 0); 
  analogWrite(IN4, RIGHT_SPEED);
}

// ✅ TURN RIGHT
void turnRight() {
  analogWrite(IN1, LEFT_SPEED); 
  analogWrite(IN2, 0);

  analogWrite(IN3, RIGHT_SPEED); 
  analogWrite(IN4, 0);
}

// ================= BRUSH =================
void startBrush() {
  digitalWrite(B_IN1, HIGH);
  digitalWrite(B_IN2, LOW);
  digitalWrite(B_IN3, LOW);
  digitalWrite(B_IN4, HIGH);
}

void stopBrush() {
  digitalWrite(B_IN1, LOW);
  digitalWrite(B_IN2, LOW);
  digitalWrite(B_IN3, LOW);
  digitalWrite(B_IN4, LOW);
}

// ================= WEB =================
void handleRoot() {
  String html = "<html><body><h2>ISHIKA CLEANER</h2>";
  html += "<a href='/start'><button>START</button></a><br><br>";
  html += "<a href='/stop'><button>STOP</button></a>";
  html += "</body></html>";
  server.send(200, "text/html", html);
}

void handleStart() {
  robotRunning = true;
  digitalWrite(RELAY, HIGH);
  startBrush();
  server.send(200, "text/plain", "Started");
}

void handleStop() {
  robotRunning = false;
  stopMotors();
  stopBrush();
  digitalWrite(RELAY, LOW);
  server.send(200, "text/plain", "Stopped");
}

// ================= SETUP =================
void setup() {
  Serial.begin(115200);

  pinMode(TRIG, OUTPUT);

  pinMode(ECHO_FRONT, INPUT);
  pinMode(ECHO_LEFT, INPUT);
  pinMode(ECHO_RIGHT, INPUT);

  pinMode(IR_LEFT, INPUT);
  pinMode(IR_RIGHT, INPUT);

  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);

  pinMode(B_IN1, OUTPUT); pinMode(B_IN2, OUTPUT);
  pinMode(B_IN3, OUTPUT); pinMode(B_IN4, OUTPUT);

  pinMode(RELAY, OUTPUT);

  WiFi.softAP(ssid, password);
  Serial.println(WiFi.softAPIP());

  server.on("/", handleRoot);
  server.on("/start", handleStart);
  server.on("/stop", handleStop);
  server.begin();
}

// ================= LOOP =================
void loop() {
  server.handleClient();

  if (!robotRunning) return;

  long front = getDistance(ECHO_FRONT);
  delay(60);

  long left = getDistance(ECHO_LEFT);
  delay(60);

  long right = getDistance(ECHO_RIGHT);
  delay(60);

  int irL = digitalRead(IR_LEFT);
  int irR = digitalRead(IR_RIGHT);

  Serial.print("F: "); Serial.print(front);
  Serial.print(" L: "); Serial.print(left);
  Serial.print(" R: "); Serial.println(right);

  // ================= CLIFF =================
  if (irL == HIGH || irR == HIGH) {
    Serial.println("⚠️ CLIFF");

    stopMotors();
    delay(150);

    moveBackward();
    delay(600);

    turnRight();
    delay(600);

    stopMotors();
    delay(150);
    return;
  }

  // ================= OBSTACLE =================
  if (front < 25 && front > 0) {
    Serial.println("🚧 OBSTACLE");

    stopMotors();
    delay(150);

    if (left > right) {
      Serial.println("⬅️ LEFT");
      turnLeft();
    } else {
      Serial.println("➡️ RIGHT");
      turnRight();
    }

    delay(700);
    stopMotors();
    delay(150);

    return;
  }

  // ================= NORMAL =================
  moveForward();
}
