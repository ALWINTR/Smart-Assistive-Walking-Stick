# Smart Ultrasonic Assistive Cane with Multi-Zone Haptic Feedback

[![Platform: Arduino Nano](https://img.shields.io/badge/Platform-Arduino_Nano-00979D?style=flat-square&logo=arduino&logoColor=white)](https://github.com/ALWINTR/Smart-Assistive-Walking-Stick)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue?style=flat-square)](LICENSE)

Assistive obstacle-warning cane for visually impaired navigation built on **Arduino Nano / Uno**. Applies a 5-sample moving-average filter over `60 ms` **HC-SR04** ultrasonic scans and drives **non-blocking multi-zone PWM haptic pulsation** across both MOSFET-boosted motors and coin vibration actuators.

## Proximity Feedback Zones

| Distance Range | Alert Zone | Feedback Pattern |
| :--- | :--- | :--- |
| `> 120 cm` | Safe | Motor OFF |
| `70 – 120 cm` | Caution | Slow pulse (`400 ms ON / 400 ms OFF`) |
| `30 – 70 cm` | Warning | Fast pulse (`150 ms ON / 150 ms OFF`) |
| `< 30 cm` | Critical | Continuous vibration (`PWM Pin D3` + optional buzzer `D5`) |
