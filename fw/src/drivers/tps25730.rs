use super::Bus;

pub const ADCIN1_EVEN: u8 = 0x20;
const ACTIVE_CONTRACT_PDO: u8 = 0x34;
const ACTIVE_CONTRACT_RDO: u8 = 0x35;
const FIRST_PDO_CONTROL_MASK: u16 = 0x03ff;
const RDO_OBJECT_POSITION_MASK: u32 = 7 << 28;

#[derive(Clone, Copy)]
#[repr(C)]
pub struct Contract {
    pub pdo: u32,
    pub rdo: u32,
    pub first_pdo_control_bits: u16,
}

pub struct Tps25730<T: Bus> {
    bus: T,
    address: u8,
}

impl<T: Bus> Tps25730<T> {
    pub fn new(bus: T, address: u8) -> Self {
        Self { bus, address }
    }

    pub fn read_contract(&self) -> Option<Contract> {
        // Each register returns a byte count before the data.
        let [6, p0, p1, p2, p3, ctrl_lo, ctrl_hi] = self
            .bus
            .read_register(self.address, ACTIVE_CONTRACT_PDO)
            .ok()?
        else {
            return None;
        };
        let [4, r0, r1, r2, r3] = self
            .bus
            .read_register(self.address, ACTIVE_CONTRACT_RDO)
            .ok()?
        else {
            return None;
        };
        let pdo = u32::from_le_bytes([p0, p1, p2, p3]);
        let rdo = u32::from_le_bytes([r0, r1, r2, r3]);
        if pdo == 0 || rdo & RDO_OBJECT_POSITION_MASK == 0 {
            return None;
        }
        Some(Contract {
            pdo,
            rdo,
            first_pdo_control_bits: u16::from_le_bytes([ctrl_lo, ctrl_hi]) & FIRST_PDO_CONTROL_MASK,
        })
    }
}
