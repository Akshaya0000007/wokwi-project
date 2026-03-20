# Smart Cold Chain Monitoring System

## Overview
This project is a smart monitoring system designed for real-time temperature tracking in cold chain storage. It uses a temperature sensor and an exponential thermal model to compare readings with predefined safe limits.

When the temperature goes beyond the safe range, the system triggers alerts using visual and pop-up indicators, ensuring early warning before spoilage occurs. This helps reduce losses in food, medicine, and other temperature-sensitive goods.

The system is implemented using Arduino and simulated in Wokwi, allowing easy testing and visualization without physical hardware.

---

## Features
- Real-time temperature monitoring  
- Exponential thermal model-based analysis  
- Threshold-based alert system  
- Visual and pop-up notifications  
- Simulation using Wokwi  

---

## How It Works
- The temperature sensor continuously measures the environment temperature  
- The system compares the readings with safe limits  
- When the temperature exceeds the threshold:
  - Alerts are triggered  
  - Visual indicators are activated  
  - Warning is displayed to the user  
- This ensures early detection of unsafe conditions  

---

## Components Used
- ESP32(Arduino) 
- Temperature sensor (DHT22)   
- LEDs  
 
- Breadboard (simulation)  
- Connecting wires  

---

## Project Files
- sketch.ino: Main program code  
- diagram.json: Circuit connections for Wokwi  
- libraries.txt: Required libraries  

---

## How to Run
1. Open the project in Wokwi  
2. Click on Start Simulation  
3. Observe temperature changes and system response  

---

## Applications
- Cold storage monitoring  
- Food supply chain  
- Vaccine storage  
- Warehouse temperature control  
 

---
