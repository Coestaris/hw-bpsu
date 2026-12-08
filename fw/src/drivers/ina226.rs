//! INA226 register access adapted from [ina226 0.3.0](https://docs.rs/ina226/0.3.0/ina226/).
//!
//! Copyright (c) 2022 Justin Latimer. See INA226-LICENSE-MIT.

use super::Bus;

#[repr(u8)]
enum Register {
    Configuration = 0x00,
    BusVoltage = 0x02,
    Current = 0x04,
    Calibration = 0x05,
    MaskEnable = 0x06,
    ManufacturerId = 0xfe,
    DieId = 0xff,
}

const CONVERSION_READY: u16 = 1 << 3;
const MATH_OVERFLOW: u16 = 1 << 2;
const BUS_VOLTAGE_RESERVED: u16 = 1 << 15;

pub struct Ina226<T: Bus> {
    bus: T,
    address: u8,
    calibration: u16,
}

impl<T: Bus> Ina226<T> {
    pub fn new(bus: T, address: u8, calibration: u16) -> Self {
        Self {
            bus,
            address,
            calibration,
        }
    }

    fn read_u16(&self, register: Register) -> Result<u16, T::Error> {
        self.bus
            .read_register(self.address, register as u8)
            .map(u16::from_be_bytes)
    }

    fn read_i16(&self, register: Register) -> Result<i16, T::Error> {
        self.bus
            .read_register(self.address, register as u8)
            .map(i16::from_be_bytes)
    }

    fn write_u16(&self, register: Register, value: u16) -> Result<(), T::Error> {
        self.bus
            .write_register(self.address, register as u8, &value.to_be_bytes())
    }

    fn probe(&self) -> bool {
        self.read_u16(Register::ManufacturerId).ok() == Some(0x5449)
            && self
                .read_u16(Register::DieId)
                .is_ok_and(|die| die & 0xfff0 == 0x2260)
    }

    pub fn configure(&self) -> bool {
        // Continuous shunt and bus conversions, 1100 us per conversion, no averaging.
        const CONFIG: u16 = (1 << 14) | (4 << 6) | (4 << 3) | 7;
        self.probe()
            && self.write_u16(Register::Configuration, CONFIG).is_ok()
            && self
                .write_u16(Register::Calibration, self.calibration)
                .is_ok()
    }

    /// Return bus voltage in millivolts and signed current in calibration LSBs.
    pub fn sample(&self) -> Option<(u16, i16)> {
        if self.read_u16(Register::Calibration).ok()? != self.calibration
            || self.read_u16(Register::MaskEnable).ok()? & (CONVERSION_READY | MATH_OVERFLOW)
                != CONVERSION_READY
        {
            return None;
        }

        let voltage = self.read_u16(Register::BusVoltage).ok()?;
        if voltage & BUS_VOLTAGE_RESERVED != 0 {
            return None;
        }
        let current = self.read_i16(Register::Current).ok()?;
        Some(((u32::from(voltage) * 5 / 4) as u16, current))
    }
}
