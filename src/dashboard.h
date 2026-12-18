
#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>

const char* ssid = "LightSeekingRobot";
const char* password = "robot1234";

WebServer server(80);

String robotData = "{}";

const char dashboardPage[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html>
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Light Seeking Robot</title>

<style>
* {
    box-sizing: border-box;
}

body {
    font-family: Arial, sans-serif;
    background: #f1f5f9;
    color: #1e293b;
    max-width: 650px;
    margin: auto;
    padding: 20px;
}

h1 {
    margin-bottom: 5px;
}

.subtitle {
    color: #64748b;
    margin-bottom: 25px;
}

.grid {
    display: grid;
    grid-template-columns: 1fr 1fr;
    gap: 12px;
}

.card {
    background: white;
    padding: 20px;
    border-radius: 12px;
    border: 1px solid #e2e8f0;
}

.label {
    color: #64748b;
    font-size: 14px;
}

.value {
    font-size: 30px;
    font-weight: bold;
    margin: 12px 0;
}

progress {
    width: 100%;
    height: 12px;
    accent-color: #eab308;
}

.movement {
    text-align: center;
    margin-top: 12px;
}

.arrow {
    font-size: 80px;
    color: #16a34a;
    margin: 10px;
}

.status {
    margin-top: 12px;
}

.line {
    display: flex;
    justify-content: space-between;
    padding: 14px 0;
    border-bottom: 1px solid #e2e8f0;
}

.line:last-child {
    border-bottom: none;
}

#connection {
    font-size: 14px;
    color: #64748b;
}
</style>
</head>

<body>

<h1>Light Seeking Robot</h1>
<div class="subtitle">ESP32 Monitoring Dashboard</div>

<div class="grid">

    <div class="card">
        <div class="label">Left Light Sensor</div>
        <div class="value" id="left">--</div>
        <progress id="leftBar" max="4095" value="0"></progress>
        <div class="label">0 - 4095</div>
    </div>

    <div class="card">
        <div class="label">Right Light Sensor</div>
        <div class="value" id="right">--</div>
        <progress id="rightBar" max="4095" value="0"></progress>
        <div class="label">0 - 4095</div>
    </div>

    <div class="card">
        <div class="label">Distance</div>
        <div class="value" id="distance">--</div>
        <div class="label">Stop: 10 cm</div>
        <div class="label">Resume: 15 cm</div>
    </div>

    <div class="card">
        <div class="label">Light Difference</div>
        <div class="value" id="difference">--</div>
        <div class="label">Threshold: 50</div>
    </div>

</div>

<div class="card movement">
    <div class="label">Movement Direction</div>
    <div class="arrow" id="arrow">--</div>
    <strong id="movement">WAITING FOR DATA</strong>
</div>

<div class="card status">

    <div class="line">
        <span>Light detected</span>
        <strong id="light">--</strong>
    </div>

    <div class="line">
        <span>Obstacle detected</span>
        <strong id="obstacle">--</strong>
    </div>

    <div class="line">
        <span>Motor status</span>
        <strong id="motors">--</strong>
    </div>

</div>

<p id="connection">Connecting...</p>

<script>

async function updateDashboard() {

    try {
        const response = await fetch('/data', {
            cache: 'no-store'
        });

        const data = await response.json();

        if (typeof data.left !== 'number') {
            throw new Error('Waiting for data');
        }

        document.getElementById('left').textContent =
            data.left;

        document.getElementById('right').textContent =
            data.right;

        document.getElementById('leftBar').value =
            data.left;

        document.getElementById('rightBar').value =
            data.right;

        document.getElementById('difference').textContent =
            data.difference;

        document.getElementById('distance').textContent =
            data.distance === null
            ? 'INVALID'
            : data.distance.toFixed(1) + ' cm';

        document.getElementById('light').textContent =
            data.light;

        document.getElementById('obstacle').textContent =
            data.obstacle;

        document.getElementById('movement').textContent =
            data.motors;

        let arrow = '■';
        let moving = false;

        if (data.motors === 'FORWARD') {
            arrow = '↑';
            moving = true;
        }
        else if (data.motors === 'TURNING LEFT') {
            arrow = '←';
            moving = true;
        }
        else if (data.motors === 'TURNING RIGHT') {
            arrow = '→';
            moving = true;
        }
        else if (data.motors === 'SEARCHING FOR LIGHT') {
            arrow = '↺';
            moving = true;
        }
        else if (data.motors === 'WAITING FOR LIGHT') {
            arrow = 'Ⅱ';
        }

        document.getElementById('arrow').textContent =
            arrow;

        document.getElementById('arrow').style.color =
            moving ? '#16a34a' : '#dc2626';

        document.getElementById('motors').textContent =
            moving ? 'MOVING' : 'STOPPED';

        document.getElementById('obstacle').style.color =
            data.obstacle === 'NO' ? '#16a34a' : '#dc2626';

        document.getElementById('light').style.color =
            data.light === 'YES' ? '#16a34a' : '#64748b';

        document.getElementById('connection').textContent =
            'Connected - Live data';

    } catch (error) {

        document.getElementById('connection').textContent =
            'No live data - values may be outdated';
    }

    setTimeout(updateDashboard, 300);
}

updateDashboard();

</script>

</body>
</html>
)HTML";

// ================= WIFI SETUP =================

void setupDashboard() {

    WiFi.mode(WIFI_AP);

    bool success = WiFi.softAP(
        ssid,
        password,
        1,
        false
    );

    if (!success) {
        Serial.println("WiFi FAILED");
        return;
    }

    Serial.print("Dashboard IP: ");
    Serial.println(WiFi.softAPIP());

    server.on("/", []() {
        server.send_P(
            200,
            "text/html; charset=UTF-8",
            dashboardPage
        );
    });

    server.on("/data", []() {
        server.send(
            200,
            "application/json",
            robotData
        );
    });

    server.begin();
}

// ================= UPDATE DATA =================

void updateDashboard(
    int left,
    int right,
    int difference,
    float distance,
    bool distanceValid,
    bool lightDetected,
    bool obstacleBlocked,
    const char* motorStatus
) {

    robotData = "{";

    robotData += "\"left\":" + String(left) + ",";
    robotData += "\"right\":" + String(right) + ",";
    robotData += "\"difference\":" + String(difference) + ",";

    robotData += "\"distance\":";

    if (distanceValid) {
        robotData += String(distance, 1);
    }
    else {
        robotData += "null";
    }

    robotData += ",\"light\":\"";
    robotData += lightDetected ? "YES" : "NO";

    robotData += "\",\"obstacle\":\"";

    if (!distanceValid) {
        robotData += "UNKNOWN";
    }
    else {
        robotData += obstacleBlocked ? "YES" : "NO";
    }

    robotData += "\",\"motors\":\"";
    robotData += motorStatus;
    robotData += "\"}";

    server.handleClient();
}
