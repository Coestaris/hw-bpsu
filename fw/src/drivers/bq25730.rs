use super::Bus;

const ADDRESS: u8 = 0x6b;
const CHARGE_OPTION0: u8 = 0x00;
const CHARGE_CURRENT: u8 = 0x02;
const MANUFACTURER_ID: u8 = 0x2e;
const DEVICE_ID: u8 = 0x2f;
const CHARGE_INHIBIT: u16 = 1 << 0;
const LEARN_ENABLE: u16 = 1 << 5;

pub struct Bq25730<T: Bus> {
    bus: T,
}

impl<T: Bus> Bq25730<T> {
    pub fn new(bus: T) -> Self {
        Self { bus }
    }

    fn read_word(&self, register: u8) -> Option<u16> {
        self.bus
            .read_register(ADDRESS, register)
            .ok()
            .map(u16::from_le_bytes)
    }

    fn write_word(&self, register: u8, value: u16) -> bool {
        self.bus
            .write_register(ADDRESS, register, &value.to_le_bytes())
            .is_ok()
    }

    fn probe(&self) -> bool {
        self.bus.read_register(ADDRESS, MANUFACTURER_ID).ok() == Some([0x40])
            && self.bus.read_register(ADDRESS, DEVICE_ID).ok() == Some([0xd5])
    }

    pub fn inhibit_charge(&self) -> bool {
        if !self.probe() {
            return false;
        }
        let Some(options) = self.read_word(CHARGE_OPTION0) else {
            return false;
        };
        // Preserve the other options, including the hardware watchdog setting.
        let inhibited = self.write_word(CHARGE_OPTION0, (options | CHARGE_INHIBIT) & !LEARN_ENABLE);
        let zeroed = self.write_word(CHARGE_CURRENT, 0);
        inhibited && zeroed && self.charge_is_inhibited()
    }

    pub fn charge_is_inhibited(&self) -> bool {
        let Some(options) = self.read_word(CHARGE_OPTION0) else {
            return false;
        };
        let current = self.read_word(CHARGE_CURRENT);
        options & (CHARGE_INHIBIT | LEARN_ENABLE) == CHARGE_INHIBIT && current == Some(0)
    }
}
