# Safety Protocol

## General Rules
- Won't use any mains connected circuits
- At maximum 24V AC/DC
- Experiments will be done in school lab
- Workbench will have no flammable items and will have insulated surface\
- Safety gear will be used (e.g insulated gloves, safety glasses)
- Fire extinguisher present nearby

## Fault Specific Rules
| Fault Type | Safety Measures |
|------------|-----------------|
|**Partial Discharge (flash cap)**| Use a small flash capacitor. Place inside acrylic box<sup>1</sup>. Charge via separate DC supply. Discharge with insulated trigger. After each run, O will short the capacitor with resistor to fully discharge.|
|**Series Arc (neon tester)**| Use a 12 V transformer + neon tester. Current‑limit with resistor. Place in enclosure to avoid flying sparks.|
|**Inter‑Turn Short**| Modify motor coil disconnected from mains. Use bench DC supply.|
|**Capacitor Leakage**| Stress test old capacitor with low‑voltage DC. Use isolation resistor to limit current. Place in acrylic box since caps can burst.|
|**Harmonic Injection**| Use ESP32 PWM → LC filter to inject harmonics into dummy load (lamp).|
|**Transient Surges**| Use ESP32 PWM → LC filter |

\[1\]: Acrylic box will let us look through the box and see the setup, while keeping us safe.

## After Each Experiment
- Discharge and store all capacitors
- Keep a log of fault type tested and results, along with a confirmation that the faults were handled safely

## Signatures

Teacher Name: ____________________________________________

Teacher Signature: ____________________________________________

Date: _________________________