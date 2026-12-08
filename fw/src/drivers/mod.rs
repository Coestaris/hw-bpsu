pub mod bq25730;
pub mod hdc1080;
pub mod ina226;
pub mod tps25730;

/// I²C operations on unshifted 7-bit device addresses.
pub trait Bus {
    type Error;

    fn read(&self, address: u8, data: &mut [u8]) -> Result<(), Self::Error>;

    /// Read a register using a write followed by a repeated start and read.
    fn read_register<const N: usize>(
        &self,
        address: u8,
        register: u8,
    ) -> Result<[u8; N], Self::Error>;

    /// Send the register byte and its data in one transaction.
    fn write_register(&self, address: u8, register: u8, data: &[u8]) -> Result<(), Self::Error>;
}
