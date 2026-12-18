#pragma once
#include <Arduino.h>
#include "soc/soc.h"
#include "soc/gpio_reg.h"

const int LATCH_PIN  = 19;
const int CLOCK_PIN  = 17;
const int DATA_PIN   = 12;
const int ENABLE_PIN = 14;

const int PWM_PIN[4] = {23, 25, 27, 16};

// Motor terminals
const int FRONT_LEFT  = 1;
const int FRONT_RIGHT = 2;
const int REAR_LEFT   = 3;
const int REAR_RIGHT  = 4;

enum Direction { FWD, BACK, STOP };

// Shift register
const int BIT_A[4] = {2, 1, 5, 0};
const int BIT_B[4] = {3, 4, 7, 6};

byte state = 0;

void gpioHigh(int pin) {
    REG_WRITE(GPIO_OUT_W1TS_REG, 1UL << pin);
}

void gpioLow(int pin) {
    REG_WRITE(GPIO_OUT_W1TC_REG, 1UL << pin);
}

void sendState() {
    gpioLow(LATCH_PIN);

    for (int i = 7; i >= 0; i--) {
        gpioLow(CLOCK_PIN);

        if (state & (1U << i)) {
            gpioHigh(DATA_PIN);
        } else {
            gpioLow(DATA_PIN);
        }

        gpioHigh(CLOCK_PIN);
    }

    gpioHigh(LATCH_PIN);
}

// Control one motor
void wheel(int motor, Direction d, int speed) {
    int i = motor - 1;

    if (d == FWD) {
        bitSet(state, BIT_A[i]);
        bitClear(state, BIT_B[i]);
        analogWrite(PWM_PIN[i], speed);
    }
    else if (d == BACK) {
        bitClear(state, BIT_A[i]);
        bitSet(state, BIT_B[i]);
        analogWrite(PWM_PIN[i], speed);
    }
    else {
        bitClear(state, BIT_A[i]);
        bitClear(state, BIT_B[i]);
        analogWrite(PWM_PIN[i], 0);
    }

    sendState();
}

// Setup
void setupCar() {
    pinMode(LATCH_PIN, OUTPUT);
    pinMode(CLOCK_PIN, OUTPUT);
    pinMode(DATA_PIN, OUTPUT);
    pinMode(ENABLE_PIN, OUTPUT);

    for (int i = 0; i < 4; i++) {
        pinMode(PWM_PIN[i], OUTPUT);
    }

    digitalWrite(ENABLE_PIN, LOW);

    state = 0;
    sendState();
}

// Move backward
void backward(int speed = 150) {
    wheel(FRONT_LEFT,  FWD, speed);
    wheel(FRONT_RIGHT, FWD, speed);
    wheel(REAR_LEFT,   FWD, speed);
    wheel(REAR_RIGHT,  FWD, speed);
}

// Move forward
void forward(int speed = 150) {
    wheel(FRONT_LEFT,  BACK, speed);
    wheel(FRONT_RIGHT, BACK, speed);
    wheel(REAR_LEFT,   BACK, speed);
    wheel(REAR_RIGHT,  BACK, speed);
}

// Move left
void left(int speed = 150) {
    wheel(FRONT_LEFT,  BACK, speed);
    wheel(FRONT_RIGHT, FWD,  speed);
    wheel(REAR_LEFT,   BACK, speed);
    wheel(REAR_RIGHT,  FWD,  speed);
}

// Move right
void right(int speed = 150) {
    wheel(FRONT_LEFT,  FWD,  speed);
    wheel(FRONT_RIGHT, BACK, speed);
    wheel(REAR_LEFT,   FWD,  speed);
    wheel(REAR_RIGHT,  BACK, speed);
}

// Turn left - corrected
void turnLeft(int speed = 150) {
    wheel(FRONT_LEFT,  FWD,  speed);
    wheel(FRONT_RIGHT, BACK, speed);
    wheel(REAR_LEFT,   BACK, speed);
    wheel(REAR_RIGHT,  FWD,  speed);
}

// Turn right - corrected
void turnRight(int speed = 150) {
    wheel(FRONT_LEFT,  BACK, speed);
    wheel(FRONT_RIGHT, FWD,  speed);
    wheel(REAR_LEFT,   FWD,  speed);
    wheel(REAR_RIGHT,  BACK, speed);
}

// Stop all motors
void stopCar() {
    wheel(FRONT_LEFT,  STOP, 0);
    wheel(FRONT_RIGHT, STOP, 0);
    wheel(REAR_LEFT,   STOP, 0);
    wheel(REAR_RIGHT,  STOP, 0);
}