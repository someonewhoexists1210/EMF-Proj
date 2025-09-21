# 2025-7-27 Sunday
## Work Done
- Started the project (Yay!)
- Setup project structure and layed out project roadmap
- Researched existing solutions
- Wrote the gap summary and README

## Next Steps
- Finalize faults and appliances to classify first
- Finalize the circuit to use for collection

#### Time Spent: ~2.5h
---

# 2025-7-29 Tuesday
## Work Done
- Researched about the hidden faults for early detection
- Decided the faults and how to emulate them

## Next Steps
- Design the circuit
- Finalize safety protocols

#### Time Spent: ~3h
---

# 2025-7-30 Wednesday
## Work Done
- Wrote up the safety procedures
- Made the circuit schematic for the non-inverting op-amp, added bias for AC (no negative values)

## Next Steps
- Get safety protocol signed by teacher
- Get permission for lab access
- Finish the rest of the circuit

#### Time Spent: ~2.5h
---

# 2025-7-31 Thursday
## Work Done
- Researched frequencies needed to target for EMF detection of faults
- Separated Harmonic Injections & Transient Surges as I thought they should be separate due to differing frequencies. Originally kept them together due to similar methods of detection and effects.
- Updated the op-amp circuit so that high pass and low pass are done separately, and U1B is used for buffering of voltage. Changed from LM358 to LM4562
- Added circuit image for today [2025-07-31](../hardware/schematics/2025-07-31__Improved-Op-Amp.png)
(Totally forgot yesterday)


## Next Steps
- Get safety protocol signed by teacher
- Get permission for lab access
- Finish the rest of the circuit

#### Time Spent: ~2.5h
---

# 2025-08-02 Saturday

## Work Done
- Wasn't able to much, but finalized the new roadmap for this project with some changes
- Added noise cancellation ideas and fault forecasting ideas to the project
- Decided on using 2 different coils for ranges 30 Hz-10 kHz and 10 kHz-150kHz due to the limited frequency ranges of these coils.

## Learnings / Issues
- Spent too much time worrying about novelty rather than making hardware progress.
- Need to keep moving forward on parts procurement and coil winding instead of overthinking.

## Next Steps
- Finish the coil design and adc choice decisions
- Sketch reference‐coil layout for noise cancellation and start working on the firmware for ADC logging of three channels (Coil 1, Coil 2, and Reference coil).
- And get the teacher permission omg (main issue is I can't decide on the teacher to guide me).

#### Time Spent: 3h

# 2025-08-03 Sunday

## Work Done
- Still was under the weather, but decided more on the future of this project.
- Decided on the noise cancellation technique. Removed reference coil as it is easier + better to use the same coils to detect before faults, and during faults. (Keep the coil as a control would be better)

## Learnings / Issues
- Main issue is that there is very less time until IRIS submissions, but I have more ideas.

## Next Steps
- Talk to my teacher about coil design and choice tommorrow 
- Make the firmware for the data collection
- After discussion, order all parts

#### Time Spent: 1h

# 2025-08-04 Monday

## Work Done
- Researched ADCs, found and added it to the circuit

## Next Steps
- Talk to my teacher about coil design and choice next week (he is absent for the week)

(I forgot to update yesterday, which is why the commit is 1 day late)

#### Time Spent: 1.5h

# 2025-08-05 Tuesday

## Work Done
- Found a better ADC at a lower price, changed circuit
- Finished circuitry (Only coil left. Will do that next)
- Added BOM

## Next Steps
- Write up the firmware, so no time is wasted 

#### Time Spent: 1.5h

# 2025-08-06 to 07 Wednesday + Thursday

## Issues
- When starting the firmware, realized I needed double sampling rate than max frequency of AC signal
- The ADC I was using (ADC121C021CIMM) only has ~190 ksps sampling rate, but i need at least 150 kHz x 2 = 300 ksps of usable sampling rate.

## Work Done
- Upgraded ADC to ADS8028, which is also 12 bit but has 1 msps of sampling rate. 
- Changed circuit to use ADS8028 instead of ADC121C021CIMM
- Also decided to use ADS8028 for both coils, to 1. Make sure ADC quality doesnt affect ML, and 2. ADS8028 will offer better resolution than ESP's.
- Started firmware

## Next Steps
- Finish entire firmware

#### Time Spent: 2h + 3h

# 2025-08-08 Friday

## Work Done
- Started sampling firmware

## Next Steps
- Write up data transfer code

#### Time Spent: 45m

# 2025-08-11 Monday

## Issues
- Firmware may not be optimized enough
- Can't use HTTP, will have to use WebSocket

## Work Done
- Wrote up the entire firmware, with sampling and transfer.

## Next Steps
- Need to finish the control panel part of the firmware

#### Time Spent: 2h


# 2025-08-12 Tuesday

## Issues
- Ran into a practical problem of the ADC not being able to process both signals simultaneously
- Problem of websockets slowing down signal sampling speed

## Work Done
- Discussed solutions for above issues
- Decided on using 2 ADCs
- Decided on using a SD card to first write high freq signals to SD card, then stream to device.

## Next Steps
- Figure out firmware
- Order parts

#### Time Spent: 30m

# 2025-08-13 Wednesday

## Issues
- There was a voltage discrepancy with the 5v and 3.3v esp32
- LM4562 couldn't support 3.3v single supply
- Not enough SPI lines for separate SD SPI and ADC SPIs

## Work Done
- Changed every component to fit 3.3v, include changing the op amp to TLV9061
- Added ADC to circuit
- Added MicroSD card slot to circuit
- Used ESP32's SD_MMC for the MicroSD connections and moved all ADC SPI lines to different pins

## Next Steps
- Complete the firmware planning for this
- Order parts

#### Time Spent: 4h

# 2025-08-14 Thursday

## Issues
- Couldn't find the parts with the specs for the capacitors I needed

## Work Done
- Ordered all of the parts, will arrive in a few days
- Didn't order capacitors yet, will check if school has them first
- Changed the REF3333 module as it was too expensive, replaced with TL431D (Only 1 needed)

## Next Steps
- Complete the firmware
- Build circuit once parts arrive

#### Time Spent: 2.5h

# 2025-08-16 Saturday

## Work Done
- Found capacitors online yesterday, so ordered them as well
- Wrote up the first version of the firmware

## Next Steps
- Wait for parts to arrive (Expected in around a week)
- Build circuit once parts arrive
- Test the firmware
- Make and order the coil parts

#### Time Spent: 4.5h


# 2025-08-17 Sunday

## Work Done
- Worked on the sending part of the firmware and stop

## Next Steps
- Continue with the firmware and the python server
- Make the reading part, which converts data into csv

#### Time Spent: 3h

# 2025-08-18 - 2025-08-20 Monday-Wednesday

## Work Done
- Parts have arrived
- Practiced soldering small components to prepare for assembling the EMF detection circui
- Started planning setup on perfboard

## Next Steps
- Make the full circuit

#### Time Spent: 3h

# 2025-08-21 Thursday

## Work Done
- Worked on the buffer part for bias.

## Issues
- Forgot to order tools and supplies like copper wires

## Next Steps
- Continue with this.

#### Time Spent: 3h

# 2025-08-22 - 2025-08-24 Friday-Sunday

## Work Done
- Circuitry parts arrived on Sunday
- Checked circuit through SPICE simulations

## Issues
- SPICE simulations revealed an error with connecting both signal chains to 1 bias buffer due to mixing of AC signals

## Next Steps
- Assemble the circuit

#### Time Spent: 3h + 5h

# 2025-09-21 Sunday

## Work Done
- Finalized perfboard partitioning into 3–4 boards: A (low-band + MCP3201), B (high-band), C (ADS8028 + VPP buffer + AGND↔DGND star), D (ESP32 + microSD).
- Locked decoupling rules: 0.1 µF pin-to-pin (V+→that IC’s GND pin), bulk 4.7–10 µF to same nodes.
- ADC input interface standardized: 50 Ω at the ADC pin, 100–330 pF from the pin-side to the ADC’s own GND pin.
- VPP delivery plan: VPP|GND Dupont; at destination VPP→10 Ω→(10 µF || 0.1 µF) to op-amp GND pin node.
- Wiring targets for shortlist: decoupler legs ≤10 mm; ADC RC legs ≤10 mm; SPI ≤15–20 cm with 33–68 Ω series at ESP32 if needed.
- Made changes to the firmware

## Issues
- None blocked; soldering deferred by planning and parts handling. I feel like this was too much of a deferrence, so will try to cover up.

## Next Steps (2025-09-15)
- Solder Boards A/B/C/D as per plan; capture photos and mid-rail measurements.
- SPI smoke tests with MCP3201 and ADS8028; dump CSV to SD.

#### Time Spent: 15-20h
