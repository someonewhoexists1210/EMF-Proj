| Fault | Frequency | Reason |
|-|-|-|
| Partial discharge | 30 - 100kHz | IEC 60270  suggests measuring in the frequency window of 30–100kHz |
| Series Arc | 5 kHz to 100 kHz | Most concentrated around 200 kHz, but main signatures can be covered upto 100 kHz without needing some higher priced componets |
| Inter‑turn Motor Short (ITMS) | 50 Hz - 5 kHz | ITMS can cause extra harmonics, so we detect upto 100 harmonics |
| Capacitor leakage | 30 Hz - 100 kHz| True leakage current is a low‑frequency/DC phenomenon, but in appliances using SMPS, capacitor degradation changes the path for switching‑frequency noise. We target 30 Hz–100 kHz, which captures both the mains harmonics affected by altered power factor and the low‑frequency sidebands of switching noise |
| Harmonic Injection | <5kHz | The most significant harmonics are only upto this point, so no use above that |
| Transient Surges | 1 - 100 kHz | Broadband spikes are mainly in this area, sometimes higher, but above 100 kHz, the PCB and cables may cause problems | 

Overall frequency band = 30 - 100 kHz


Reason for adc choices:
~~MSP3202 - Higher sampling rate than ESP's default ADC, and a relatively cheaper option than other ADC's with the same sampling rate. Limitation: is 10 bit, in the future, will use a better adc.~~

~~ADC121C021CIMK - Has 12-bit resolution, which is an upgrade from MSP3202's 10-bit, while actually being cheaper and an almost double maximum sampling rate. ~₹250 for this compared to the ~₹320 for the mcp3202.~~

ADS8028: Better sampling rate (1 msps), which is needed for fully reconstructing the signal of 150 kHz