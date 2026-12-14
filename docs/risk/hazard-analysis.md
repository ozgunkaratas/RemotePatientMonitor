# Hazard analysis — phases 0 to 3

Status: first review, 2026-12-14 (phase 0 gate). Light ISO 14971 style.
This is a learning system (SYS-002); harms are rated as if it were a real bedside monitor,
because that is what the exercise is for.

Scope: Mega simulator and bedside panel, Mega-Pi link, gateway analysis and alarm engine
(phases 0 to 3). The central station (phase 4), closed-loop control (phase 6) and body-worn
sensors (phase 7) get their own review before they start.

## Rating scales

| Severity (S) | Meaning |
|---|---|
| 1 | Negligible: inconvenience, no effect on care |
| 2 | Serious: delayed or wrong reaction by staff |
| 3 | Critical: patient deterioration goes unnoticed, or injury |

| Probability (P) | Meaning |
|---|---|
| 1 | Unlikely: needs several independent faults |
| 2 | Possible: one fault or a plausible misuse |
| 3 | Likely: expected in normal use without a mitigation |

Risk = S × P. **1–3 acceptable, 4 reduce as far as practicable, 6–9 not acceptable.**
"Before" is the risk without the mitigation, "after" is the residual risk.

## Hazards

| ID | Hazard | Cause | Harm | S | P before | Risk before | Mitigation (requirements) | P after | Risk after | Verification |
|---|---|---|---|---|---|---|---|---|---|---|
| H-01 | Alarm not raised | Frames lost or link dropped; gateway overloaded | Deterioration unnoticed | 3 | 3 | 9 | Gap counting (SYS-021); link-loss technical alarm after 1 s (SYS-022); two-way heartbeats (SYS-025); link LED on the panel (SYS-026); 500 ms alarm latency budget (SYS-034) | 1 | 3 | Fault injection: unplug link, drop frames, `stress-ng` load |
| H-02 | Stale data shown as live | Mega restarted unnoticed; old values kept on screen | Wrong picture of the patient | 3 | 2 | 6 | Restart detection by boot ID or uptime (SYS-014); data valid only after a fresh heartbeat (SYS-023); link-loss alarm (SYS-022) | 1 | 3 | Reset the Mega during a run; check values are blanked until valid |
| H-03 | Corrupted value shown as valid | Bit errors on the serial link; parser bug | Wrong reaction to a false value | 3 | 2 | 6 | CRC-16, COBS, length and version checks, errors counted (SYS-020) | 1 | 3 | CRC and COBS unit tests; fuzzing the parser; error-injection test |
| H-04 | Wrong heart rate | Motion artifacts, noise, lead off | False alarm, or a real event missed | 3 | 3 | 9 | ±2 bpm accuracy target (SYS-030); poor signal marked invalid with a technical alarm (SYS-035) | 2 | 6 | Artifact and lead-off scenarios (SYS-012) with expected outputs |
| H-05 | Alarm fatigue | Too many false or minor alarms | Staff ignore or silence real alarms | 2 | 3 | 6 | One state machine per condition with delays (SYS-031, SYS-032); invalid data does not alarm on values (SYS-035); tunable settings (SYS-036) | 2 | 4 | Count alarms per hour over the scenario set; review after tuning |
| H-06 | Alarm silenced and forgotten | Acknowledge pressed, condition continues | Deterioration unnoticed | 3 | 2 | 6 | Acknowledge pauses audio only; alarm stays visible; audio returns after 2 min (SYS-033) | 1 | 3 | Integration test of the audio-pause timer |
| H-07 | Output used for real decisions | Project shown or reused outside its purpose | Wrong clinical decision | 3 | 1 | 3 | Learning-system notice at start-up (SYS-002); this file and the README state it | 1 | 3 | Inspection |
| H-08 | Electric shock | A body-worn sensor connected to mains-powered equipment | Injury | 3 | 2 | 6 | Body sensors battery-powered and wireless only (SYS-001); design review every phase | 1 | 3 | Design review checklist |
| H-09 | Wrong alarm settings | Typo or out-of-range value in the alarm configuration | Alarms too late, or never | 3 | 2 | 6 | Configuration checked against allowed ranges at start; invalid or missing means safe defaults plus a technical alarm (SYS-037) | 1 | 3 | Unit tests with invalid configurations |
| H-10 | Mega firmware hangs | Software fault, stack overflow | No data, panel frozen | 3 | 2 | 6 | Link-loss alarm on the gateway (SYS-022); the AVR hardware watchdog restarts the Mega after a hang (SYS-015) | 1 | 3 | Fault injection: endless loop in a test build |

## Open actions

| Action | Closes | Owner | Due |
|---|---|---|---|
| ~~Decide on SYS-037 (validate alarm configuration at start)~~ Accepted 2026-12-14 | H-09 | — | Done |
| ~~Decide on SYS-015 (AVR hardware watchdog)~~ Accepted 2026-12-14; implement in phase 1 | H-10 | — | Done |
| Reduce H-04 below 6: a second, independent beat source (for example the pleth pulse) to cross-check heart rate | H-04 | — | Phase 2 |

## Summary

Before mitigation: 2 hazards at 9, 7 at 6, 1 at 3. After the mitigations in requirements v1
(including SYS-015 and SYS-037, accepted 2026-12-14): 8 hazards at 3 (acceptable), H-05 at 4
(reduce as far as practicable) and H-04 at 6 (not yet acceptable). H-04 needs the second
beat source before phase 2.
