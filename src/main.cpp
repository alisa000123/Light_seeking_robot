#include <Arduino.h>
#include "movement.h"
#include "dashboard.h"
#include <Arduino.h>
#include "movement.h"

// ================= SETTINGS =================

// Motor settings
const int SPEED = 100;
const int TURN_SPEED = 130;

// Light settings
const int LIGHT_THRESHOLD = 100;
const int LIGHT_DIFF = 50;
const int LIGHT_STOP = 4000;
const bool INVERT_LDR = false;

// Distance settings
const float STOP_DISTANCE = 10.0;
const float RESUME_DISTANCE = 15.0;
const float MAX_DISTANCE = 530.0;

// Search settings
const unsigned long WAIT_TIME = 3000;
const unsigned long TURN_TIME = 1000;

// ================= PINS =================

const int LDR_LEFT = 35;
const int LDR_RIGHT = 36;
const int SONAR = 2;

// ================= STATE =================

unsigned long searchTimer = 0;

bool searching = false;
bool rotating = false;
bool obstacleBlocked = true;

const char* motorStatus = "STOPPED";

// ================= LIGHT SENSOR =================

// Average of 10 readings
int brightness(int pin) {
    long sum = 0;

    for (int i = 0; i < 10; i++) {
        sum += analogRead(pin);
        delay(1);
    }

    int v = sum / 10;

    return INVERT_LDR ? 4095 - v : v;
}

// ================= DISTANCE SENSOR =================

// Single-pin ultrasonic sensor
float distanceCm() {
    pinMode(SONAR, OUTPUT);

    digitalWrite(SONAR, LOW);
    delayMicroseconds(2);

    digitalWrite(SONAR, HIGH);
    delayMicroseconds(10);

    digitalWrite(SONAR, LOW);
    pinMode(SONAR, INPUT);

    unsigned long t = pulseIn(SONAR, HIGH, 50000);

    if (t == 0) {
        return -1;
    }

    return t * 0.0343 / 2.0;
}

// Check if distance is valid
bool validDistance(float cm) {
    return cm > 0 && cm <= MAX_DISTANCE;
}

// Immediate safety check
void checkSafety(float cm) {
    if (!validDistance(cm) || cm <= STOP_DISTANCE) {
        stopCar();
        obstacleBlocked = true;
    }
}

// Median Filter
float filteredDistance() {
    float a = distanceCm();
    checkSafety(a);

    delay(60);

    float b = distanceCm();
    checkSafety(b);

    delay(60);

    float c = distanceCm();
    checkSafety(c);

    // Invalid measurement
    if (!validDistance(a) ||
        !validDistance(b) ||
        !validDistance(c)) {
        return -1;
    }

    // Immediate obstacle detection
    if (a <= STOP_DISTANCE ||
        b <= STOP_DISTANCE ||
        c <= STOP_DISTANCE) {
        return min(a, min(b, c));
    }

    // Median of three measurements
    return a + b + c
           - min(a, min(b, c))
           - max(a, max(b, c));
}

// ================= LIGHT SEARCH =================

void resetSearch() {
    searching = false;
    rotating = false;
}

void searchLight() {
    unsigned long now = millis();

    // Start searching
    if (!searching) {
        searching = true;
        rotating = false;
        searchTimer = now;
        stopCar();
    }

    // Wait for 3 seconds
    if (!rotating) {
        stopCar();
        motorStatus = "WAITING FOR LIGHT";

        if (now - searchTimer >= WAIT_TIME) {
            rotating = true;
            searchTimer = now;
        }
    }

    // Rotate for 1 second
    if (rotating) {
        if (now - searchTimer >= TURN_TIME) {
            stopCar();

            rotating = false;
            searchTimer = now;

            motorStatus = "WAITING FOR LIGHT";
        }
        else {
            turnLeft(TURN_SPEED);
            motorStatus = "SEARCHING FOR LIGHT";
        }
    }
}

// ================= SETUP =================

void setup() {
    Serial.begin(115200);

    setupCar();
    stopCar();

    pinMode(LDR_LEFT, INPUT);
    pinMode(LDR_RIGHT, INPUT);
    pinMode(SONAR, INPUT);

    analogReadResolution(12);

    setupDashboard();
    delay(3000);
}

// ================= MAIN LOOP =================

void loop() {

    // Read distance
    float cm = filteredDistance();

    // Read light sensors
    int l = brightness(LDR_LEFT);
    int r = brightness(LDR_RIGHT);

    int difference = l - r;

    // Detect light
    bool lightDetected =
        l >= LIGHT_THRESHOLD ||
        r >= LIGHT_THRESHOLD;

    // Detect arrival at the light source
    bool lightReached =
        l >= LIGHT_STOP &&
        r >= LIGHT_STOP;

    // Validate distance
    bool distanceValid = validDistance(cm);

    // Obstacle detection with hysteresis
    if (!distanceValid || cm <= STOP_DISTANCE) {
        obstacleBlocked = true;
    }
    else if (cm >= RESUME_DISTANCE) {
        obstacleBlocked = false;
    }

    // 1. Obstacle has the highest priority
    if (obstacleBlocked) {
        stopCar();
        resetSearch();

        if (!distanceValid) {
            motorStatus = "STOPPED - INVALID DISTANCE";
        }
        else {
            motorStatus = "STOPPED - OBSTACLE";
        }
    }

    // 2. Light source reached
    else if (lightReached) {
        stopCar();
        resetSearch();

        motorStatus = "STOPPED - LIGHT REACHED";
    }

    // 3. No light detected
    else if (!lightDetected) {
        searchLight();
    }

    // 4. Follow the light
    else {
        resetSearch();

        // Light on the left
        if (difference > LIGHT_DIFF) {
            turnLeft(TURN_SPEED);
            motorStatus = "TURNING LEFT";
        }

        // Light on the right
        else if (difference < -LIGHT_DIFF) {
            turnRight(TURN_SPEED);
            motorStatus = "TURNING RIGHT";
        }

        // Light directly ahead
        else {
            forward(SPEED);
            motorStatus = "FORWARD";
        }
    }

    // ================= SERIAL MONITOR =================

    Serial.print("Left: ");
    Serial.print(l);

    Serial.print(" | Right: ");
    Serial.print(r);

    Serial.print(" | Difference: ");
    Serial.print(difference);

    Serial.print(" | Light: ");
    Serial.print(lightDetected ? "YES" : "NO");

    Serial.print(" | Distance: ");

    if (distanceValid) {
        Serial.print(cm, 1);
        Serial.print(" cm");
    }
    else {
        Serial.print("INVALID");
    }

    Serial.print(" | Obstacle: ");

    if (!distanceValid) {
        Serial.print("UNKNOWN");
    }
    else {
        Serial.print(obstacleBlocked ? "YES" : "NO");
    }

    Serial.print(" | Motors: ");
    Serial.println(motorStatus);
    updateDashboard(
     l,
     r,
     difference,
     cm,
     distanceValid,
     lightDetected,
     obstacleBlocked,
     motorStatus
    );
    delay(60);
}