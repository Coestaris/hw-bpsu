# BPSU - Battery Power Supply Unit (UPS)

The board combines USB-C Power Delivery input (up to 60W), a five-series-cell Li-ion battery, and regulated 3 outputs: 12V, switchable 9V or 5V, and non-switchable 5V. Mounting holes are compatible 
with both Raspberry PI 3 model B and later, and Banana PI M1 Plus using separate 2 mounting sets and compatible 40-pin connector.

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
