#![no_std]

//! Generated BPSU I²C frame parser. The caller validates the transport length and CRC.

#[allow(clippy::all)]
mod frame {
    include!(concat!(env!("OUT_DIR"), "/bpsu_frame.rs"));
}

pub use frame::BpsuFrame;

#[cfg(test)]
mod tests {
    use super::BpsuFrame;
    use kaitai_rt::Error;

    const FRAME: [u8; 12] = [
        12, 0, 0x78, 0x56, 0x34, 0x12, 1, 0x21, 0xbc, 0x9a, 0x01, 0x02,
    ];

    #[test]
    fn reads_little_endian_fields_and_borrows_the_payload() {
        let data = FRAME;
        let frame = BpsuFrame::parse(&data).unwrap();
        assert_eq!(frame.length, 12);
        assert_eq!(frame.crc32c, 0x12345678);
        assert_eq!(frame.wire_version, 1);
        assert_eq!(frame.opcode, 0x21);
        assert_eq!(frame.request_id, 0x9abc);
        assert!(core::ptr::eq(frame.payload, &data[10..]));
    }

    #[test]
    fn rejects_bad_lengths_and_unsupported_versions() {
        let mut frame = FRAME;
        assert!(matches!(
            BpsuFrame::parse(&frame[..11]),
            Err(Error::UnexpectedEof { .. })
        ));
        frame[0] = 9;
        assert_eq!(
            BpsuFrame::parse(&frame),
            Err(Error::ValidationFailed { field: "length" })
        );
        frame[0] = 12;
        frame[6] = 2;
        assert_eq!(
            BpsuFrame::parse(&frame),
            Err(Error::ValidationFailed {
                field: "wire_version"
            })
        );
    }
}
