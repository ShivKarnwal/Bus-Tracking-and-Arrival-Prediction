
#include <LiquidCrystal.h>
#include <SoftwareSerial.h>

// ==================================================
// LCD WIRING - UNCHANGED
// RS=7, E=6, D4=5, D5=4, D6=3, D7=2
// ==================================================

LiquidCrystal lcd(7, 6, 5, 4, 3, 2);

// ==================================================
// ESP8266 CONNECTION - UNCHANGED
// ESP8266 D4 (GPIO2 / TX) -> UNO D10 (RX)
// ESP8266 GND             -> UNO GND
// ==================================================

SoftwareSerial espSerial(10, 11);

// ==================================================
// BUS INFORMATION
// ==================================================

float busLat = 0.0;
float busLon = 0.0;
float distanceKm = -1.0;
float etaMinutes = -1.0;

String destinationName = "";
String inputLine = "";

bool gpsReceived = false;
bool discardIncomingLine = false;

// ==================================================
// SCREEN CONTROL
// ==================================================

int screenNumber = 0;
int scrollPosition = 0;

bool destinationStarted = false;
bool destinationFinished = false;

unsigned long lastDataTime = 0;
unsigned long lastScrollTime = 0;
unsigned long lastScreenTime = 0;
unsigned long destinationEndTime = 0;

// ==================================================
// TIMING SETTINGS
// ==================================================

const unsigned long SCROLL_INTERVAL = 350;
const unsigned long FINAL_NAME_HOLD = 1500;
const unsigned long SHORT_NAME_HOLD = 4000;
const unsigned long INFO_SCREEN_TIME = 3000;

const unsigned long GPS_DISCONNECT_TIMEOUT = 120000;

// ==================================================
// RECEIVE AND PROCESS ESP8266 PACKET
//
// Format:
// latitude,longitude,distance,eta,destination
//
// Example:
// 22.719600,75.857700,-1.00,-1.0,
//
// ==================================================

void processData(String data) {

  data.trim();

  if (data.length() == 0) {
    return;
  }

  Serial.print("ESP DATA RECEIVED: ");
  Serial.println(data);

  int c1 = data.indexOf(',');

  if (c1 < 0) {
    Serial.println("ERROR: Missing latitude separator");
    return;
  }

  int c2 = data.indexOf(',', c1 + 1);

  if (c2 < 0) {
    Serial.println("ERROR: Missing longitude separator");
    return;
  }

  int c3 = data.indexOf(',', c2 + 1);

  if (c3 < 0) {
    Serial.println("ERROR: Missing distance separator");
    return;
  }

  int c4 = data.indexOf(',', c3 + 1);

  if (c4 < 0) {
    Serial.println("ERROR: Missing ETA separator");
    return;
  }

  String latText = data.substring(0, c1);
  String lonText = data.substring(c1 + 1, c2);
  String distanceText = data.substring(c2 + 1, c3);
  String etaText = data.substring(c3 + 1, c4);

  latText.trim();
  lonText.trim();
  distanceText.trim();
  etaText.trim();

  if (latText.length() == 0 || lonText.length() == 0 ||
      distanceText.length() == 0 || etaText.length() == 0) {

    Serial.println("ERROR: Empty numeric field");
    return;
  }

  float newLat = latText.toFloat();
  float newLon = lonText.toFloat();
  float newDistance = distanceText.toFloat();
  float newETA = etaText.toFloat();

  // Validate coordinates.

  if (newLat < -90.0 || newLat > 90.0 ||
      newLon < -180.0 || newLon > 180.0 ||
      (newLat == 0.0 && newLon == 0.0)) {

    Serial.println("ERROR: Invalid GPS coordinates");
    return;
  }

  // Accept valid GPS and prediction data.

  bool wasDisconnected = !gpsReceived;

  busLat = newLat;
  busLon = newLon;
  distanceKm = newDistance;
  etaMinutes = newETA;

  String newName = data.substring(c4 + 1);
  newName.trim();

  // Reset destination scrolling only when the name changes.

  if (newName != destinationName) {

    destinationName = newName;

    scrollPosition = 0;
    destinationStarted = false;
    destinationFinished = false;

    if (screenNumber == 0 && gpsReceived) {
      lcd.clear();
      lastScreenTime = millis();
    }
  }

  gpsReceived = true;
  lastDataTime = millis();

  Serial.println("GPS DATA ACCEPTED");
  Serial.print("LATITUDE: ");
  Serial.println(busLat, 6);

  Serial.print("LONGITUDE: ");
  Serial.println(busLon, 6);

  Serial.print("DISTANCE: ");
  Serial.println(distanceKm, 2);

  Serial.print("ETA: ");
  Serial.println(etaMinutes, 1);

  Serial.println("LCD GPS CONNECTION ACTIVE");

  // Restore destination screen after reconnection.

  if (wasDisconnected) {

    screenNumber = 0;

    scrollPosition = 0;

    destinationStarted = false;
    destinationFinished = false;

    lastScreenTime = millis();

    lcd.clear();
  }
}

// ==================================================
// READ ESP8266 SERIAL DATA
// ==================================================

void readESP() {

  while (espSerial.available() > 0) {

    char c = (char)espSerial.read();

    // A complete packet ends with newline.

    if (c == '\n') {

      if (!discardIncomingLine && inputLine.length() > 0) {
        processData(inputLine);
      }

      inputLine = "";
      discardIncomingLine = false;

    }

    else if (c != '\r') {

      if (discardIncomingLine) {
        continue;
      }

      if (inputLine.length() < 180) {

        inputLine += c;

      } else {

        Serial.println("ERROR: Incoming packet too long");

        inputLine = "";
        discardIncomingLine = true;
      }
    }
  }
}

// ==================================================
// DESTINATION DISPLAY START
// ==================================================

void startDestinationScreen() {

  scrollPosition = 0;

  destinationStarted = true;
  destinationFinished = false;

  lastScrollTime = millis();
  lastScreenTime = millis();

  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("DESTINATION");
}

// ==================================================
// DISPLAY 16 CHARACTER WINDOW
// ==================================================

void drawDestination() {

  lcd.setCursor(0, 0);
  lcd.print("DESTINATION     ");

  lcd.setCursor(0, 1);

  String textToShow = destinationName;

  if (textToShow.length() == 0) {

    lcd.print("Not selected    ");

    return;
  }

  for (int i = 0; i < 16; i++) {

    int index = scrollPosition + i;

    if (index < (int)textToShow.length()) {

      lcd.print(textToShow.charAt(index));

    } else {

      lcd.print(' ');
    }
  }
}

// ==================================================
// DESTINATION SCROLLING
// ==================================================

void handleDestinationScreen() {

  if (!destinationStarted) {

    startDestinationScreen();

    drawDestination();
  }

  int nameLength = destinationName.length();

  // No destination entered.

  if (nameLength == 0) {

    if (millis() - lastScreenTime >= SHORT_NAME_HOLD) {

      changeToNextScreen();
    }

    return;
  }

  // Short destination names.

  if (nameLength <= 16) {

    if (millis() - lastScreenTime >= SHORT_NAME_HOLD) {

      changeToNextScreen();
    }

    return;
  }

  // Long destination names.

  if (!destinationFinished) {

    if (millis() - lastScrollTime >= SCROLL_INTERVAL) {

      lastScrollTime = millis();

      if (scrollPosition < nameLength) {

        scrollPosition++;

        drawDestination();
      }

      if (scrollPosition >= nameLength) {

        destinationFinished = true;

        destinationEndTime = millis();
      }
    }
  }

  // Hold after the complete destination has scrolled away.

  if (destinationFinished) {

    if (millis() - destinationEndTime >= FINAL_NAME_HOLD) {

      changeToNextScreen();
    }
  }
}

// ==================================================
// LATITUDE SCREEN
// ==================================================

void showLatitude() {

  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("BUS LATITUDE");

  lcd.setCursor(0, 1);
  lcd.print(busLat, 6);
}

// ==================================================
// LONGITUDE SCREEN
// ==================================================

void showLongitude() {

  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("BUS LONGITUDE");

  lcd.setCursor(0, 1);
  lcd.print(busLon, 6);
}

// ==================================================
// DISTANCE SCREEN
// ==================================================

void showDistance() {

  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("DISTANCE TO STOP");

  lcd.setCursor(0, 1);

  if (distanceKm >= 0) {

    lcd.print(distanceKm, 2);
    lcd.print(" km");

  } else {

    lcd.print("Set destination");
  }
}

// ==================================================
// ETA SCREEN
// ==================================================

void showETA() {

  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("ARRIVAL TIME");

  lcd.setCursor(0, 1);

  if (etaMinutes >= 0) {

    lcd.print(etaMinutes, 1);
    lcd.print(" minutes");

  } else {

    lcd.print("Not available");
  }
}

// ==================================================
// CHANGE TO NEXT SCREEN
// ==================================================

void changeToNextScreen() {

  screenNumber++;

  if (screenNumber > 4) {

    screenNumber = 0;
  }

  lastScreenTime = millis();

  destinationStarted = false;
  destinationFinished = false;

  scrollPosition = 0;

  switch (screenNumber) {

    case 0:

      lcd.clear();

      startDestinationScreen();

      drawDestination();

      break;

    case 1:

      showLatitude();

      break;

    case 2:

      showLongitude();

      break;

    case 3:

      showDistance();

      break;

    case 4:

      showETA();

      break;
  }
}

// ==================================================
// GPS WAITING / DISCONNECTED SCREEN
// ==================================================

void showWaiting() {

  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("PHONE GPS");

  lcd.setCursor(0, 1);
  lcd.print("DISCONNECTED");
}

// ==================================================
// SETUP
// ==================================================

void setup() {

  Serial.begin(115200);

  // ESP8266 TX -> Arduino D10 RX.
  // Both devices communicate at 9600 baud.

  espSerial.begin(9600);
  espSerial.listen();

  lcd.begin(16, 2);

  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("SMART BUS");

  lcd.setCursor(0, 1);
  lcd.print("TRACKING SYSTEM");

  Serial.println();
  Serial.println("================================");
  Serial.println("SMART BUS TRACKING SYSTEM");
  Serial.println("ARDUINO UNO STARTED");
  Serial.println("ESP RX PIN: D10");
  Serial.println("ESP BAUD: 9600");
  Serial.println("USB DEBUG: 115200");
  Serial.println("WAITING FOR ESP8266 DATA");
  Serial.println("================================");

  delay(2000);

  showWaiting();

  lastScreenTime = millis();
}

// ==================================================
// MAIN LOOP
// ==================================================

void loop() {

  // Continuously receive ESP8266 packets.

  readESP();

  // Check GPS disconnection timeout.

  if (gpsReceived &&
      millis() - lastDataTime > GPS_DISCONNECT_TIMEOUT) {

    gpsReceived = false;

    screenNumber = 0;

    destinationStarted = false;
    destinationFinished = false;

    scrollPosition = 0;

    Serial.println("GPS DISCONNECTED - TIMEOUT");

    showWaiting();

    return;
  }

  // Wait for first valid GPS packet.

  if (!gpsReceived) {

    return;
  }

  // Destination screen manages its own scrolling.

  if (screenNumber == 0) {

    handleDestinationScreen();

    return;
  }

  // Other screens remain visible for 3 seconds.

  if (millis() - lastScreenTime >= INFO_SCREEN_TIME) {

    changeToNextScreen();
  }
}
