meta:
  id: bpsu_frame
  title: BPSU I2C frame
  endian: le
  ks-version: 0.11
seq:
  - id: length
    type: u2
    doc: Full frame length, including this field and the CRC.
    valid:
      min: 10
  - id: crc32c
    type: u4
    doc: CRC-32C of the two length bytes followed by the bytes after the CRC field.
  - id: wire_version
    type: u1
    valid: 1
  - id: opcode
    type: u1
  - id: request_id
    type: u2
  - id: payload
    size: length - 10
    doc: Command-specific bytes. The transport validates the frame size and CRC before decoding.
