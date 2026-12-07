# Hardware sub-projects

## rev1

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

 The [Rev1 release](https://github.com/Coestaris/hw-bpsu/releases/tag/rev1) includes the fabrication and assembly files.

![BPSU rev1 board, perspective view](https://github.com/Coestaris/hw-bpsu/releases/download/rev1/bpsu-3d-corner.png)

<details>
<summary>Top and bottom views</summary>

![BPSU rev1 board, top view](https://github.com/Coestaris/hw-bpsu/releases/download/rev1/bpsu-3d-top.png)

![BPSU rev1 board, bottom view](https://github.com/Coestaris/hw-bpsu/releases/download/rev1/bpsu-3d-bottom.png)

</details>

| File | Download |
| --- | --- |
| Schematic PDF | [bpsu-schematic.pdf](https://github.com/Coestaris/hw-bpsu/releases/download/rev1/bpsu-schematic.pdf) |
| PCB PDF | [bpsu-pcb.pdf](https://github.com/Coestaris/hw-bpsu/releases/download/rev1/bpsu-pcb.pdf) |
| Gerbers and drill files | [bpsu-gerbers.zip](https://github.com/Coestaris/hw-bpsu/releases/download/rev1/bpsu-gerbers.zip) |
| JLCPCB BOM | [bpsu-jlcpcb-bom.csv](https://github.com/Coestaris/hw-bpsu/releases/download/rev1/bpsu-jlcpcb-bom.csv) |
| JLCPCB placement | [bpsu-jlcpcb-pnp.csv](https://github.com/Coestaris/hw-bpsu/releases/download/rev1/bpsu-jlcpcb-pnp.csv) |
| 3D assembly model | [bpsu.stpz](https://github.com/Coestaris/hw-bpsu/releases/download/rev1/bpsu.stpz) |
