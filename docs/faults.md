| Fault Type| Safety Hazard| Real‑World Impact| 
|-|-|-|
| **1. Partial Discharge (PD)**| Silent insulation erosion leading to hidden shorts and wall‑cavity fires.| Early detection of PD can prevent weeks‑ahead breakdowns—stopping fires before visible signs; pro‑active home safety.|
|**2. Series Arc Fault**| High‑energy sparks at switch/connector contacts ignite nearby flammable materials (wood, curtains).| Arc faults cause \~35,000 U.S. home fires/yr; in India a similar proportion of electrical‑fire incidents—major fire ignition source. |
| **3. Inter‑turn Motor Short**| Localized hot spots inside motor windings burn insulation, then ignite motor housing. | Motors are ubiquitous; |
|**4. Capacitor Dielectric Aging**| Leakage currents overheat PCB traces in SMPS/CFLs, melting casings and sparking fires.| Aging caps in chargers and lamps are hidden fire risks|
|**5. Harmonic Injection**| Odd‑harmonics/surges from faulty inverters stress wiring and motors—overheating insulation silently until failure.| Power‑quality faults degrade wiring and appliances over time, may cause fires. | 
|**6. Transient Surges**| High voltage spikes stress insulation, capacitors, and semiconductors. Can cause breakdown of insulation, premature capacitor failure, or burnt PCB traces. Surges may trigger arcs, leading to fires or appliance destruction. | In low‑income homes, lack of surge protection increases risk. |





## Emulation of each fault type
1. ### Partial Discharge (PD) via Flash‑Cap

    **Emulation**: Use a charged flash capacitor (camera flash circuit) that discharges across a small air gap. The rapid dV/dt and spark current generate broadband spectral content.

    **How it should mimic the actual faults that happen**: Tiny voids or cracks in cable/motor insulation create nanosecond‑scale sparks at hundreds of volts. These produce broadband RF pulses, which are very similar to the emulated sparks that the charged flash capacitor would produce, except at a smaller scale.

    **How to test**: Will compare the time-domain pulse shape and the frequency spectrum of the Partial Discharge of the charged flash capacitor to the partial discharge on a real transformer winding. Will check if there is at least 80% correlation.

---

2. ### Series Arc Fault
    **Emulation**: A neon‑lamp spark tester repeatedly arcs under 12 V.

    **How it should mimic the actual faults that happen**: Loose switch contacts momentarily separate and reconnect, creating metal‑to‑metal arcs and RF bursts in the kHz–MHz range. The neon-lamp spark should replicate the same RF bursts.

    **How to test**: Will overlay the FFT peaks of a bench arc and a controlled arc on a live mains switch to test if the same spikes and harmonics emerge

---

3. ### Inter‑turn Motor Short

   **Emulation**: Solder a low‑value resistor (5 Ω) across a few turns of a 12 V DC motor winding. Run the motor under no‑load and record the EMF with the coil & amplifier.

   **How it should mimic the actual faults that happen**: In a real inter‑turn short, two side by side winding turns become electrically connected, creating a localized hotspot. This changes the motor’s magnetic flux. The resistor across turns recreates the same shunt current path and flux distortion.

   **How to test**: I will record the motor’s EMF without the resistor and with the resistor. Then I will compute FFTs of both signals and overlay them to verify that the same patterns appear in the “shorted” case, with amplitude ratios matching within 5%.

---

4. ### Capacitor Dielectric Aging (Leakage)

   **Emulation**: Do 100 rapid charge/discharge cycles at 12 V to a 100 µF electrolytic capacitor, then apply DC voltage and record the EMF noise via the coil.

   **How it should mimic the actual faults that happen**: Real aging capacitors develop small cracks in their dielectric, which cause random micro‑pulses of leakage current and raise the low‑frequency noise floor as the dielectric disintegrates. By using multiple charge discharge cycles those micro‑cracks are accelerated, and the resulting leakage pulses in the bench cap are equal in character to those in a failing SMPS input capacitor.

   **How to test**: Compare the FFT of the aged bench cap’s leakage noise to that of a known failed SMPS capacitor. Overlay the spectra and verify that the noise floor elevation and pulse‑arrival statistics (e.g., inter‑pulse intervals) are statistically the same.

---

5. ### Harmonic Injection 
   **Emulation**: Use an ESP32 PWM output filtered through an LC network (L = 10 mH, C = 0.1 µF) to generate pure 150 Hz (3rd harmonic) and 250 Hz (5th harmonic) signals, plus programmable transient voltage steps.

   **How it should mimic the actual faults that happen**: Faulty inverters and non‑linear loads inject odd harmonics into the mains current and produce transient surges when switching events occur. These show as clear spectral peaks at 3× and 5× the fundamental plus occasional step changes. The PWM+LC approach replicates those same harmonic components and transient profiles at low voltage.

   **How to test**: First I will record the EMF harmonics from a cheap inverter output under controlled conditions. Then record the PWM‑generated harmonics. Compute and overlay their FFTs to confirm that the peak frequencies and relative amplitudes align within 10% of each other, and that the transient steps produce matching time‑domain signatures.

6. ### Transient Surge Injection
   **Emulation**: Use ESP32 PWM output to generate programmable transient steps combined with a small LC network to smooth edges.

   **How it should mimic the actual faults that happen**: Transient surges happen when appliances switch on/off or when the grid has sudden disturbances. These surges create short, broadband bursts. PWM‑generated steps replicate the time‑domain spikes and broadband energy only that it is much safer due to low voltage.

   **How to test**:Capture EMF waveform of a real device being switched on/off and capture the PWM‑generated transient waveform. Compare FFT + time‑domain response to confirm spikes and broadband content match in timing and magnitude trends.
