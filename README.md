# IntelliPlant   
**Solar-Powered Smart Environment Monitoring & Control System**

IntelliPlant is a smart plant-care system that monitors environmental conditions and automatically supports plant growth.  
The system uses **solar energy**, multiple **sensors**, and a **web interface** to provide real-time monitoring and automated control.

---

##  System Overview
The system continuously measures:
- Air temperature and humidity  
- Soil moisture level  
- Light intensity  

Based on sensor readings, IntelliPlant:
- Automatically activates a **water pump** when soil moisture is low  
- Turns on a **lighting system** when sunlight is insufficient  
- Displays real-time data through a **web dashboard**

The system is designed to work independently with minimal human intervention, making it efficient and sustainable.

---

##  Who Is This System For?
- Home gardeners  
- Small farms  
- Greenhouses  
- Anyone looking for an automated plant-care solution

---

##  Hardware Components
- Arduino Uno  
- Soil moisture sensor  
- LDR (light sensor)  
- Temperature sensor  
- LEDs / lighting system  
- Water pump  
- Solar panel  
- Rechargeable battery  
- Breadboard & jumper wires

---

##  Software & Technologies
- **Python**
- **Flask** (web server)
- **PySerial** (Arduino ↔ PC communication)
- **HTML / CSS / JavaScript**
- **Arduino IDE**

---

##  Web Interface
All sensor data is sent from the Arduino to a Python Flask server via serial communication.  
The data is processed and displayed on a user-friendly web interface that updates in real time, allowing users to monitor plant conditions from anywhere.

---

##  How to Run the Project

###  Install dependencies
```bash
pip install -r requirements.txt
