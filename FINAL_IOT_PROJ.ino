#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

#define ENTRY D5
#define EXIT D6

// Counter Variables
int inCount = 0;
int outCount = 0;
int state = 0;
unsigned long stateStartTime = 0;
const unsigned long STATE_TIMEOUT = 3000;

const char* apSSID = "VehicleCounterAP";
const char* apPassword = "12345678";

ESP8266WebServer server(80);

// --- Lightweight HTML Dashboard ---
const char INDEX_HTML[] PROGMEM = R"=====( 
<!DOCTYPE html>
<html>
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Vehicle Counter</title>
  <style>
    body { font-family: Arial; background:#0f172a; color:#f1f5f9; text-align:center; margin:0; padding:0;}
    h1 { color:#38bdf8; margin-top:20px; }
    .card { background:#1e293b; margin:10px auto; padding:20px; width:80%; max-width:300px; border-radius:10px; font-size:24px; font-weight:bold;}
    .in { color:#4ade80; }
    .out { color:#f87171; }
    .inside { color:#38bdf8; }
    p { font-size:12px; color:#999; }
  </style>
</head>
<body>
  <h1>Vehicle Counter Dashboard</h1>
  <div class="card in">IN: <span id="in">0</span></div>
  <div class="card out">OUT: <span id="out">0</span></div>
  <div class="card inside">INSIDE: <span id="inside">0</span></div>
  <p>NodeMCU AP: VehicleCounterAP</p>

  <script>
    async function updateCounts() {
      try {
        const res = await fetch('/counts');
        const data = await res.json();
        document.getElementById('in').innerText = data.in;
        document.getElementById('out').innerText = data.out;
        document.getElementById('inside').innerText = data.inside;
      } catch(e) { console.log("Error fetching data", e); }
    }
    setInterval(updateCounts, 1000);
    updateCounts();
  </script>
</body>
</html>
)=====";

// Serve dashboard page
void handleRoot() {
  server.sendHeader("Connection", "close");
  server.send(200, "text/html", INDEX_HTML);
}

// Serve JSON counts
void handleCounts() {
  int inside = inCount - outCount;
  if (inside < 0) inside = 0;
  String json = "{\"in\":" + String(inCount) + ",\"out\":" + String(outCount) + ",\"inside\":" + String(inside) + "}";
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200, "application/json", json);
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  pinMode(ENTRY, INPUT_PULLUP);
  pinMode(EXIT, INPUT_PULLUP);

  // Start AP
  WiFi.softAP(apSSID, apPassword);
  Serial.print("AP IP address: "); Serial.println(WiFi.softAPIP());

  // Start server
  server.on("/", HTTP_GET, handleRoot);
  server.on("/counts", HTTP_GET, handleCounts);
  server.begin();
  Serial.println("HTTP Server started. Open http://192.168.4.1");
}

void loop() {
  server.handleClient();

  bool entryBlocked = (digitalRead(ENTRY) == LOW);
  bool exitBlocked = (digitalRead(EXIT) == LOW);

  if (state != 0 && (millis() - stateStartTime > STATE_TIMEOUT)) state = 0;

  switch (state) {
    case 0:
      if (entryBlocked && !exitBlocked) { state = 1; stateStartTime = millis(); }
      else if (exitBlocked && !entryBlocked) { state = 2; stateStartTime = millis(); }
      break;
    case 1:
      if (exitBlocked) { inCount++; state = 0; Serial.println("Event: IN"); delay(500); }
      break;
    case 2:
      if (entryBlocked) { outCount++; state = 0; Serial.println("Event: OUT"); delay(500); }
      break;
  }
}