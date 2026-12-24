# Smart Bus Tracking System

An IoT-based bus tracking prototype that combines smartphone GPS, an ESP8266 NodeMCU, an Arduino UNO, a 16×2 LCD, and a browser-based dashboard to display bus location and estimated arrival information.

## Overview

The system uses a smartphone as the GPS source. The phone sends its location over a Wi-Fi hotspot to the ESP8266. The ESP8266 receives and processes the coordinates, hosts the web dashboard, and sends bus information to an Arduino UNO over serial communication. The Arduino UNO displays the information on a 16×2 LCD.

## Features

- Smartphone-based GPS location using GPSLogger.
- ESP8266 NodeMCU receives GPS coordinates over Wi-Fi.
- Local web server and browser-based tracking dashboard.
- Interactive map using Leaflet and OpenStreetMap.
- Destination search by place name using geocoding.
- Distance calculation between the latest bus location and selected destination.
- Estimated arrival time based on a user-provided average speed.
- Arduino UNO displays destination, latitude, longitude, distance, and ETA on a 16×2 LCD.
- Long destination names scroll across the LCD.

## Hardware Components

- ESP8266 NodeMCU development board
- Arduino UNO
- 16×2 character LCD
- Smartphone with GPS and GPSLogger
- USB power supplies and jumper wires
- Wi-Fi hotspot (phone or another access point)

## System Architecture

```text
 Smartphone (GPSLogger)
          |
          | Wi-Fi / HTTP location updates
          v
   ESP8266 NodeMCU
      |          |
      |          +---- Local web server / Dashboard
      |                         |
      |                         +---- Leaflet + OpenStreetMap
      |                         +---- Destination geocoding
      |                         +---- Distance and ETA display
      |
      | Serial communication
      v
    Arduino UNO
          |
          | LCD control signals
          v
       16×2 LCD
```

## Connections

### ESP8266 NodeMCU to Arduino UNO

| ESP8266 NodeMCU | Arduino UNO | Purpose |
|---|---|---|
| D4 (TX) | D10 (SoftwareSerial RX) | Serial data from ESP8266 to Arduino |
| GND | GND | Common ground |

The Arduino sketch uses `SoftwareSerial espSerial(10, 11)` at 9600 baud. The UNO D11 transmit pin is not required for this one-way data connection.

### Arduino UNO to 16×2 LCD

| LCD Pin / Signal | Arduino UNO Pin |
|---|---|
| RS | D7 |
| E | D6 |
| D4 | D5 |
| D5 | D4 |
| D6 | D3 |
| D7 | D2 |
| RW | GND |
| VSS | GND |
| VDD | 5V |
| VO | Contrast circuit |
| LED+ (pin 15) | 5V through 220Ω resistor |
| LED− (pin 16) | GND |

The LCD wiring matches the Arduino sketch:

```cpp
LiquidCrystal lcd(7, 6, 5, 4, 3, 2);
```

**Important:** Connect the ESP8266 and Arduino grounds together. Do not connect the ESP8266's 3.3V GPIO pins directly to a 5V signal.

## Software and Technologies

- Arduino IDE — microcontroller programming
- Arduino UNO — LCD control
- ESP8266 — Wi-Fi connectivity and local web server
- GPSLogger — smartphone GPS updates
- HTML, CSS and JavaScript — dashboard interface
- Leaflet — interactive map
- OpenStreetMap — map tiles
- Nominatim — destination name geocoding

## How It Works

1. The smartphone obtains its current GPS coordinates.
2. GPSLogger sends the coordinates to the ESP8266 through HTTP requests over the Wi-Fi network.
3. The ESP8266 updates the current bus location and makes the latest information available to the dashboard.
4. The ESP8266 sends the bus coordinates, destination distance, ETA, and destination name to the Arduino UNO over serial communication.
5. The Arduino UNO updates the 16×2 LCD and cycles through the destination, latitude, longitude, distance, and ETA screens.
6. On the dashboard, the user can enter a destination name and an average speed. The destination name is geocoded into coordinates, which are used for distance and ETA calculations.

## Setup

### 1. Configure the Wi-Fi network

Set the Wi-Fi SSID and password in the ESP8266 sketch to match your hotspot or Wi-Fi network.

Do not commit personal Wi-Fi credentials to a public repository. Use placeholders in the public source code and configure your own credentials locally.

### 2. Upload the Arduino sketch

1. Open the Arduino `.ino` file in Arduino IDE.
2. Select the correct Arduino UNO board and COM port.
3. Upload the sketch.
4. Connect the LCD and ESP8266 using the wiring tables above.

### 3. Upload the ESP8266 sketch

1. Open the ESP8266 `.ino` file in Arduino IDE.
2. Install/select the ESP8266 board package if required.
3. Select the correct NodeMCU board and COM port.
4. Upload the sketch.
5. Open Serial Monitor and note the IP address printed by the ESP8266.

### 4. Configure GPSLogger

Configure GPSLogger to send location updates to the ESP8266 using the endpoint format supported by the firmware:

```text
http://ESP_IP/update?lat=%LAT&lon=%LON&acc=%ACC
```

Replace `ESP_IP` with the IP address shown in the ESP8266 Serial Monitor. Keep the phone connected to the same Wi-Fi hotspot/network as the ESP8266.

### 5. Open the dashboard

Open the ESP8266 IP address in a browser on a device connected to the same local Wi-Fi network.

The dashboard is intended for local-network use; it is not automatically accessible over the public internet.

## Distance and ETA

The prototype calculates the straight-line distance between the latest bus coordinates and the selected destination coordinates. Estimated arrival time is calculated using the average speed entered by the user:

```text
ETA (minutes) = Distance (km) / Average Speed (km/h) × 60
```

This is an approximate estimate. It does not currently account for road routes, traffic, road conditions, or stops.

## External Services and Internet Requirement

- OpenStreetMap map tiles are used for map display.
- Nominatim is used for destination-name geocoding.
- Internet access is required for these external map and geocoding services.
- GPS updates and the dashboard communication between devices operate over the local Wi-Fi network.

Please follow the usage policies and rate limits of OpenStreetMap and Nominatim.

## Troubleshooting

| Problem | Checks |
|---|---|
| Dashboard does not open | Confirm the ESP8266 is connected to Wi-Fi and use its current IP address. |
| No phone GPS updates | Confirm GPSLogger is sending requests to the correct ESP8266 IP and that the phone has GPS access. |
| LCD shows disconnected | Check the ESP8266-to-UNO TX/RX connection, common ground, baud rate, and whether serial updates are being sent. |
| LCD shows incorrect characters | Check LCD wiring, contrast circuit, and the LCD pin mapping in the Arduino sketch. |
| Destination cannot be found | Check internet access and the geocoding service response. |
| ETA is unavailable | Set a valid destination and a positive average speed. |

## Limitations

- This is a prototype, not a production-ready public transport tracking service.
- Location accuracy depends on the smartphone GPS and the quality/frequency of GPS updates.
- ETA is based on straight-line distance and average speed, not road-network routing or live traffic.
- The dashboard is hosted on the ESP8266 and is intended for devices on the same local network.
- Map tiles and geocoding depend on third-party services and internet connectivity.

## Future Improvements

- Road-route distance and traffic-aware ETA.
- Improved GPS update monitoring and connection status.
- Multiple bus and route support.
- Passenger-friendly mobile interface.
- Historical location tracking and trip logs.
- Deployment to a secure cloud service for remote access.

## Repository Structure

```text
Smart-Bus-Tracking-System/
├── Arduino/
│   └── SmartBus_Arduino.ino
├── ESP8266/
│   └── SmartBus_ESP8266.ino
└── README.md
```

Adjust the filenames and folder names above to match the actual files in this repository.

## Author

**Shiv Karnwal**

Developed as an IoT and embedded-systems project combining microcontroller hardware, GPS-based location updates, wireless communication, and web technologies.

## License

Choose a license before distributing or reusing this project. For example, the MIT License is a permissive option. Add a `LICENSE` file if you decide to use it.
