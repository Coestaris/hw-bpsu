# BPSU — battery-backed power supply

Work in progress. BPSU combines USB-C Power Delivery input, a five-series-cell battery, and regulated outputs for a Banana Pi M1 Plus and peripheral loads. It is also intended to support standalone 12 V UPS use.

> **AI use.** The authors use AI for additional validation, component research, testbench setup and simulation, intermediate design reviews, release setup, and assistance with KiCad and 3D model edits. The authors developed the original designs and schematics manually, and other people reviewed them. The authors make the technical and visual decisions and take responsibility for them.

## Goals and architecture

The power path accepts USB-C PD through a TPS25730 controller and uses a BQ25730 charger with external MOSFETs to manage the battery and system supply. Buck regulators generate the downstream rails. Protected load switches and INA226 monitors provide controllable, measurable outputs for the computer and attached equipment.

An STM32C051 manages the board, with I2C interfacing and environmental sensing. The design separates the PD sink, charger/power path, converters, protected outputs, MCU, and mechanical interfaces into schematic sheets.

```mermaid
flowchart LR
  USB[USB-C PD] --> PD[TPS25730 PD sink]
  PD --> Charger[BQ25730 charger and power path]
  Battery[5S battery] <--> Charger
  Charger --> Rails[12 V, 5 V, and 5/9 V outputs]
  Rails --> Loads[Protected computer and peripheral outputs]
  MCU[STM32C051] --> Charger
  MCU --> Monitoring[Current and environmental monitoring]
```

## Hardware projects

| Board | Purpose | Design | Simulation |
| --- | --- | --- | --- |
| rev1 | Battery-backed supply and load control | [KiCad project](hardware/rev1/bpsu.kicad_pro) | — |

### rev1 - battery-backed supply and load control

Rev1 integrates the USB-C PD input, battery power path, regulators, and protected outputs. The controller is designed to sequence loads and shed nonessential outputs during a source interruption.

The [firmware](software/fw/) covers autonomous startup and board diagnostics. The [mechanical sources](mechanical/) include the [5S3P battery assembly](mechanical/battery_5s3p/).
