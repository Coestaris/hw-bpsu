# BPSU

BPSU is an uninterruptible power supply for a Banana Pi M1 Plus and its attached loads. It accepts power from a USB-C Power Delivery source, maintains a five-cell-series (5S) battery, and supplies power through a source interruption. The 12 V output also lets BPSU serve as a standalone 12 V UPS without the Banana Pi.

## Architecture

The USB-C input negotiates a suitable Power Delivery contract. Input protection limits faults before power reaches the charger and system power path. A bidirectional battery charger manages energy transfer between the input, the 5S pack, and the system bus. The battery connection is intended for a pack with appropriate cell protection and balancing.

The system bus feeds regulated 12 V and 5 V converters. The 5 V rail supplies the Banana Pi, while switched, monitored branches supply a SATA drive and external loads. The Banana Pi connection carries 5 V power and control signals; the SATA power connection provides the drive's 12 V and 5 V rails. A microcontroller observes input, charging, and output status, controls load enables, and communicates over I²C. Current monitors and status indicators expose the operating state.

In normal operation, the external source powers the loads and charges the battery when charging is permitted. When external power is lost, the battery sustains the system bus and the regulated outputs. Output switching lets the controller sequence loads and shed nonessential loads to preserve the primary supply.
