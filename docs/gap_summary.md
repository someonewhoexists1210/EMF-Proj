# Gap Summary

## Existing Solutions
- [Automated appliance recognition using EMF sensors](https://www.sciencedirect.com/science/article/abs/pii/S1474034613000268)
- [Using EMF signature for Appliance Classification](https://ieeexplore.ieee.org/abstract/document/6980072)
- [Contactless sensing of application state transitions using EMF variations](https://dl.acm.org/doi/abs/10.1145/1878431.1878437)

All of these focus on the classification of appliances using electromagnetic fields and are meant to help Non-Intrusive Load Monitoring (NILM). 

- [Electromagnetic flux monitoring for detecting faults in electrical machines](https://aaltodoc.aalto.fi/items/001722a6-3a7b-4af5-8781-18d4be03a559)

This project focuses on large industrial solutions and targets faults in specifically rotars and stators, not household level faults.

- [A Shared-Encoder Transformer Scheme for Multi-Sensor, Multi-Class Fault Classification in Industrial IoT](https://ieeexplore.ieee.org/abstract/document/11037229)

This project focuses on sensor faults, such as bias, drift, noise, etc. and is focused on industrial applications. It also uses a ML model that is trained on industrial data like C-MAPSS and SKAB. This makes it unsuitable for household application.

- Industrial EMSA tools detect faults but are **expensive** and ***not*** for homes.

## Gaps in current research
- No low-cost, EMF-only system for real-time detection of ***faults*** (e.g., arcing, overheating).
- No public dataset of EMF fault signatures in residential appliances.
- Few solutions focus on offline, non-IoT systems usable in Indian homes with no Wi-Fi.

## Safety Gap
Around ***90%*** of fire-related accidents in the country are caused by electricity[^1], with electrical faults such as loose wiring, overloading and arcing being responsible for around ***60%*** of residential fire incidents in India[^2]. Major cities like Mumbai report that an estimate of 69% of fires were due to the failure of electrical installations[^3]. Electrical accidents claim over 12,500 lives annually in India, averaging roughly 34 deaths per day due to electrocution, according to National Crime Records Bureau (NCRB) data. Yet, most low-income homes lack the necessary tools required to detect these faults before they happen, often due to the lack of affordable options. 

## How this project fills the gap
- ESP32 + coil amplifier to capture EMF signatures of household appliances under both normal and fault conditions (arcing, overheating, loose wiring).
- Custom dataset collection: Real-world EMF signatures from 3–4 appliances, with controlled fault simulations for ML training.
- Multi-model ML pipeline: Compared multiple ML model approaches to capture both transient and steady-state anomalies.
- Hybrid inference strategy:
    1. High-accuracy mode – ESP32 streams EMF data via Bluetooth to a smartphone app that runs an optimized model entirely offline (no cloud).
    2. Fallback edge mode – When no phone is available, a lightweight onboard ML model on ESP32 provides real-time basic fault detection.
- Fully low-cost (₹1,500–2,000), offline, and non-invasive, making it viable for low-income Indian households.

## Future Directions
- Expand dataset across regions.
- Integrate multi-modal sensing (thermal/vibration).
- Finalize low-cost PCB version for field deployment.
---

***This system has the potential to reduce household electrical accidents and fire risks, especially in resource-restricted environments.***

[^1]: [Wire & Cable India](https://www.wirecable.in/the-wire-and-cable-industry-fighting-the-fire/#:~:text=The%20scenario%20of%20electrical%20accidents%20in%20India%20is%20far%20grimmer.%20Around%2090%20percent%20of%20fire%2Drelated%20accidents%20in%20the%20country%20are%20caused%20by%20electricity.)
[^2]: [Delhi Fire Services](https://dfs.delhi.gov.in/dfs/fire-safety-precautions-against-electricity-0#:~:text=About%2060%25%20fires%20are%20of%20electric%20origin%20on%20account%20of%20electric%20short%20circuit%2C%20overheating%2C%20overloading%2C%20use%20or%20non%20standard%20appliances%2C%20illegal%20tapping%20of%20electrical%20wires%2C%20improper%20electrical%20wiring%2C%20carelessness%20and%20ignorance%20etc.)
[^3]: [The Indian Express](https://indianexpress.com/article/cities/mumbai/nearly-70-of-fire-incidents-due-to-electric-short-circuits-8281725/#:~:text=%E2%80%9CWe%20have%20found%20that%2069%20per%20cent%20of%20the%20fire%20incidents%20reported%20in%20Mumbai%20happened%20mainly%20due%20to%20the%20failure%20of%20electrical%20installation.)