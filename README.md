SMART PLANT MONITORING SYSTEM USING ESP32


INTRODUCTION
The Smart Plant Monitoring System is an Internet of Things (IoT)-based project designed to monitor plant conditions using an ESP32 microcontroller. The system uses sensors to collect environmental and soil-related information and provides notifications when attention is needed.
The project integrates a DHT11 temperature and humidity sensor and a soil moisture sensor. The ESP32 processes the sensor readings and communicates with notification services through a Wi-Fi connection. These services include Telegram, Discord, ntfy, and Gmail through IFTTT.
The main objective of the project is to develop a monitoring system that can help users observe plant conditions and receive alerts when the soil moisture level indicates that watering may be necessary.
DESIGN AND TESTING

2.1 General System Design
The Smart Plant Monitoring System uses an ESP32 as its main processing unit. It receives information from the connected sensors, processes the collected data, and determines whether a notification should be sent.
The system follows this general process:
The sensors collect plant-related information.
The ESP32 reads and processes the sensor values.
The program checks the soil moisture condition.
When the soil is detected as dry, an alert message is prepared.
The ESP32 connects to the internet through Wi-Fi.
The notification is transmitted through the configured notification services.


2.2 Hardware Description

The system uses the following hardware components:
ESP32 DevKit V1
The ESP32 serves as the main controller. It handles sensor communication, data processing, Wi-Fi connectivity, and notification requests.
DHT11 Temperature and Humidity Sensor
The DHT11 measures the surrounding temperature and relative humidity. Its data pin is connected to GPIO 13 of the ESP32.
Soil Moisture Sensor
The soil moisture sensor is used to obtain an analog reading representing the moisture condition of the soil. Its analog output is connected to GPIO 32, which corresponds to ADC Channel 4.
Hardware Connections
Component
ESP32 Connection
DHT11 DATA
GPIO 13
DHT11 VCC
3.3V
DHT11 GND
GND
Soil moisture analog output
GPIO 32
Soil moisture VCC
According to module requirements
Soil moisture GND
GND

2.3 Software Description

The system was developed using Visual Studio Code and PlatformIO with the ESP-IDF framework.
The main program is implemented in main.c. It initializes the ESP32 peripherals, establishes Wi-Fi connectivity, initializes the sensors, reads sensor data, and manages notification requests.
The DHT11 sensor communication is handled by the following files:
dht11.c – contains the sensor initialization and data-reading implementation.
dht11.h – contains the sensor data structure and function declarations.

The notification system uses separate source files for the different services:
telegram.c and telegram.h – Telegram notification implementation.
ntfy.c and ntfy.h – ntfy notification implementation.
ifttt.c and ifttt.h – IFTTT notification implementation.
Configuration files contain the required credentials and settings for the notification services. Private credentials are maintained locally and are not included in the public repository.

2.4 Software Setup and Implementation

The ESP32 project was configured using PlatformIO with the ESP-IDF framework. The program includes the required ESP-IDF libraries for GPIO control, ADC operation, Wi-Fi communication, event handling, and FreeRTOS task management.
The Wi-Fi module is initialized to allow the ESP32 to connect to the configured wireless network. Sensor initialization is performed before the continuous monitoring process begins.
The program repeatedly reads the soil moisture sensor and attempts to obtain temperature and humidity measurements from the DHT11. When the soil moisture condition meets the configured dry-soil threshold, an alert message is prepared and placed in a notification queue.
A separate notification task processes queued alerts and sends them through the configured notification services when Wi-Fi connectivity is available.

2.5 Testing Procedures

The following procedures were performed during system testing:
Connect the ESP32 to the computer.
Open the Smart Plant Monitoring project in Visual Studio Code.
Build and upload the program using PlatformIO.
Open the device monitor to observe serial output.
Check whether the ESP32 successfully initializes the sensors.
Observe the soil moisture readings.
Observe the DHT11 temperature and humidity reading attempts.
Check the notification services and their corresponding responses.
Record errors and identify the parts requiring improvement.


DOCUMENTATION
3.1 Program Structure

The software is divided into separate source and header files to organize the system functions.
main.c
The main application file manages the system initialization, Wi-Fi connection, sensor reading process, soil moisture condition checking, and notification task.
dht11.c and dht11.h
These files handle communication with the DHT11 sensor. The driver sends the required start signal, reads the sensor response, processes the transmitted data, and checks the checksum before returning the temperature and humidity values.
Notification Modules
The Telegram, ntfy, and IFTTT modules handle communication with their respective notification services.

3.2 Important Program Functions
Wi-Fi Initialization
The Wi-Fi initialization function configures the ESP32 as a station and connects it to the configured wireless network.
Sensor Initialization
The sensor initialization process configures the required GPIO and ADC resources before the monitoring loop begins.
DHT11 Reading
The DHT11 reading function attempts to retrieve temperature and humidity data. The returned result determines whether the measurement is valid or whether a reading error occurred.
Soil Moisture Monitoring
The ADC is used to obtain the analog value from the soil moisture sensor. The program processes this value and determines the moisture percentage based on its configured conversion logic.

Notification Task
The notification task handles queued alert messages and sends them through the available notification modules.

<img width="1920" height="1080" alt="image" src="https://github.com/user-attachments/assets/7fb40e1f-d403-4f48-91d4-c7e471247030" />

<img width="1920" height="1080" alt="image" src="https://github.com/user-attachments/assets/356595ad-bc4f-495b-a23d-d7fbd2db782c" />

<img width="1920" height="1080" alt="image" src="https://github.com/user-attachments/assets/c549de37-5ee7-4bcf-832b-aaadc69025a8" />


3.3 System Diagrams

Figure 1. System Architecture Diagram
ESP32 receives data from the DHT11 and soil moisture sensor, processes the information, and communicates with the notification services through Wi-Fi.

Figure 2. Hardware Connection Diagram

Figure 3. Software Flowchart
The flowchart should illustrate system initialization, Wi-Fi connection, sensor reading, dry-soil checking, notification queue processing, and repeated monitoring.

[BCA152 SYSTEM ARCHITECTURE DIAGRAM AND NOTIFICATIONS.pdf](https://github.com/user-attachments/files/36633197/BCA152.SYSTEM.ARCHITECTURE.DIAGRAM.AND.NOTIFICATIONS.pdf)




RESULTS
4.1 Hardware and Sensor Testing Results
The ESP32 successfully executed the monitoring program and displayed sensor-related information through the serial monitor. 

4.2 Notification Testing Results

The notification modules were tested to determine whether the ESP32 could communicate with external notification services.
Notification Service

Observed Result

NTFY The ntfy and Gmail through IFTTT services returned successful HTTP responses during the recorded tests.
HTTP Status 200 – Successful
Gmail through IFTTT HTTP Status 200 – Successful
Telegram Bot created and Chat ID configured; successful message delivery.


4.3 Error Analysis

Several issues were observed during system testing.

4.4 System Performance Evaluation

The system demonstrated that the ESP32 could execute the monitoring program, perform repeated sensor-reading attempts, and communicate successfully with selected notification.

Conclusion
The Smart Plant Monitoring System using ESP32 successfully demonstrated plant condition monitoring through the DHT11 temperature and humidity sensor and soil moisture sensor. The system was able to collect sensor readings and provide notifications when dry soil conditions were detected. The notification features were successfully integrated with Telegram, ntfy, and IFTTT, allowing users to receive alerts through these platforms.
