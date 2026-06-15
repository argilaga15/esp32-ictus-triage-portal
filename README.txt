Short explanation:
- **100% Offline Access Point:** Broadcasts its own localized Wi-Fi network (`EMS_Ictus_Triage`). Anyone connecting on a smartphone or tablet is automatically routed to the diagnostic application via a Captive Portal.
- **Zero Dependencies:** Built using native, self-contained HTML/CSS/JavaScript strings. No external asset loading, internet connectivity, or app store downloads required.
- **Validated Clinical Scales:** Embedded protocols featuring the **Cincinnati Prehospital Stroke Scale (CPSS)** and elements of the **RACE Scale** to predict Large Vessel Occlusion (LVO).
- **Stroke Mimic Filtering:** Built-in safeguards evaluating severe hypoglycemia guidelines ($<60 \text{ mg/dL}$) to filter out false alerts before dispatching a hospital Stroke Code.
- **Physical Hardware Feedback:** Leverages the ESP32-C3’s onboard WS2812B RGB NeoPixel to act as a physical status beacon inside the ambulance:
  - 🟢 **Soft Green:** System ready / Standby / Low clinical risk.
  - 🟡 **Amber:** Mimic Warning (e.g., Critical Hypoglycemia detected).
  - 🔴 **Bright Crimson:** Critical Stroke Alert (High probability of LVO — routing bypass recommended).
<<<<<<< HEAD
This project serves as a base for the developement and production of a ML-based ictus detection methodology.
=======

Long explanation:

complete production-ready code for an offline Prehospital Ictus (Stroke) Triage Server.
>>>>>>> ce1fa1fdeae968bc048f785d8f483491f7befdc1

Long explanation:

# ESP32-C3 Prehospital Ictus Triage Portal

This repository contains the standalone firmware for the primary clinical screening node of the **Ictus Prehospital Triage Architecture**. It deploys a localized, captive-portal Web UI designed for emergency medical services (EMS) personnel to evaluate stroke severity and rule out stroke mimics in field environments.

---

## Overview

The node deploys an isolated Wi-Fi Access Point and Captive DNS Portal. First responders connect to the network to access a low-latency web dashboard optimized for mobile screens. The script applies clinical decision-making logic on-chip to categorize the patient's immediate risk profile based on international stroke scales.

### Evaluated Scales & Logic
1. **Exclusions (Stroke Mimic Check):** Evaluates blood glucose levels ($< 60\text{ mg/dL}$) to instantly flag hypoglycemia, which frequently mimics stroke symptoms.
2. **Cincinnati Prehospital Stroke Scale (CPSS):** Evaluates Facial Droop, Arm Drift, and Abnormal Speech.
3. **Rapid Arterial Occlusion Evaluation (RACE Context):** Screen for cortical advanced markers including Gaze Deviation and Motor Leg Paresis.

### Decision Logic Hierarchy
* **`MIMIC`:** Triggered if glucose levels drop below $60\text{ mg/dL}$ (unless flagged as unavailable).
* **`CRITICAL` (Stroke Code Activated):** High probability of Large Vessel Occlusion (LVO). Triggered if $\text{CPSS Score} \ge 2$, or if a combination of at least $1$ CPSS symptom and $1$ Advanced RACE marker is detected. 
* **`NORMAL`:** Standard baseline protocols apply.

---

## Hardware Requirements

* **Microcontroller:** ESP32-C3-Zero (or standard ESP32 development board).
* **Visual Status Indicator:** 1x WS2812B NeoPixel RGB LED linked to **GPIO 10**.
    * **Green:** System Idle / Low Risk Outcome.
    * **Orange:** Stroke Mimic (Hypoglycemia Warning).
    * **Red:** STROKE CODE ACTIVATED.

---

## Wireless Networking & Captive UI

* **SSID Broadcasted:** `EMS_Ictus_Triage`
* **Captive Portal:** The integrated DNSServer captures all outbound domain calls (`*`) and automatically redirects the browser to the internal triage dashboard landing page.
* **API Routing:** Form payloads are parsed asynchronously over a local POST endpoint (`/evaluate`) to allow real-time response generation without needing page reloads.

---

## API Endpoint Reference

### Submit Triage Data
Processes the raw inputs submitted from the field triage panel.

* **URL:** `/evaluate`
* **Method:** `POST`
* **Content-Type:** `application/x-www-form-urlencoded`

#### Parameters
* `glucose` *(int)*: Blood sugar level in mg/dL.
* `no_glucose` *(string/bool)*: Set to `"true"` if data is absent or skipped.
* `cpss_face` *(int)*: `0` (Normal) or `1` (Abnormal).
* `cpss_arm` *(int)*: `0` (Normal) or `1` (Abnormal).
* `cpss_speech` *(int)*: `0` (Normal) or `1` (Abnormal).
* `race_gaze` *(int)*: `0` (Absent) or `1` (Present).
* `race_leg` *(int)*: `0` (Normal) or `1` (Severe).

#### Response Example
```json
{
  "status": "CRITICAL"
}


🔧 Installation & Flashing Instructions
Open the .ino sketch inside the Arduino IDE or VS Code (PlatformIO).

Install the Adafruit NeoPixel library dependency via your library manager.

Select your target hardware board from the configuration list (ESP32C3 Dev Module or equivalent).

Compile and flash the code to the target device.

Search for the Wi-Fi network named EMS_Ictus_Triage on your device to immediately pull up the interactive diagnostic dashboard.