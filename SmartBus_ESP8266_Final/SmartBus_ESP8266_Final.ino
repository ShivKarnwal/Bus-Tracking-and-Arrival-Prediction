
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <math.h>

// ==================================================
// WIFI SETTINGS
// ==================================================

const char* WIFI_SSID = "Shiv";
const char* WIFI_PASSWORD = "12345678";

ESP8266WebServer server(80);

// ==================================================
// GPS DATA
// ==================================================

float busLat = 0.0;
float busLon = 0.0;
float gpsAccuracy = 0.0;

bool gpsReceived = false;

unsigned long lastGPSUpdate = 0;

// ==================================================
// DESTINATION DATA
// ==================================================

String destinationName = "";

float stopLat = 0.0;
float stopLon = 0.0;

float averageSpeed = 25.0;

bool stopConfigured = false;

// ==================================================
// DISTANCE AND ETA
// ==================================================

float busDistanceKm = -1.0;
float busEtaMinutes = -1.0;

// ==================================================
// LCD SERIAL TRANSMISSION
// ESP8266 D4 (GPIO2) TX -> Arduino D10 RX
// ==================================================

unsigned long lastLCDTransmission = 0;

const unsigned long LCD_SEND_INTERVAL = 1000;

// ==================================================
// DASHBOARD HTML
// ==================================================

const char webpage[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html>
<head>

<meta name="viewport" content="width=device-width, initial-scale=1">

<title>Smart Bus Tracking System</title>

<link rel="stylesheet"
href="https://unpkg.com/leaflet@1.9.4/dist/leaflet.css">

<style>

* {
  box-sizing:border-box;
}

body {
  margin:0;
  font-family:Arial,sans-serif;
  background:#eef2f7;
  color:#172033;
}

header {
  background:#102a43;
  color:white;
  padding:20px;
  text-align:center;
}

.container {
  max-width:1000px;
  margin:auto;
  padding:15px;
}

.card {
  background:white;
  padding:18px;
  border-radius:12px;
  margin-bottom:15px;
  box-shadow:0 2px 9px #00000012;
}

input {
  width:100%;
  padding:13px;
  margin:7px 0 12px;
  border:1px solid #ccd4df;
  border-radius:7px;
  font-size:16px;
}

button {
  width:100%;
  border:0;
  padding:13px;
  background:#087e8b;
  color:white;
  border-radius:7px;
  font-size:16px;
  font-weight:bold;
}

button:disabled {
  opacity:.6;
}

#map {
  height:350px;
  border-radius:10px;
}

.grid {
  display:grid;
  grid-template-columns:repeat(2,1fr);
  gap:12px;
}

.value {
  font-size:19px;
  font-weight:bold;
  margin-top:8px;
  overflow-wrap:anywhere;
}

.small {
  color:#667085;
  font-size:13px;
}

.status {
  font-weight:bold;
  color:#087e8b;
}

@media(max-width:600px) {

  .grid {
    grid-template-columns:1fr;
  }

  #map {
    height:300px;
  }

}

</style>
</head>

<body>

<header>

<h2>SMART BUS TRACKING SYSTEM</h2>

<div>Live Bus Location & Arrival Prediction</div>

</header>

<div class="container">

<div class="card">

<h3>Set Bus Destination</h3>

<label>Enter destination place name</label>

<input id="destination"
type="text"
placeholder="Example: Rajwada, Indore">

<label>Average bus speed (km/h)</label>

<input id="speed"
type="number"
value="25"
min="1"
max="120">

<button id="searchButton" onclick="setDestination()">
SEARCH AND SET DESTINATION
</button>

<p id="message" class="status">
Enter a place name to set destination.
</p>

</div>

<div class="card">

<h3>Live Bus Map</h3>

<div id="map"></div>

<p class="small">
Blue marker: Bus | Red marker: Destination
</p>

</div>

<div class="card">

<h3>Tracking Information</h3>

<div class="grid">

<div>
<div class="small">BUS GPS STATUS</div>
<div class="value" id="gpsStatus">Waiting...</div>
</div>

<div>
<div class="small">DESTINATION</div>
<div class="value" id="destinationValue">Not set</div>
</div>

<div>
<div class="small">BUS LATITUDE</div>
<div class="value" id="latitude">--</div>
</div>

<div>
<div class="small">BUS LONGITUDE</div>
<div class="value" id="longitude">--</div>
</div>

<div>
<div class="small">DISTANCE TO DESTINATION</div>
<div class="value" id="distance">--</div>
</div>

<div>
<div class="small">ESTIMATED ARRIVAL TIME</div>
<div class="value" id="eta">--</div>
</div>

</div>
</div>
</div>

<script src="https://unpkg.com/leaflet@1.9.4/dist/leaflet.js"></script>

<script>

const map = L.map('map').setView([22.7196,75.8577],12);

L.tileLayer('https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png',{
  maxZoom:19,
  attribution:'&copy; OpenStreetMap'
}).addTo(map);

let busMarker = null;
let destinationMarker = null;
let destinationPoint = null;

async function setDestination() {

  const place = document.getElementById('destination').value.trim();

  const speed = Number(document.getElementById('speed').value);

  const button = document.getElementById('searchButton');

  const message = document.getElementById('message');

  if (!place) {
    message.textContent = 'Please enter destination.';
    return;
  }

  if (!Number.isFinite(speed) || speed <= 0 || speed > 120) {
    message.textContent = 'Enter valid average speed.';
    return;
  }

  button.disabled = true;

  message.textContent = 'Searching destination...';

  try {

    const url =
      'https://nominatim.openstreetmap.org/search?format=jsonv2&limit=1&q='
      + encodeURIComponent(place);

    const response = await fetch(url);

    if (!response.ok) {
      throw new Error('Location search service unavailable.');
    }

    const results = await response.json();

    if (!results.length) {
      throw new Error('Destination not found.');
    }

    const lat = Number(results[0].lat);
    const lon = Number(results[0].lon);

    const params = new URLSearchParams({
      lat:lat,
      lon:lon,
      name:place,
      speed:speed
    });

    const saveResponse = await fetch('/setstop?' + params.toString());

    if (!saveResponse.ok) {
      throw new Error('Could not save destination.');
    }

    destinationPoint = [lat,lon];

    if (destinationMarker) {
      map.removeLayer(destinationMarker);
    }

    destinationMarker = L.marker(destinationPoint)
      .addTo(map)
      .bindPopup('Destination: ' + place)
      .openPopup();

    document.getElementById('destinationValue').textContent = place;

    map.setView(destinationPoint,13);

    message.textContent = 'Destination saved successfully.';

    await updateBus();

  } catch(error) {

    message.textContent = error.message;

  }

  button.disabled = false;
}

// ==================================================
// AUTOMATIC DASHBOARD REFRESH
// ==================================================

async function updateBus() {

  try {

    const response = await fetch('/data?t=' + Date.now(), {
      cache:'no-store'
    });

    if (!response.ok) return;

    const data = await response.json();

    if (data.gpsReceived) {

      const position = [data.lat,data.lon];

      document.getElementById('gpsStatus').textContent =
        'GPS CONNECTED';

      document.getElementById('latitude').textContent =
        Number(data.lat).toFixed(6);

      document.getElementById('longitude').textContent =
        Number(data.lon).toFixed(6);

      if (!busMarker) {

        busMarker = L.marker(position)
          .addTo(map)
          .bindPopup('Live Bus Location');

      } else {

        busMarker.setLatLng(position);

      }

      if (!destinationPoint) {
        map.setView(position,14);
      }

    } else {

      document.getElementById('gpsStatus').textContent =
        'WAITING FOR PHONE GPS';

    }

    if (data.stopConfigured) {

      document.getElementById('destinationValue').textContent =
        data.destinationName;

      document.getElementById('distance').textContent =
        data.distance >= 0
        ? data.distance.toFixed(2) + ' km'
        : '--';

      document.getElementById('eta').textContent =
        data.eta >= 0
        ? data.eta.toFixed(1) + ' minutes'
        : '--';

    }

  } catch(error) {

    document.getElementById('gpsStatus').textContent =
      'CONNECTION ERROR';

  }
}

updateBus();

setInterval(updateBus,3000);

</script>

</body>
</html>
)HTML";

// ==================================================
// DISTANCE CALCULATION
// ==================================================

float calculateDistance(
  float lat1,
  float lon1,
  float lat2,
  float lon2
) {

  const float R = 6371.0;

  float dLat = radians(lat2-lat1);
  float dLon = radians(lon2-lon1);

  float a =
    sin(dLat/2) * sin(dLat/2) +
    cos(radians(lat1)) *
    cos(radians(lat2)) *
    sin(dLon/2) *
    sin(dLon/2);

  float c = 2 * atan2(sqrt(a),sqrt(1-a));

  return R*c;
}

// ==================================================
// SEND DATA TO ARDUINO LCD
// ==================================================

void sendLCDData() {

  if (!gpsReceived) {
    return;
  }

  String safeName = destinationName;

  safeName.replace(",", " ");
  safeName.replace("\n", " ");
  safeName.replace("\r", " ");

  // Build one complete packet.
  String packet = "";

  packet += String(busLat, 6);
  packet += ",";

  packet += String(busLon, 6);
  packet += ",";

  packet += String(busDistanceKm, 2);
  packet += ",";

  packet += String(busEtaMinutes, 1);
  packet += ",";

  packet += safeName;

  // Send packet to Arduino through ESP8266 D4 / GPIO2.
  Serial1.println(packet);

  // Wait until serial transmission is complete.
  Serial1.flush();

  lastLCDTransmission = millis();

  // USB Serial Monitor debugging.
  Serial.print("LCD DATA SENT: ");
  Serial.println(packet);
}

// ==================================================
// CALCULATE DISTANCE AND ARRIVAL PREDICTION
// ==================================================

void calculatePrediction() {

  if (!gpsReceived) {
    return;
  }

  if (stopConfigured && averageSpeed > 0) {

    busDistanceKm = calculateDistance(
      busLat,
      busLon,
      stopLat,
      stopLon
    );

    busEtaMinutes =
      (busDistanceKm / averageSpeed) * 60.0;

  } else {

    busDistanceKm = -1.0;
    busEtaMinutes = -1.0;
  }

  sendLCDData();
}

// ==================================================
// RECEIVE PHONE GPS UPDATES
// ==================================================

void handleUpdate() {

  if (!server.hasArg("lat") ||
      !server.hasArg("lon")) {

    server.send(400,"text/plain","Missing GPS coordinates");
    return;
  }

  float lat = server.arg("lat").toFloat();
  float lon = server.arg("lon").toFloat();

  if (lat < -90 || lat > 90 ||
      lon < -180 || lon > 180 ||
      (lat == 0 && lon == 0)) {

    server.send(400,"text/plain","Invalid GPS coordinates");
    return;
  }

  busLat = lat;
  busLon = lon;

  gpsAccuracy = server.hasArg("acc")
    ? server.arg("acc").toFloat()
    : 0.0;

  gpsReceived = true;

  lastGPSUpdate = millis();

  Serial.println();
  Serial.println("PHONE GPS RECEIVED");

  Serial.print("LATITUDE: ");
  Serial.println(busLat, 6);

  Serial.print("LONGITUDE: ");
  Serial.println(busLon, 6);

  Serial.print("GPS ACCURACY: ");
  Serial.println(gpsAccuracy, 1);

  calculatePrediction();

  server.send(200,"text/plain","GPS location received");
}

// ==================================================
// SAVE DESTINATION
// ==================================================

void handleSetStop() {

  if (!server.hasArg("lat") ||
      !server.hasArg("lon") ||
      !server.hasArg("name") ||
      !server.hasArg("speed")) {

    server.send(400,"text/plain","Missing destination details");
    return;
  }

  float lat = server.arg("lat").toFloat();
  float lon = server.arg("lon").toFloat();
  float speed = server.arg("speed").toFloat();

  String name = server.arg("name");

  name.trim();

  if (lat < -90 || lat > 90 ||
      lon < -180 || lon > 180 ||
      (lat == 0 && lon == 0) ||
      name.length() == 0 ||
      speed <= 0 || speed > 120) {

    server.send(400,"text/plain","Invalid destination details");
    return;
  }

  name.replace(",", " ");
  name.replace("\n", " ");
  name.replace("\r", " ");
  name.replace("\"", "");

  if (name.length() > 40) {
    name = name.substring(0,40);
  }

  stopLat = lat;
  stopLon = lon;

  averageSpeed = speed;

  destinationName = name;

  stopConfigured = true;

  Serial.println();
  Serial.println("DESTINATION SAVED");

  Serial.print("DESTINATION: ");
  Serial.println(destinationName);

  Serial.print("LATITUDE: ");
  Serial.println(stopLat, 6);

  Serial.print("LONGITUDE: ");
  Serial.println(stopLon, 6);

  Serial.print("AVERAGE SPEED: ");
  Serial.println(averageSpeed, 1);

  calculatePrediction();

  server.send(200,"text/plain","Destination saved");
}

// ==================================================
// JSON STRING ESCAPING
// ==================================================

String jsonEscape(String value) {

  String output = "";

  for (unsigned int i = 0; i < value.length(); i++) {

    char c = value.charAt(i);

    if (c == '"' || c == '\\') {
      output += '\\';
      output += c;
    }
    else if (c == '\n') {
      output += "\\n";
    }
    else if (c == '\r') {
      output += "\\r";
    }
    else if (c == '\t') {
      output += "\\t";
    }
    else if ((unsigned char)c >= 32) {
      output += c;
    }
  }

  return output;
}

// ==================================================
// SEND DATA TO DASHBOARD
// ==================================================

void handleData() {

  String json = "{";

  json += "\"gpsReceived\":";
  json += gpsReceived ? "true" : "false";

  json += ",\"lat\":";
  json += String(busLat, 6);

  json += ",\"lon\":";
  json += String(busLon, 6);

  json += ",\"accuracy\":";
  json += String(gpsAccuracy, 1);

  json += ",\"age\":";
  json += String(
    gpsReceived
      ? (millis() - lastGPSUpdate) / 1000
      : 0
  );

  json += ",\"stopConfigured\":";
  json += stopConfigured ? "true" : "false";

  json += ",\"destinationName\":\"";
  json += jsonEscape(destinationName);
  json += "\"";

  json += ",\"distance\":";
  json += String(busDistanceKm, 2);

  json += ",\"eta\":";
  json += String(busEtaMinutes, 1);

  json += "}";

  server.sendHeader("Cache-Control","no-store");

  server.send(200,"application/json",json);
}

// ==================================================
// SETUP
// ==================================================

void setup() {

  Serial.begin(115200);

  // ESP8266 Serial1 is TX-only on GPIO2 (D4).
  Serial1.begin(9600);

  Serial.println();
  Serial.println("================================");
  Serial.println("SMART BUS TRACKING SYSTEM");
  Serial.println("ESP8266 STARTING");
  Serial.println("================================");

  WiFi.mode(WIFI_STA);

  WiFi.begin(WIFI_SSID,WIFI_PASSWORD);

  Serial.println("Connecting to phone hotspot...");

  while (WiFi.status() != WL_CONNECTED) {

    delay(500);

    Serial.print(".");
  }

  Serial.println();

  Serial.println("ESP8266 CONNECTED");

  Serial.print("Dashboard IP: ");
  Serial.println(WiFi.localIP());

  server.on("/", []() {

    server.send_P(200,"text/html",webpage);

  });

  server.on("/update",handleUpdate);

  server.on("/setstop",handleSetStop);

  server.on("/data",handleData);

  server.begin();

  Serial.println("Web Server Started");
  Serial.println("LCD SERIAL: GPIO2 / D4");
  Serial.println("LCD BAUD RATE: 9600");
  Serial.println("Waiting for phone GPS...");
}

// ==================================================
// MAIN LOOP
// ==================================================

void loop() {

  server.handleClient();

  // Keep Wi-Fi connection alive.
  if (WiFi.status() != WL_CONNECTED) {

    WiFi.reconnect();
  }

  // Periodically retransmit latest GPS information.
  // This continues even when the bus is stationary.

  if (gpsReceived &&
      millis() - lastLCDTransmission >= LCD_SEND_INTERVAL) {

    calculatePrediction();
  }
}
