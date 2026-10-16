# SDSU2627-Project30-TLUAS
SDSU 2026-2027 Project 30 Tube-Launched Unmanned Aircraft System Firmware
# Tube-Launched Glider

This repository contains the embedded software, flight-controller
configuration, hardware documentation, and system tests for the
tube-launched deployable-wing glider.

## Subsystems

- `pixhawk/`: ArduPlane parameters, missions, scripts, and analysis tools
- `avionics-stm32/`: Aircraft power and avionics interface board
- `launcher-stm32/`: Launcher safety and trigger controller
- `shared/`: Communication protocols and shared definitions
- `docs/`: Requirements, architecture, interfaces, and test procedures
- `system-tests/`: Integration tests and results

## Target Hardware

- Holybro Pixhawk 6C running ArduPlane
- STM32-based aircraft avionics board
- STM32G0B1-based launcher controller

## Safety

The launcher valve and aircraft propulsion system must default to their
disabled states during reset, loss of power, communication loss, or an
invalid safety condition.