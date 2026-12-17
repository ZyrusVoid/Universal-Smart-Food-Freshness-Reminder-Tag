
# Universal Smart Food Freshness Reminder Tag

> Track food freshness easily — save health, save waste.

## About the Project

The Universal Smart Food Freshness Reminder Tag is an Arduino-based food storage reminder device developed as part of our Human Computer Interaction (HCI) mini group project at the University of Vavuniya.

The device helps users keep track of food storage duration through a digital countdown display, LED indicators and audible alerts. It is designed as a reusable, attachable device for different food containers.

## Problem Statement

People often forget how long food has been stored, which can lead to unnecessary food waste and potential health risks.

Our project aims to address this problem by providing a simple, affordable and user-friendly food storage reminder system.

## Project Objectives

- Reduce unnecessary food waste.
- Help users monitor food storage duration.
- Provide clear visual and audible reminders.
- Develop a simple and reusable electronic device.
- Apply Human Computer Interaction principles to solve a real-world problem.

## Features

- Adjustable food storage duration from 1 to 99 days.
- Customisable warning period.
- OLED countdown display.
- Yellow LED warning indicator.
- Red and yellow LED flashing alerts when the timer expires.
- Audible buzzer notifications.
- Real-Time Clock (RTC) based time tracking.
- EEPROM storage for retaining timer settings.
- Automatic display blanking after inactivity.
- Long-press reset functionality.
- Welcome screen and loading animation.
- Simple three-button user interface.

## Technologies Used

- Arduino Nano
- Embedded C/C++
- Arduino IDE
- DS3231 Real-Time Clock
- SSD1306 OLED Display
- EEPROM
- I2C Communication
- Human Computer Interaction
- Design Thinking

## Hardware Components

| Component | Purpose |
|---|---|
| Arduino Nano | Main microcontroller |
| DS3231 RTC | Time tracking |
| SSD1306 OLED 128×64 | Display countdown and status |
| Yellow LED | Warning indicator |
| Red LED | Expiration alert |
| Buzzer | Audible notifications |
| Push Buttons | User input and configuration |
| Battery Pack | Portable power supply |
| Breadboard | Circuit prototyping |
| Jumper Wires | Circuit connections |
| Resistors | LED current limiting |
| Plastic Clip Casing | Attachable device enclosure |

## Pin Configuration

| Component | Arduino Nano Pin |
|---|---|
| RTC SDA | A4 |
| RTC SCL | A5 |
| OLED SDA | D2 |
| OLED SCL | D3 |
| Plus Button | D4 |
| Minus Button | D5 |
| SET Button | D6 |
| Red LED | D8 |
| Buzzer | D9 |
| Yellow LED | D10 |

## How It Works

1. Power on the device.
2. Set the food storage duration using the + and − buttons.
3. Press SET to confirm the storage duration.
4. Select the warning period.
5. Press SET again to start the countdown.
6. Monitor the remaining days on the OLED display.
7. The yellow LED turns on when the warning period begins.
8. Both LEDs flash and the buzzer provides periodic alerts when the timer expires.
9. Hold the SET button for three seconds to reset the device.

## System Status

| Status | LED Indicator | Description |
|---|---|---|
| Normal | Both LEDs OFF | Countdown is running normally |
| Warning | Yellow LED ON | Selected warning period has started |
| Expired | Red and yellow LEDs flashing | Configured storage duration has ended |

## Demonstration Mode

The current Arduino firmware uses an accelerated timer for project demonstrations.

- 1 real minute represents 1 storage day.
- Expiration buzzer alerts repeat at approximately 30-second intervals.

The timing values must be updated before using the device as a real-time daily reminder.

## Design Thinking Process

### 1. Empathise

We conducted user interviews, field observations and contextual inquiries to understand how people manage stored food.

### 2. Define

We identified that users often forget food storage dates and need a simple way to receive timely reminders.

### 3. Ideate

We considered several solutions:

- Smart food container with built-in sensors.
- Mobile application reminder system.
- Attachable electronic food expiry timer.

We selected the attachable timer because of its simplicity, affordability and practicality.

### 4. Prototype

We developed an interactive prototype using Arduino Nano, an RTC module, an OLED display, LEDs, buttons and a buzzer.

### 5. Test

According to our project testing, the prototype was evaluated with three users in a home kitchen setting.

User feedback helped us improve:

- Button labels and usability.
- Visual warning indicators.
- Expiration status messages.
- Overall user interaction.

## Target Users

- University and hostel students
- Office workers
- Families
- Boarding house residents
- Travellers and campers
- Elderly users

## Required Arduino Libraries

- Wire
- U8g2
- RTClib
- EEPROM

## Installation and Setup

1. Clone or download this repository.
2. Install Arduino IDE.
3. Install the U8g2 and RTClib libraries using Library Manager.
4. Connect the hardware components according to the pin configuration.
5. Open Demo_UnderChange_V3.ino in Arduino IDE.
6. Select Arduino Nano as the board.
7. Select the appropriate processor and COM port.
8. Verify and upload the code.
9. Power on the device and configure the countdown.

## Repository Structure

```text
Universal-Smart-Food-Freshness-Reminder-Tag/
│
├── Demo_UnderChange_V3.ino
├── HCI_Mini_Project_Final01.pdf
├── HCI_Mini_Project_Final01.pptx
└── README.md
```

## My Contribution

As the User Researcher of the project team, I contributed to understanding user requirements, identifying food storage problems, gathering user feedback and evaluating the usability of the proposed solution.

I also contributed to the final presentation and project demonstration.

## Academic Information

- University: University of Vavuniya
- Faculty: Faculty of Technological Studies
- Module: Human Computer Interaction
- Module Code: TICT 2153 (T)
- Project Type: Mini Group Project
- Group Number: 02
- Academic Year: 2026

## Future Improvements

- Real-time daily countdown mode.
- Temperature and humidity monitoring.
- Mobile application integration.
- Bluetooth connectivity.
- Rechargeable battery system.
- Improved power management.
- Compact and water-resistant enclosure.
- Support for multiple food storage reminders.

## Limitations

This project is an educational prototype that tracks user-defined storage duration. It does not directly detect food spoilage, bacteria or actual food freshness.

The device should not be used as a replacement for proper food storage guidelines or food safety checks.

## Contributor

**Chanul Neththaru**

ICT Undergraduate  
University of Vavuniya  
Role: User Researcher

GitHub: https://github.com/ZyrusVoid

Developed as a university academic group project to demonstrate user-centred design, embedded systems and practical problem-solving.
