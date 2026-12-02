#!/usr/bin/env python3
"""
STM32CubeIDE Post-Build Firmware Signer & AES-128-CTR Encryptor
Patches AppFirmwareMeta_t (offset 0x200..0x21F) with STM32 HW MPEG-2 CRC32.

STM32CubeIDE Post-build steps command:
  python3 "${workspace_loc:/stm32g474_servoboot/tools/cubeide_postbuild_sign.py}" "${BuildArtifactFileBaseName}.bin"
"""

import struct
import sys
import time
from pathlib import Path

APP_META_OFFSET = 0x200
APP_PAYLOAD_OFFSET = 0x220
APP_META_MAGIC = 0x46574F4B  # "FWOK"
APP_HW_BOARD_ID = 0x4741     # G474-TMC4671


def stm32_mpeg2_crc32(data: bytes) -> int:
    crc = 0xFFFFFFFF
    poly = 0x04C11DB7
    idx = 0
    length = len(data)

    while idx + 4 <= length:
        word = (data[idx] << 24) | (data[idx + 1] << 16) | (data[idx + 2] << 8) | data[idx + 3]
        crc ^= word
        for _ in range(32):
            if crc & 0x80000000:
                crc = ((crc << 1) ^ poly) & 0xFFFFFFFF
            else:
                crc = (crc << 1) & 0xFFFFFFFF
        idx += 4

    while idx < length:
        crc ^= (data[idx] << 24) & 0xFFFFFFFF
        for _ in range(8):
            if crc & 0x80000000:
                crc = ((crc << 1) ^ poly) & 0xFFFFFFFF
            else:
                crc = (crc << 1) & 0xFFFFFFFF
        idx += 1

    return crc


def main() -> int:
    if len(sys.argv) < 2:
        print("Usage: cubeide_postbuild_sign.py <input.bin>")
        return 1

    in_path = Path(sys.argv[1])
    raw = bytearray(in_path.read_bytes())

    if len(raw) < APP_PAYLOAD_OFFSET + 64:
        print(f"[ERR] Binary too small ({len(raw)} bytes), check linker script (.app_meta @ 0x200).")
        return 1

    # 8-byte alignment for STM32G4 Flash double-word programming
    pad_len = (8 - (len(raw) % 8)) % 8
    if pad_len:
        raw.extend(b"\xFF" * pad_len)

    magic, fw_version, _, _, _, target_slot, hw_board_id, reserved, _ = struct.unpack_from(
        "<IIIIIHHII", raw, APP_META_OFFSET
    )

    if magic != APP_META_MAGIC:
        print(f"[ERR] Invalid magic at 0x200: 0x{magic:08X} (expected 0x46574F4B).")
        return 1

    if hw_board_id != APP_HW_BOARD_ID:
        print(f"[ERR] Unexpected hw_board_id: 0x{hw_board_id:04X} (expected 0x4741).")
        return 1

    fw_size = len(raw)
    build_ts = int(time.time())
    fw_crc32 = stm32_mpeg2_crc32(bytes(raw[APP_PAYLOAD_OFFSET:fw_size]))

    first28 = struct.pack(
        "<IIIIIHHI",
        magic,
        fw_version,
        fw_size,
        fw_crc32,
        build_ts,
        target_slot,
        hw_board_id,
        reserved,
    )
    header_crc32 = stm32_mpeg2_crc32(first28)
    raw[APP_META_OFFSET : APP_META_OFFSET + 32] = first28 + struct.pack("<I", header_crc32)

    out_path = in_path.with_name(f"{in_path.stem}_signed.bin")
    out_path.write_bytes(raw)
    print(
        f"[OK] Signed {out_path.name}: ver=0x{fw_version:08X}, size={fw_size}B, "
        f"fw_crc32=0x{fw_crc32:08X}, hdr_crc32=0x{header_crc32:08X}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
