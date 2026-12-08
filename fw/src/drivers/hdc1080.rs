use super::Bus;

const ADDRESS: u8 = 0x40;
const TEMPERATURE: u8 = 0x00;
const CONFIGURATION: u8 = 0x02;
const MANUFACTURER_ID: u8 = 0xfe;
const DEVICE_ID: u8 = 0xff;
const MEASURE_BOTH: u16 = 1 << 12;
const LOW_SUPPLY: u16 = 1 << 11;

#[derive(Clone, Copy)]
#[repr(C)]
pub struct Sample {
    pub temperature_millicelsius: i32,
    pub humidity_permille: u16,
    pub low_supply: bool,
}

pub struct Hdc1080<T: Bus> {
    bus: T,
}

impl<T: Bus> Hdc1080<T> {
    pub fn new(bus: T) -> Self {
        Self { bus }
    }

    fn read_word(&self, register: u8) -> Option<u16> {
        self.bus
            .read_register(ADDRESS, register)
            .ok()
            .map(u16::from_be_bytes)
    }

    fn probe(&self) -> bool {
        self.read_word(MANUFACTURER_ID) == Some(0x5449) && self.read_word(DEVICE_ID) == Some(0x1050)
    }

    pub fn configure(&self) -> bool {
        // Combined temperature and humidity, 14-bit resolution, heater off.
        self.probe()
            && self
                .bus
                .write_register(ADDRESS, CONFIGURATION, &MEASURE_BOTH.to_be_bytes())
                .is_ok()
    }

    pub fn start_measurement(&self) -> bool {
        self.bus.write_register(ADDRESS, TEMPERATURE, &[]).is_ok()
    }

    /// Read after the combined temperature and humidity conversion completes.
    pub fn read_measurement(&self) -> Option<Sample> {
        let mut data = [0; 4];
        self.bus.read(ADDRESS, &mut data).ok()?;
        let config = self.read_word(CONFIGURATION)?;
        let temperature = u16::from_be_bytes([data[0], data[1]]);
        let humidity = u16::from_be_bytes([data[2], data[3]]);
        Some(Sample {
            temperature_millicelsius: (u64::from(temperature) * 165_000 / 65_536) as i32 - 40_000,
            humidity_permille: (u32::from(humidity) * 1000 / 65_536) as u16,
            low_supply: config & LOW_SUPPLY != 0,
        })
    }
}
