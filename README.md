# BPSU – Battery Power Supply Unit (UPS)

**Project status.** The rev1 hardware design and manufacturing files are published. Firmware development is in progress. [Rev1 release](https://github.com/Coestaris/hw-bpsu/releases/tag/rev1)

> **AI use.** The authors use AI for additional validation, component research, testbench setup and simulation, intermediate design reviews, release setup, and assistance with KiCad and 3D model edits. The authors developed the original designs and schematics manually, and other people reviewed them. The authors make the technical and visual decisions and take responsibility for them.

BPSU supplies a single-board computer and its peripherals from USB-C Power Delivery (up to 60 W) and a 5S Li-ion battery. It provides fixed 12 V and 5 V outputs plus a selectable 5 V or 9 V output. Separate mounting-hole patterns accommodate the Raspberry Pi 3 Model B and compatible later models, and the Banana Pi M1 Plus. The board has a 40-pin host connector.

![BPSU rev1 assembly, perspective view](https://github.com/Coestaris/hw-bpsu/releases/download/rev1/bpsu-3d-corner.png)

## Goals and architecture

The TPS25730 negotiates USB-C PD. The BQ25730 charger and external MOSFETs manage the battery and system power path. Buck regulators supply the three rails, and eFuses and INA226 monitors provide output protection, switching, and measurement.

An STM32C051 manages the power path and outputs, reads the board sensors, and provides an I²C interface for the host.

```mermaid
flowchart LR
  USB[USB-C PD] --> PD[TPS25730 PD sink]
  PD --> Charger[BQ25730 charger and power path]
  Battery[5S battery] <--> Charger
  Charger --> Bucks[Buck regulators]
  Bucks --> Outputs[eFuses and INA226 monitors]
  Outputs --> Loads[12 V, 5 V, and selectable 5/9 V outputs]
  MCU[STM32C051] --> Charger
  MCU <--> Outputs
  MCU --> Sensors[Temperature and humidity sensing]
```

## Project files

| Area | Contents |
| --- | --- |
| [Hardware](hardware/) | Rev1 board overview, [KiCad project](hardware/rev1/bpsu.kicad_pro), renders, and manufacturing downloads |
| [Firmware](software/fw/) | Standalone bench image, startup sequencing, and board diagnostics |
| [Mechanical](mechanical/) | Assembly CAD and [5S3P battery pack model](mechanical/battery_5s3p/) |
