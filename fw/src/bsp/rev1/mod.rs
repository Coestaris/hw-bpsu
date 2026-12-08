//! Board support for the STM32C051-based BPSU Rev1.

mod bus;
mod mcu_adc;

use core::ptr;

use embassy_executor::Spawner;
use embassy_stm32::{
    gpio::{Flex, Input, Level, Output, Pull, Speed},
    pac::{IWDG, RCC},
    wdg::IndependentWatchdog,
};
use embassy_time::{Duration, Instant, Timer};
use panic_halt as _;

use crate::{
    bringup::{Bringup, RAIL_COUNT, RailSample, RailState},
    drivers::{
        Bus,
        bq25730::Bq25730,
        hdc1080::{self, Hdc1080},
        ina226::Ina226,
        tps25730::{self, Tps25730},
    },
};
use bus::Controller;
use mcu_adc::McuAdc;

const POLL_MS: u32 = 20;
const CHARGER_CHECK_MS: u32 = 100;
const MCU_ADC_MS: u32 = 1000;
const PD_CONTRACT_POLL_MS: u32 = 250;
const ENVIRONMENT_POLL_MS: u32 = 1000;
const ENVIRONMENT_CONVERSION_MS: u32 = 20;
const INA_CAL_2MOHM_1MA_PER_LSB: u16 = 2560;
const AUX_OUTPUT_MV: u16 = include!(concat!(env!("OUT_DIR"), "/aux_output_mv.rs"));
const NOMINAL_MV: [u16; RAIL_COUNT] = [5000, 12000, AUX_OUTPUT_MV];

#[derive(Clone, Copy)]
#[repr(C)]
struct Diagnostics {
    reset_flags: u32,
    uptime_ms: u32,
    charger_inhibited: bool,
    pd_input: bool,
    input_fault: bool,
    pd_contract_valid: bool,
    environment_valid: bool,
    mcu_adc_valid: bool,
    pd_contract: tps25730::Contract,
    environment: hdc1080::Sample,
    vdd_mv: u16,
    die_temp_c: i16,
    rail_state: [RailState; RAIL_COUNT],
    rail_sample: [RailSample; RAIL_COUNT],
    rail_current_ma: [i16; RAIL_COUNT],
}

impl Diagnostics {
    const EMPTY: Self = Self {
        reset_flags: 0,
        uptime_ms: 0,
        charger_inhibited: false,
        pd_input: false,
        input_fault: false,
        pd_contract_valid: false,
        environment_valid: false,
        mcu_adc_valid: false,
        pd_contract: tps25730::Contract {
            pdo: 0,
            rdo: 0,
            first_pdo_control_bits: 0,
        },
        environment: hdc1080::Sample {
            temperature_millicelsius: 0,
            humidity_permille: 0,
            low_supply: false,
        },
        vdd_mv: 0,
        die_temp_c: 0,
        rail_state: [RailState::Uninitialized; RAIL_COUNT],
        rail_sample: [RailSample {
            power_good: false,
            fault: false,
            measurement_valid: false,
            millivolts: 0,
        }; RAIL_COUNT],
        rail_current_ma: [0; RAIL_COUNT],
    };

    fn publish(&self) {
        // The board task is the sole writer. SWD can inspect the symbol while halted.
        unsafe { ptr::write_volatile(&raw mut board_diagnostics, *self) };
    }
}

#[unsafe(no_mangle)]
static mut board_diagnostics: Diagnostics = Diagnostics::EMPTY;

struct Rail<T: Bus> {
    enable: Output<'static>,
    power_good: Input<'static>,
    fault: Input<'static>,
    monitor: Ina226<T>,
    monitor_ready: bool,
}

impl<T: Bus> Rail<T> {
    fn new(
        enable: Output<'static>,
        power_good: Input<'static>,
        fault: Input<'static>,
        monitor: Ina226<T>,
    ) -> Self {
        Self {
            enable,
            power_good,
            fault,
            monitor,
            monitor_ready: false,
        }
    }

    fn sample(&mut self) -> (RailSample, i16) {
        let power_good = self.power_good.is_high();
        let fault = self.fault.is_low();
        let reading = if self.monitor_ready {
            let reading = self.monitor.sample();
            self.monitor_ready = reading.is_some();
            reading
        } else {
            self.monitor_ready = self.monitor.configure();
            None
        };
        let (millivolts, milliamps) = reading.unwrap_or_default();
        (
            RailSample {
                power_good,
                fault,
                measurement_valid: reading.is_some(),
                millivolts,
            },
            milliamps,
        )
    }
}

struct Environment<T: Bus> {
    sensor: Hdc1080<T>,
    last_poll: u32,
    started: Option<u32>,
    ready: bool,
}

impl<T: Bus> Environment<T> {
    fn poll(&mut self, now: u32, diagnostics: &mut Diagnostics) {
        if let Some(started) = self.started {
            if now.wrapping_sub(started) < ENVIRONMENT_CONVERSION_MS {
                return;
            }
            self.started = None;
            let sample = self.sensor.read_measurement();
            self.ready = sample.is_some();
            diagnostics.environment_valid = self.ready;
            if let Some(sample) = sample {
                diagnostics.environment = sample;
            }
        } else if now.wrapping_sub(self.last_poll) >= ENVIRONMENT_POLL_MS {
            self.last_poll = now;
            self.ready = self.ready || self.sensor.configure();
            if self.ready && self.sensor.start_measurement() {
                self.started = Some(Instant::now().as_millis() as u32);
            } else {
                self.ready = false;
                diagnostics.environment_valid = false;
            }
        }
    }
}

#[embassy_executor::main]
async fn main(_spawner: Spawner) {
    let reset_flags = RCC.csr2().read().0;
    RCC.csr2().modify(|w| w.set_rmvf(true));
    // The default C0 clock is HSI48 / 4, matching the 12 MHz CubeMX project.
    let p = embassy_stm32::init(Default::default());
    let rail_pins = [
        (
            Output::new(p.PA2, Level::Low, Speed::Low),
            Input::new(p.PA0, Pull::None),
            Input::new(p.PA3, Pull::None),
            0x44, // U14, OUT_5V
        ),
        (
            Output::new(p.PC15, Level::Low, Speed::Low),
            Input::new(p.PB7, Pull::None),
            Input::new(p.PC14, Pull::None),
            0x41, // U12, OUT_12V
        ),
        (
            Output::new(p.PA4, Level::Low, Speed::Low),
            Input::new(p.PB8, Pull::None),
            Input::new(p.PA1, Pull::None),
            0x45, // U13, OUT_5_9V
        ),
    ];
    let mut led_fault = Output::new(p.PA5, Level::Low, Speed::Low);
    let mut led_pd = Output::new(p.PB1, Level::Low, Speed::Low);
    let _led_charging = Output::new(p.PB0, Level::Low, Speed::Low);
    let input_fault = Input::new(p.PA8, Pull::None);
    let charge_ok = Input::new(p.PB5, Pull::None);
    let _sink_fault = Input::new(p.PB2, Pull::None);
    let _plug_flip = Input::new(p.PC6, Pull::None);
    let _debug_accessory = Input::new(p.PA10, Pull::None);
    let _capability_mismatch = Input::new(p.PA12, Pull::None);
    let _plug_event = Input::new(p.PA15, Pull::None);
    let _sink_enabled = Input::new(p.PB4, Pull::None);
    let _prochot = Input::new(p.PB6, Pull::None);
    let mut unused_pb3 = Flex::new(p.PB3);
    unused_pb3.set_as_analog();

    let _host_bus = bus::init_host(p.I2C1, p.PA9, p.PB9);
    let bus = Controller::init(p.I2C2, p.PA7, p.PA6);
    let mut rails = rail_pins.map(|(enable, power_good, fault, address)| {
        Rail::new(
            enable,
            power_good,
            fault,
            Ina226::new(&bus, address, INA_CAL_2MOHM_1MA_PER_LSB),
        )
    });
    let charger = Bq25730::new(&bus);
    // Rev1 straps ADCIN1 to decoded value 4 and ADCIN2 to 7.
    let pd_sink = Tps25730::new(&bus, tps25730::ADCIN1_EVEN);
    let mut watchdog = IndependentWatchdog::new(p.IWDG, 2_000_000);
    watchdog.unleash();
    while IWDG.sr().read().0 != 0 {}
    watchdog.pet();

    let mut diagnostics = Diagnostics {
        reset_flags,
        ..Diagnostics::EMPTY
    };
    diagnostics.publish();
    let mut bringup = Bringup::new();
    let mut adc = McuAdc::init(p.ADC1).await;

    let now = Instant::now().as_millis() as u32;
    let mut last_charger_check = now.wrapping_sub(CHARGER_CHECK_MS);
    let mut last_adc_sample = now.wrapping_sub(MCU_ADC_MS);
    let mut last_pd_poll = now.wrapping_sub(PD_CONTRACT_POLL_MS);
    let mut environment = Environment {
        sensor: Hdc1080::new(&bus),
        last_poll: now,
        started: None,
        ready: false,
    };

    loop {
        let started = Instant::now();
        let now = started.as_millis() as u32;
        diagnostics.uptime_ms = now;

        if now.wrapping_sub(last_charger_check) >= CHARGER_CHECK_MS {
            last_charger_check = now;
            diagnostics.charger_inhibited = if diagnostics.charger_inhibited {
                charger.charge_is_inhibited()
            } else {
                charger.inhibit_charge()
            };
        }

        for (index, rail) in rails.iter_mut().enumerate() {
            let (sample, current) = rail.sample();
            diagnostics.rail_sample[index] = sample;
            diagnostics.rail_current_ma[index] = current;
        }

        if now.wrapping_sub(last_adc_sample) >= MCU_ADC_MS {
            last_adc_sample = now;
            let sample = adc.as_mut().and_then(McuAdc::sample);
            diagnostics.mcu_adc_valid = sample.is_some();
            if let Some((vdd_mv, die_temp_c)) = sample {
                diagnostics.vdd_mv = vdd_mv;
                diagnostics.die_temp_c = die_temp_c;
            }
        }

        diagnostics.input_fault = input_fault.is_low();
        diagnostics.pd_input = !diagnostics.input_fault && charge_ok.is_high();

        bringup.step(
            now,
            diagnostics.charger_inhibited,
            NOMINAL_MV,
            diagnostics.rail_sample,
        );
        diagnostics.rail_state = bringup.states();
        // The Rev1 two-NMOS enable circuits are active high at the MCU pins.
        for (rail, state) in rails.iter_mut().zip(diagnostics.rail_state) {
            rail.enable.set_level(Level::from(state.enabled()));
        }
        let fault = !diagnostics.charger_inhibited
            || diagnostics.input_fault
            || diagnostics.rail_state.contains(&RailState::Fault);
        led_pd.set_level(Level::from(diagnostics.pd_input));
        led_fault.set_level(Level::from(fault));

        if !diagnostics.pd_input {
            diagnostics.pd_contract_valid = false;
            last_pd_poll = now.wrapping_sub(PD_CONTRACT_POLL_MS);
        } else if now.wrapping_sub(last_pd_poll) >= PD_CONTRACT_POLL_MS {
            last_pd_poll = now;
            let contract = pd_sink.read_contract();
            diagnostics.pd_contract_valid = contract.is_some();
            if let Some(contract) = contract {
                diagnostics.pd_contract = contract;
            }
        }

        environment.poll(now, &mut diagnostics);
        diagnostics.publish();
        watchdog.pet();
        Timer::at(started + Duration::from_millis(u64::from(POLL_MS))).await;
    }
}
