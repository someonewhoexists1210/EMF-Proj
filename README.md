# EMF-Based Fault Detection in Household Appliances
_A Low-Cost, Non-Invasive Hybrid ML System for Preventing Electrical Hazards_

### *Status*

Paused (July–November 2025). The sensor front end, ESP32 firmware and data pipeline were built and iterated through eight schematic revisions, but hardware integration problems stopped the project before experimental validation. The ML classification and mobile app below were planned and never built.

## Overview
This project explores the use of electromagnetic field (EMF) patterns to detect electrical faults (e g., arcing, overheating, loose connections) in household appliances.

Using a coil-based EMF sensor + amplifier connected to an ESP32, the system captures EMF signatures from appliances under normal and fault conditions. These signatures are processed by machine learning models to classify faults offline without relying on cloud infrastructure.

The solution is affordable, non-invasive, and designed for low-income homes in India, where electrical fires are a major safety hazard.

## Impact
- Electrical faults cause ~60% of residential fire incidents in India.
- Affordable fault detection devices are rare in low-income homes.
- This project aims to provide early fault detection without IoT/cloud, preventing fires and saving lives.
- More here: [gap_summary.md](docs/gap_summary.md#safety-gap)

## Design
- Non-invasive EMF sensing – No need to tamper with appliance wiring.
- Hybrid ML inference:
  - High-accuracy mode: ESP32 streams EMF data via Bluetooth to a smartphone app running a TensorFlow Lite CNN.
  - Fallback mode: A lightweight onboard model runs directly on ESP32 for basic detection.
- Low Cost Hardware
- No WiFi or cloud access required

## Repo Structure

<pre>
/
├── hardware/           # Circuit diagrams, PCB design, photos
├── firmware/           # ESP32/Arduino code for data collection + Bluetooth
├── data/               # Raw EMF data, processed EMF data, metadata.csv for labeling
├── docs/               # Gap summary,
├── logs/               # Weekly progress logs
└── README.md         
</pre>

## Hardware Structure
WIP

## Workflow
WIP

