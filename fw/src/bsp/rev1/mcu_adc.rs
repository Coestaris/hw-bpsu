use embassy_stm32::{
    Peri,
    pac::{
        ADC1, ADC1_COMMON, RCC,
        adc::vals::{Ckmode, SampleTime},
    },
    peripherals,
};
use embassy_time::{Duration, Instant, Timer};

const TIMEOUT: Duration = Duration::from_millis(3);
const VREFINT_CAL: *const u16 = 0x1fff_756a as _;
const TS_CAL1: *const u16 = 0x1fff_7568 as _;
const FACTORY_VDDA_MV: u32 = 3000;
const TS_CAL1_C: i32 = 30;
const TS_SLOPE_UV_PER_C: i32 = 2530;
const TEMPERATURE_CHANNEL: usize = 9;
const VREFINT_CHANNEL: usize = 10;

pub struct McuAdc {
    _peripheral: Peri<'static, peripherals::ADC1>,
}

impl McuAdc {
    pub async fn init(peripheral: Peri<'static, peripherals::ADC1>) -> Option<Self> {
        RCC.apbenr2().modify(|w| w.set_adc1en(true));
        let _ = RCC.apbenr2().read();

        ADC1.cfgr2().modify(|w| w.set_ckmode(Ckmode::PCLK_DIV_2));
        // SMP1 = 0b111 selects 160.5 cycles on STM32C051.
        ADC1.smpr()
            .modify(|w| w.set_smp1(SampleTime::from_bits(0b111)));
        ADC1_COMMON.ccr().modify(|w| {
            w.set_vrefen(true);
            w.set_tsen(true);
        });
        ADC1.cr().modify(|w| w.set_advregen(true));
        Timer::after_millis(2).await;

        ADC1.cr().modify(|w| w.set_adcal(true));
        if !wait_for(|| !ADC1.cr().read().adcal()) {
            return None;
        }
        Timer::after_millis(2).await;

        ADC1.isr().write(|w| w.set_adrdy(true));
        ADC1.cr().modify(|w| w.set_aden(true));
        wait_for(|| ADC1.isr().read().adrdy()).then_some(Self {
            _peripheral: peripheral,
        })
    }

    pub fn sample(&mut self) -> Option<(u16, i16)> {
        let vref_raw = read_channel(VREFINT_CHANNEL)?;
        if vref_raw == 0 {
            return None;
        }
        let temp_raw = read_channel(TEMPERATURE_CHANNEL)?;

        // These addresses hold the STM32C051 factory calibration halfwords.
        let (vref_cal, temp_cal) =
            unsafe { (VREFINT_CAL.read_volatile(), TS_CAL1.read_volatile()) };
        let vdd_mv = u32::from(vref_cal) * FACTORY_VDDA_MV / u32::from(vref_raw);
        if !(2000..=3600).contains(&vdd_mv) {
            return None;
        }

        let measured_uv = (u64::from(vdd_mv) * u64::from(temp_raw) * 1000 / 4096) as i32;
        let calibrated_uv = (u64::from(temp_cal) * u64::from(FACTORY_VDDA_MV) * 1000 / 4096) as i32;
        let die_temp_c = TS_CAL1_C + (measured_uv - calibrated_uv) / TS_SLOPE_UV_PER_C;
        Some((vdd_mv as u16, die_temp_c as i16))
    }
}

fn wait_for(ready: impl Fn() -> bool) -> bool {
    let deadline = Instant::now() + TIMEOUT;
    while !ready() {
        if Instant::now() >= deadline {
            return false;
        }
    }
    true
}

fn read_channel(channel: usize) -> Option<u16> {
    ADC1.isr().write(|w| w.set_ccrdy(true));
    ADC1.chselr().write(|w| w.set_chsel(channel, true));
    if !wait_for(|| ADC1.isr().read().ccrdy()) {
        return None;
    }

    ADC1.isr().write(|w| w.set_eoc(true));
    ADC1.cr().modify(|w| w.set_adstart(true));
    wait_for(|| ADC1.isr().read().eoc()).then(|| ADC1.dr().read().data())
}
