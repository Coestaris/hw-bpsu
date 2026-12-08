use core::cell::RefCell;

use embassy_stm32::{
    Peri,
    gpio::Speed,
    i2c::{self, I2c, Master},
    mode::Blocking,
    pac::{I2C1, I2C2, RCC, SYSCFG, i2c::regs::Timingr},
    peripherals,
};
use embassy_time::{Duration, Instant};

use crate::drivers::Bus;

const TRANSFER_TIMEOUT: Duration = Duration::from_millis(5);

pub struct Controller(RefCell<I2c<'static, Blocking, Master>>);

fn config() -> i2c::Config {
    let mut config = i2c::Config::default();
    config.gpio_speed = Speed::Low;
    config.timeout = TRANSFER_TIMEOUT;
    config
}

pub fn init_host(
    peripheral: Peri<'static, peripherals::I2C1>,
    scl: Peri<'static, peripherals::PA9>,
    sda: Peri<'static, peripherals::PB9>,
) -> I2c<'static, Blocking, Master> {
    RCC.apbenr2().modify(|w| w.set_syscfgen(true));
    let _ = RCC.apbenr2().read();
    // The LQFP32 PA11 pad carries PA9 when remapped.
    SYSCFG.cfgr1().modify(|w| w.set_pa11_rmp(true));

    // The bench image leaves both target addresses and general call disabled.
    let bus = I2c::new_blocking(peripheral, scl, sda, config());
    set_rev1_timing(I2C1);
    bus
}

impl Controller {
    pub fn init(
        peripheral: Peri<'static, peripherals::I2C2>,
        scl: Peri<'static, peripherals::PA7>,
        sda: Peri<'static, peripherals::PA6>,
    ) -> Self {
        let bus = I2c::new_blocking(peripheral, scl, sda, config());
        set_rev1_timing(I2C2);
        Self(RefCell::new(bus))
    }

    fn transfer(
        &self,
        address: u8,
        operation: impl FnOnce(&mut I2c<'static, Blocking, Master>) -> Result<(), i2c::Error>,
    ) -> Result<(), i2c::Error> {
        debug_assert!(address <= 0x7f);
        let deadline = Instant::now() + TRANSFER_TIMEOUT;
        let result = if I2C2.isr().read().busy() {
            Err(i2c::Error::Timeout)
        } else {
            operation(&mut self.0.borrow_mut())
        };

        if result.is_err() {
            let status = I2C2.isr().read();
            if status.busy() && !status.arlo() && result != Err(i2c::Error::Arbitration) {
                I2C2.cr2().modify(|w| w.set_stop(true));
                while I2C2.isr().read().busy() && Instant::now() < deadline {}
            }
            I2C2.cr1().modify(|w| w.set_pe(false));
            let _ = I2C2.cr1().read();
            I2C2.cr1().modify(|w| w.set_pe(true));
        }
        result
    }
}

// All Rev1 devices share this controller within the board task.
impl Bus for &Controller {
    type Error = i2c::Error;

    fn read(&self, address: u8, data: &mut [u8]) -> Result<(), Self::Error> {
        self.transfer(address, |bus| bus.blocking_read(address, data))
    }

    fn read_register<const N: usize>(
        &self,
        address: u8,
        register: u8,
    ) -> Result<[u8; N], Self::Error> {
        let mut data = [0; N];
        self.transfer(address, |bus| {
            bus.blocking_write_read(address, &[register], &mut data)
        })?;
        Ok(data)
    }

    fn write_register(&self, address: u8, register: u8, data: &[u8]) -> Result<(), Self::Error> {
        self.transfer(address, |bus| {
            if data.is_empty() {
                bus.blocking_write(address, &[register])
            } else {
                bus.blocking_write_vectored(address, &[&[register], data])
            }
        })
    }
}

fn set_rev1_timing(regs: embassy_stm32::pac::i2c::I2c) {
    // CubeMX timing for both Rev1 buses with the 12 MHz peripheral clock.
    regs.cr1().modify(|w| w.set_pe(false));
    let _ = regs.cr1().read();
    regs.timingr().write_value(Timingr(0x0040_2d41));
    regs.cr1().modify(|w| w.set_pe(true));
}
