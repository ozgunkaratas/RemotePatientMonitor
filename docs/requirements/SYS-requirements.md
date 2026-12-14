# System requirements — v1

Status: reviewed 2026-12-14 (phase 0 gate). Values marked *(tune)* are first guesses to be tuned with the simulator.
IDs never change once assigned; removed requirements are marked *withdrawn*, not deleted.

Each test names the requirement IDs it verifies (see `docs/traceability.md`, generated later).

## Safety and scope

| ID | Requirement | Verified by |
|---|---|---|
| SYS-001 | No sensor attached to a person shall be electrically connected to mains-powered equipment; body-worn sensors run on battery and transmit wirelessly. | Design review each phase |
| SYS-002 | The system is a learning system; its outputs shall not be used for clinical decisions. The central station shall show this notice at start-up. | Inspection |

## Data acquisition (Mega)

| ID | Requirement | Verified by |
|---|---|---|
| SYS-010 | The Mega shall sample each simulated waveform at 250 Hz with a sampling period jitter below 50 µs. | Logic analyzer (phase 5) |
| SYS-011 | Every frame from the Mega shall carry a 16-bit sequence number, incremented per frame and wrapping from 65535 to 0, and the Mega's microsecond timestamp of the first sample in the frame. | Unit test, protocol |
| SYS-012 | The simulator shall provide selectable scenarios: normal, tachycardia, bradycardia, asystole, desaturation, lead off, sensor dropout. | Integration test |
| SYS-013 | The Mega shall send a HEARTBEAT at 10 Hz. | Integration test |
| SYS-014 | Every HEARTBEAT shall carry a boot ID chosen at random at power-up. The gateway shall detect a Mega restart only from a changed boot ID or a decreasing uptime, never from a sequence number returning to 0. | Unit test, fault injection |
| SYS-015 | The Mega shall run the AVR hardware watchdog with a timeout of 250 ms *(tune)*, reset only from the main loop, so that a firmware hang restarts the Mega. At start-up the firmware shall clear the watchdog reset flag and report the restart cause in its first HEARTBEAT. | Fault injection: endless loop in a test build |

## Communication

| ID | Requirement | Verified by |
|---|---|---|
| SYS-020 | Mega-Pi frames shall be COBS-framed with a CRC-16/CCITT-FALSE. Frames with a bad CRC, invalid COBS encoding, wrong length or unknown version shall be dropped and counted per error type. | Unit test, fault injection |
| SYS-021 | The gateway shall detect lost frames from sequence gaps, using modulo-65536 arithmetic so that the wrap from 65535 to 0 is not a gap, and count them. | Unit test |
| SYS-022 | Loss of the Mega heartbeat for more than 1 s shall raise a medium-priority technical alarm. *(tune)* | Fault injection |
| SYS-023 | The gateway shall treat data as valid only after the first HEARTBEAT following a port open (the Mega resets on open) and after every restart detected per SYS-014. | Integration test |
| SYS-024 | The Pi-desktop link shall use TLS with mutual authentication from phase 8. | Security test |
| SYS-025 | The gateway shall send a HEARTBEAT to the Mega at 10 Hz. The Mega uses it to supervise the link and for the valve watchdog (SYS-040). | Integration test |
| SYS-026 | The bedside panel's green LED shall be on only while gateway heartbeats arrive, and go off within 1 s of the last one. *(tune)* | Integration test |

## Analysis and alarms (Pi)

| ID | Requirement | Verified by |
|---|---|---|
| SYS-030 | Heart rate derived from the ECG shall be within ±2 bpm of the simulator ground truth in all non-artifact scenarios. | Integration test |
| SYS-031 | Each alarm condition shall be handled by its own state machine: Normal, Pending, Active, Acknowledged. | Unit test |
| SYS-032 | Asystole (no beat for 4 s) shall raise a latching high-priority alarm. *(tune)* | Integration test |
| SYS-033 | Acknowledge shall silence audio only, for an audio-pause period of 2 min *(tune)*; the alarm shall stay visible while its condition is true, and audio shall resume if the condition is still true when the pause ends. | Integration test |
| SYS-034 | From the end of the alarm condition delay, an alarm shall be shown on the desktop and on the bedside panel within 500 ms. | Logic analyzer (phase 5) |
| SYS-035 | Poor signal quality or a sensor off for 10 s *(tune)* shall raise a low-priority technical alarm, and the affected values (for example HR, SpO2) shall be marked invalid instead of shown as numbers. | Integration test |
| SYS-036 | Alarm thresholds, delays and priorities shall be configurable without rebuilding the gateway. | Inspection, integration test |
| SYS-037 | The gateway shall check the alarm configuration against allowed ranges at start. A missing or invalid configuration shall make it use built-in safe defaults and raise a medium-priority technical alarm. | Unit tests with invalid configurations |

## Closed-loop control (phase 6)

| ID | Requirement | Verified by |
|---|---|---|
| SYS-040 | If the Mega receives no Pi heartbeat within the watchdog timeout (value set in phase 6), it shall drive the valve to its safe default position on its own. | HIL fault injection |
| SYS-041 | The controller output shall be limited in step size and range before it is sent to the valve. | Unit test |
| SYS-042 | A manual override button on the bedside panel shall take precedence over the controller. | HIL test |
| SYS-043 | Every switch to the safe state shall be shown on the bedside panel and reported to the gateway as an event when the link is available again. | HIL fault injection |

## Change log

| Version | Date | Changes |
|---|---|---|
| v1 | 2026-12-14 | Phase 0 review. SYS-011 states the 16-bit sequence wrap. New: SYS-014 (boot ID for restart detection), SYS-025 (gateway heartbeat to the Mega), SYS-026 (link LED), SYS-035 (invalid values on poor signal), SYS-036 (configurable alarm settings), SYS-043 (safe-state reporting); from the hazard review, SYS-015 (hardware watchdog) and SYS-037 (alarm configuration checked at start). Sharpened: SYS-020 (error types counted), SYS-021 (modulo arithmetic), SYS-023 (valid data after a restart), SYS-033 (audio pause). |
| v0 | 2026-11-19 | First draft. |
