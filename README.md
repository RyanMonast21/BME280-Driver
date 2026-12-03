# BME280 Bare-Metal Driver

A bare-metal C/C++ driver for the **BME280 environmental sensor**, developed for the **Raspberry Pi Pico 2 (RP2350)** microcontroller using I2C communication.

This project focuses on low-level hardware interaction, register-level communication, and interfacing an external environmental sensor without relying on a dedicated BME280 driver library.

## Project Overview

The purpose of this project was to develop a driver that allows the Raspberry Pi Pico 2 to communicate directly with the BME280 environmental sensor.

The driver handles sensor initialization, register configuration, I2C communication, and the retrieval and conversion of raw sensor measurements.

This project provided hands-on experience with embedded C/C++ development, hardware datasheets, and low-level peripheral communication.

## Hardware

- **Microcontroller:** Raspberry Pi Pico 2 (RP2350)
- **Sensor:** Bosch BME280 Environmental Sensor
- **Communication Protocol:** I2C

## Features

- Register-level I2C communication
- BME280 sensor initialization and configuration
- Direct register read/write operations
- Retrieval of raw environmental measurements
- Conversion of raw sensor data into usable measurements
- Hardware datasheet interpretation and implementation

## Repository Structure

```text
BME280-Driver/
│
├── BME280_Driver.c       # Driver implementation
├── BME280_Driver.h       # Driver declarations
├── main.c                # Application entry point
├── CMakeLists.txt        # Build configuration
├── pico_sdk_import.cmake # Pico SDK integration
└── README.md
```

## Technologies & Tools

- C / C++
- Raspberry Pi Pico SDK
- I2C Communication
- CMake
- Visual Studio Code
- Embedded Systems Development

## Learning Outcomes

Through this project, I developed a better understanding of:

- How microcontrollers communicate with external hardware using I2C.
- How to interpret sensor datasheets and implement register configurations.
- How to structure and develop a reusable hardware driver.
- How raw sensor measurements are retrieved and converted into meaningful environmental data.
- How software interacts directly with hardware at the register level.

## Future Improvements

- Expand driver functionality and error handling.
- Implement additional sensor configuration options.
- Improve measurement handling and data validation.
- Interface additional sensors using the same low-level driver development approach.

---

**Project Status:** Initial implementation completed.

**Author:** Ryan Monast
