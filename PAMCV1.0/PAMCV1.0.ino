#include <WiFi.h>
#include <WebServer.h>

#define PAMC_RX 18
#define PAMC_TX 17

HardwareSerial PAMC(1);
WebServer server(80);

const char* ssid = "PAMC_Control";
const char* password = "12345678";

String address = "e01";
String axis = "a";
int freq = 500;
int pulse = 1;
int voltageCode = 4095;
bool connected = false;

String fourDigit(int n) {
  char buf[5];
  snprintf(buf, sizeof(buf), "%04d", n);
  return String(buf);
}

String upperAddr(String value) {
  value.toUpperCase();
  return value;
}

String channelName() {
  if (axis == "a") return "CH1";
  if (axis == "b") return "CH2";
  if (axis == "c") return "CH3";
  return "CH4";
}

String sendPAMC(const String& cmd, int waitMs = 500) {
  Serial.print("TX: ");
  Serial.println(cmd);

  while (PAMC.available()) PAMC.read();

  PAMC.print(cmd);
  PAMC.print("\r\n");
  PAMC.flush();

  String reply;
  unsigned long start = millis();

  while (millis() - start < (unsigned long)waitMs) {
    while (PAMC.available()) {
      reply += (char)PAMC.read();
    }
    delay(1);
  }

  reply.trim();
  if (reply.length() == 0) reply = "No reply";

  Serial.print("RX: ");
  Serial.println(reply);
  return reply;
}

bool replyOK(String reply) {
  reply.toUpperCase();
  String expected = upperAddr(address);
  return reply.indexOf("OK") >= 0 ||
         reply.indexOf(expected) >= 0;
}

String jsonEscape(String value) {
  value.replace("\\", "\\\\");
  value.replace("\"", "\\\"");
  value.replace("\r", "");
  value.replace("\n", "\\n");
  return value;
}

String htmlPage() {
  return R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Piezo Assist Motor</title>
<style>
:root {
  --blue:#0d5b8f;
  --blue2:#167bb8;
  --line:#8dc5df;
  --light:#f8fcff;
  --text:#263746;
  --danger:#d9534f;
  --disabled:#aeb8bf;
}

* { box-sizing:border-box; }

body {
  margin:0;
  padding:22px;
  background:#eef3f6;
  color:var(--text);
  font-family:Arial, Helvetica, sans-serif;
}

.app {
  width:min(760px, 100%);
  margin:auto;
  background:white;
  border:1px solid #cbd7de;
  box-shadow:0 8px 28px rgba(0,0,0,.16);
  padding:18px 22px 20px;
}

.title-row {
  position:relative;
  text-align:center;
  margin-bottom:13px;
}

.title {
  font-size:31px;
  font-weight:700;
  color:#111;
  letter-spacing:.2px;
}

.reg { font-size:13px; vertical-align:top; margin-left:3px; }

.version {
  position:absolute;
  right:3px;
  top:3px;
  font-size:12px;
  color:#697986;
}

.panel {
  border:2px solid var(--line);
  border-radius:24px;
  padding:15px 20px;
  margin-bottom:15px;
  background:linear-gradient(#fff, var(--light));
}

.connection-grid {
  display:grid;
  grid-template-columns:1.1fr 1fr 1.35fr;
  gap:15px;
  align-items:center;
}

.field-label {
  font-size:14px;
  font-weight:700;
  margin-bottom:5px;
}

.port-value {
  height:42px;
  display:flex;
  align-items:center;
  padding:0 12px;
  border:1px solid #b6c5ce;
  background:white;
  font-size:17px;
}

.status-box {
  min-height:55px;
  padding:7px 10px;
  border-left:1px solid #bfd2dc;
}

.status-title {
  font-size:12px;
  color:#607887;
  margin-bottom:4px;
}

.status-text {
  font-size:15px;
  font-weight:700;
  white-space:pre-line;
}

.dot {
  display:inline-block;
  width:10px;
  height:10px;
  margin-right:7px;
  border-radius:50%;
  background:#888;
}

.dot.ok { background:#26a65b; }
.dot.bad { background:#d9534f; }

button {
  border:none;
  border-radius:3px;
  background:linear-gradient(#2588c2, #075281);
  color:white;
  cursor:pointer;
  box-shadow:inset 0 1px 0 rgba(255,255,255,.25);
}

button:hover { filter:brightness(1.08); }
button:active { transform:translateY(1px); }

button:disabled {
  cursor:not-allowed;
  background:var(--disabled);
  filter:none;
}

.connect-btn {
  width:100%;
  height:42px;
  font-size:18px;
  font-weight:700;
}

.main-title {
  text-align:center;
  font-size:23px;
  font-weight:700;
  margin:0 0 15px;
}

.control-grid {
  display:grid;
  grid-template-columns:1.15fr .9fr;
  gap:28px;
}

.left-settings {
  display:grid;
  grid-template-columns:135px 1fr;
  gap:16px 12px;
  align-items:center;
}

.input-row {
  display:flex;
  align-items:center;
  gap:10px;
}

input[type=number], select {
  height:38px;
  border:1px solid #aabac4;
  background:white;
  font-size:18px;
  padding:4px 8px;
}

input[type=number] { width:110px; }
select { width:145px; }

.unit {
  font-size:14px;
  font-weight:700;
  white-space:nowrap;
}

.mode-button {
  height:39px;
  min-width:108px;
  padding:0 15px;
  font-size:15px;
}

.right-settings {
  border-left:1px solid #c7dbe5;
  padding-left:25px;
}

.option-group { margin-bottom:15px; }

.option-title {
  font-size:14px;
  font-weight:700;
  margin-bottom:6px;
}

.radio-line {
  display:flex;
  flex-wrap:wrap;
  gap:7px 13px;
  align-items:center;
  font-size:14px;
}

.action-line {
  display:flex;
  gap:8px;
  align-items:center;
}

.small-btn {
  height:34px;
  padding:0 12px;
  font-size:13px;
  white-space:nowrap;
}

.drive-row {
  display:grid;
  grid-template-columns:1fr 1fr 1fr;
  gap:13px;
  margin-top:22px;
}

.drive-btn {
  height:64px;
  font-size:32px;
  font-weight:700;
}

.stop-btn {
  background:linear-gradient(#ed7773, #b93632);
  font-size:20px;
}

.footer {
  margin-top:13px;
  text-align:center;
  font-size:12px;
  color:#fff;
  background:var(--blue);
  padding:6px;
  letter-spacing:.6px;
}

.message {
  margin-top:14px;
  border:1px solid #ccd8de;
  background:#f8fafb;
  padding:9px 11px;
  min-height:70px;
  max-height:130px;
  overflow:auto;
  white-space:pre-wrap;
  font-family:Consolas, monospace;
  font-size:13px;
}

@media (max-width:650px) {
  body { padding:8px; }
  .app { padding:14px 12px; }
  .title { font-size:25px; }
  .connection-grid,
  .control-grid {
    grid-template-columns:1fr;
  }
  .right-settings {
    border-left:none;
    border-top:1px solid #c7dbe5;
    padding:15px 0 0;
  }
  .left-settings {
    grid-template-columns:110px 1fr;
  }
}
</style>
</head>

<body>
<div class="app">
  <div class="title-row">
    <div class="title">Piezo Assist Motor<span class="reg">®</span></div>
    <div class="version">WiFi Ver. 1.0</div>
  </div>

  <div class="panel">
    <div class="connection-grid">
      <div>
        <div class="field-label">Port #</div>
        <div class="port-value">WiFi / 192.168.4.1</div>
      </div>

      <div>
        <div class="field-label">&nbsp;</div>
        <button class="connect-btn" onclick="connectDriver()">Connect</button>
      </div>

      <div class="status-box">
        <div class="status-title">Status</div>
        <div id="driverStatus" class="status-text">
          <span id="statusDot" class="dot"></span>
          <span id="statusMain">Driver not checked</span>
        </div>
      </div>
    </div>
  </div>

  <div class="panel">
    <div class="main-title">PAMC-204</div>

    <div class="control-grid">
      <div class="left-settings">
        <div class="input-row">
          <input id="freq" type="number" value="500" min="1" max="1500">
        </div>
        <div class="unit">Pulse / Sec</div>

        <div class="input-row">
          <input id="pulse" type="number" value="1" min="1" max="9999">
        </div>
        <div class="unit"># of Pulses</div>

        <button id="modeButton" class="mode-button" onclick="toggleMode()">Pulse</button>
        <div class="unit">Pulse / Continuous</div>
      </div>

      <div class="right-settings">
        <div class="option-group">
          <div class="option-title">Channel Selection</div>
          <div class="radio-line">
            <label><input type="radio" name="axis" value="a" checked> 1</label>
            <label><input type="radio" name="axis" value="b"> 2</label>
            <label><input type="radio" name="axis" value="c"> 3</label>
            <label><input type="radio" name="axis" value="d"> 4</label>
          </div>
        </div>

        <div class="option-group">
          <div class="option-title">Address</div>
          <div class="action-line">
            <select id="addr">
              <option value="e01">E01</option>
            </select>
            <button class="small-btn" onclick="scanAddress()">Scan Address</button>
          </div>
        </div>

        <div class="option-group">
          <div class="option-title">Voltage Setting</div>
          <div class="action-line">
            <select id="volt">
              <option value="4095">150 V</option>
              <option value="3750">140 V</option>
              <option value="3450">130 V</option>
              <option value="3200">120 V</option>
              <option value="3000">110 V</option>
              <option value="2700">100 V</option>
              <option value="2450">90 V</option>
              <option value="2200">80 V</option>
              <option value="1900">70 V</option>
            </select>
            <button class="small-btn" onclick="setVoltage()">Set Voltage</button>
          </div>
        </div>
      </div>
    </div>

    <div class="drive-row">
      <button class="drive-btn motor-control" onclick="drive('plus')" disabled>＋</button>
      <button class="drive-btn motor-control" onclick="drive('minus')" disabled>－</button>
      <button class="drive-btn stop-btn motor-control" onclick="stopMotor()" disabled>STOP</button>
    </div>

    <div id="message" class="message">System ready. Press Connect.</div>
    <div class="footer">MECHANO TRANSFORMER · WiFi CONTROL</div>
  </div>
</div>

<script>
let connected = false;
let mode = "pulse";

function showMessage(text) {
  document.getElementById("message").innerText = text;
}

function updateConnection(ok, text) {
  connected = ok;
  document.getElementById("statusMain").innerText = text;
  const dot = document.getElementById("statusDot");
  dot.className = ok ? "dot ok" : "dot bad";

  document.querySelectorAll(".motor-control").forEach(btn => {
    btn.disabled = !ok;
  });
}

function getAxis() {
  return document.querySelector('input[name="axis"]:checked').value;
}

function getParams() {
  return "addr=" + encodeURIComponent(document.getElementById("addr").value) +
         "&axis=" + encodeURIComponent(getAxis()) +
         "&freq=" + encodeURIComponent(document.getElementById("freq").value) +
         "&pulse=" + encodeURIComponent(document.getElementById("pulse").value);
}

function request(url, showResult=true) {
  return fetch(url)
    .then(response => response.text())
    .then(text => {
      if (showResult) showMessage(text);
      return text;
    })
    .catch(error => {
      showMessage("HTTP Error: " + error);
      throw error;
    });
}

function connectDriver() {
  showMessage("Connecting...");
  request("/set?" + getParams(), false)
    .then(() => request("/connect", false))
    .then(text => {
      const ok = text.startsWith("Connected:");
      updateConnection(ok, ok ? text.split("\n")[0] : "Driver not detected");
      showMessage(text);
    })
    .catch(() => updateConnection(false, "Connection error"));
}

function scanAddress() {
  showMessage("Scanning E01 - E32...");
  fetch("/scan")
    .then(response => response.json())
    .then(data => {
      const select = document.getElementById("addr");
      select.innerHTML = "";

      data.found.forEach(address => {
        const option = document.createElement("option");
        option.value = address;
        option.text = address.toUpperCase();
        select.appendChild(option);
      });

      if (data.found.length > 0) {
        select.value = data.found[0];
        updateConnection(true, "Driver " + data.found[0].toUpperCase() + " detected");
      } else {
        const option = document.createElement("option");
        option.value = "e01";
        option.text = "E01";
        select.appendChild(option);
        updateConnection(false, "Driver not detected");
      }

      showMessage(data.text);
    })
    .catch(error => {
      updateConnection(false, "Scan error");
      showMessage("Scan Error: " + error);
    });
}

function toggleMode() {
  mode = mode === "pulse" ? "continuous" : "pulse";
  document.getElementById("modeButton").innerText =
    mode === "pulse" ? "Pulse" : "Continuous";

  document.getElementById("pulse").disabled = mode === "continuous";
  showMessage("Drive mode: " + (mode === "pulse" ? "Pulse" : "Continuous"));
}

function setVoltage() {
  request("/set?" + getParams(), false)
    .then(() => {
      const voltage = document.getElementById("volt").value;
      return request("/voltage?volt=" + encodeURIComponent(voltage));
    });
}

function drive(direction) {
  if (!connected) {
    showMessage("Driver is not connected.");
    return;
  }

  request("/set?" + getParams(), false)
    .then(() => {
      if (mode === "pulse") {
        return request(direction === "plus" ? "/plus_pulse" : "/minus_pulse");
      }
      return request(direction === "plus" ? "/plus_cont" : "/minus_cont");
    });
}

function stopMotor() {
  request("/stop");
}
</script>
</body>
</html>
)rawliteral";
}

void handleRoot() {
  server.send(200, "text/html; charset=utf-8", htmlPage());
}

void handleSet() {
  if (server.hasArg("addr")) address = server.arg("addr");
  if (server.hasArg("axis")) axis = server.arg("axis");

  address.toLowerCase();
  axis.toLowerCase();

  if (server.hasArg("freq")) {
    freq = server.arg("freq").toInt();
    freq = constrain(freq, 1, 1500);
  }

  if (server.hasArg("pulse")) {
    pulse = server.arg("pulse").toInt();
    pulse = constrain(pulse, 1, 9999);
  }

  String message =
    "Setting Applied\nAddress: " + upperAddr(address) +
    "\nAxis: " + channelName() +
    "\nFrequency: " + String(freq) + " Hz" +
    "\nPulses: " + String(pulse);

  server.send(200, "text/plain; charset=utf-8", message);
}

void handleConnect() {
  String reply = sendPAMC(address);
  connected = replyOK(reply);

  String message = connected
    ? "Connected: " + upperAddr(address) + "\nReply: " + reply
    : "Not connected\nReply: " + reply;

  server.send(200, "text/plain; charset=utf-8", message);
}

void handleScan() {
  String text = "Scan Result\n";
  String foundJson = "[";
  bool first = true;

  for (int i = 1; i <= 32; i++) {
    String testAddress = "e";
    if (i < 10) testAddress += "0";
    testAddress += String(i);

    String reply = sendPAMC(testAddress, 350);
    String upperReply = reply;
    upperReply.toUpperCase();

    if (upperReply.indexOf("OK") >= 0 ||
        upperReply.indexOf(upperAddr(testAddress)) >= 0) {
      text += upperAddr(testAddress) + " -> " + reply + "\n";

      if (!first) foundJson += ",";
      foundJson += "\"" + testAddress + "\"";
      first = false;

      address = testAddress;
      connected = true;
    }

    delay(60);
  }

  foundJson += "]";

  if (first) {
    text += "No driver found";
    connected = false;
  }

  String json =
    "{\"text\":\"" + jsonEscape(text) +
    "\",\"found\":" + foundJson + "}";

  server.send(200, "application/json; charset=utf-8", json);
}

void handleVoltage() {
  if (!connected) {
    server.send(409, "text/plain; charset=utf-8", "Driver is not connected.");
    return;
  }

  if (server.hasArg("volt")) voltageCode = server.arg("volt").toInt();

  const int validCodes[] = {4095,3750,3450,3200,3000,2700,2450,2200,1900};
  bool valid = false;

  for (int code : validCodes) {
    if (voltageCode == code) {
      valid = true;
      break;
    }
  }

  if (!valid) {
    server.send(400, "text/plain; charset=utf-8", "Invalid voltage code.");
    return;
  }

  String cmd = address + "dac" + String(voltageCode);
  String reply = sendPAMC(cmd);

  server.send(
    200,
    "text/plain; charset=utf-8",
    "Voltage Setting\nCommand: " + upperAddr(cmd) + "\nReply: " + reply
  );
}

void handlePlusCont() {
  if (!connected) {
    server.send(409, "text/plain; charset=utf-8", "Driver is not connected.");
    return;
  }

  String cmd = address + "nr" + fourDigit(freq) + "0000" + axis;
  String reply = sendPAMC(cmd);

  server.send(
    200,
    "text/plain; charset=utf-8",
    "Status: " + channelName() + " + Continuous\nCommand: " +
    upperAddr(cmd) + "\nReply: " + reply
  );
}

void handleMinusCont() {
  if (!connected) {
    server.send(409, "text/plain; charset=utf-8", "Driver is not connected.");
    return;
  }

  String cmd = address + "rr" + fourDigit(freq) + "0000" + axis;
  String reply = sendPAMC(cmd);

  server.send(
    200,
    "text/plain; charset=utf-8",
    "Status: " + channelName() + " - Continuous\nCommand: " +
    upperAddr(cmd) + "\nReply: " + reply
  );
}

void handlePlusPulse() {
  if (!connected) {
    server.send(409, "text/plain; charset=utf-8", "Driver is not connected.");
    return;
  }

  String cmd = address + "nr" + fourDigit(freq) + fourDigit(pulse) + axis;
  String reply = sendPAMC(cmd);

  server.send(
    200,
    "text/plain; charset=utf-8",
    "Status: " + channelName() + " + Pulse\nCommand: " +
    upperAddr(cmd) + "\nReply: " + reply
  );
}

void handleMinusPulse() {
  if (!connected) {
    server.send(409, "text/plain; charset=utf-8", "Driver is not connected.");
    return;
  }

  String cmd = address + "rr" + fourDigit(freq) + fourDigit(pulse) + axis;
  String reply = sendPAMC(cmd);

  server.send(
    200,
    "text/plain; charset=utf-8",
    "Status: " + channelName() + " - Pulse\nCommand: " +
    upperAddr(cmd) + "\nReply: " + reply
  );
}

void handleStop() {
  if (!connected) {
    server.send(409, "text/plain; charset=utf-8", "Driver is not connected.");
    return;
  }

  String cmd = address + "s";
  String reply = sendPAMC(cmd);

  server.send(
    200,
    "text/plain; charset=utf-8",
    "Status: STOP\nCommand: " + upperAddr(cmd) + "\nReply: " + reply
  );
}

void setup() {
  Serial.begin(115200);
  delay(1500);

  Serial.println("===== PAMC WiFi Controller =====");

  PAMC.begin(115200, SERIAL_8N1, PAMC_RX, PAMC_TX);

  WiFi.softAP(ssid, password);

  Serial.print("WiFi: ");
  Serial.println(ssid);
  Serial.print("Password: ");
  Serial.println(password);
  Serial.print("IP: ");
  Serial.println(WiFi.softAPIP());

  server.on("/", handleRoot);
  server.on("/set", handleSet);
  server.on("/connect", handleConnect);
  server.on("/scan", handleScan);
  server.on("/voltage", handleVoltage);
  server.on("/plus_cont", handlePlusCont);
  server.on("/minus_cont", handleMinusCont);
  server.on("/plus_pulse", handlePlusPulse);
  server.on("/minus_pulse", handleMinusPulse);
  server.on("/stop", handleStop);

  server.begin();
  Serial.println("Server started");
}

void loop() {
  server.handleClient();
}
