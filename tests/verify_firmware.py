#!/usr/bin/env python3
"""Validate an RP2040 UF2 and its selected hot-path symbols, without hardware."""
import argparse
from pathlib import Path
import struct
import subprocess

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("uf2", type=Path)
parser.add_argument("--elf", type=Path)
args = parser.parse_args()
data = args.uf2.read_bytes()
assert data and len(data) % 512 == 0, "Invalid UF2 length"
count = len(data) // 512
seen = set()
for index in range(count):
    block = data[index * 512:(index + 1) * 512]
    magic0, magic1, flags, address, length, number, total, family = struct.unpack_from("<8I", block)
    assert (magic0, magic1) == (0x0A324655, 0x9E5D5157), "Invalid UF2 magic"
    assert struct.unpack_from("<I", block, 508)[0] == 0x0AB16F30, "Invalid UF2 trailer"
    assert flags == 0x2000 and family == 0xE48BFF56, "Not an RP2040 flash UF2"
    assert length == 256 and total == count and number == index, "Invalid UF2 block layout"
    assert 0x10000000 <= address < address + length <= 0x101F6000, "UF2 overlaps settings or is outside flash"
    assert address % 256 == 0 and address not in seen, "Duplicate/unaligned address"
    seen.add(address)
assert min(seen) == 0x10000000, "UF2 boot block is missing"
assert max(seen) - min(seen) == (len(seen) - 1) * 256, "Unexpected hole in UF2"
print(f"PASS: RP2040 UF2, {count} blocks, {len(data)} bytes; A/B and legacy settings excluded")

if args.elf:
    output = subprocess.check_output(["arm-none-eabi-nm", "-C", "--defined-only", str(args.elf)], text=True)
    symbols = []
    for line in output.splitlines():
        parts = line.split(maxsplit=2)
        if len(parts) == 3:
            symbols.append((int(parts[0], 16), parts[2]))
    required = [
        "GP2040::run()", "Xbox360Host::process(", "Xbox360Host::update()",
        "Switch2ProDriver::process(", "Switch2ProDriver::set_report(",
        "GPDriver::set_report_n(", "FlashPROM::service(",
        "tuh_xinput_send_report", "xinputh_xfer_cb", "tud_hid_set_report_cb",
        "tuh_xinput_report_received_cb", "tuh_xinput_report_sent_cb",
        "synthesize_switch2_crossover(",
    ]
    for name in required:
        matches = [(address, label) for address, label in symbols if label.startswith(name)]
        assert matches, f"Required function missing: {name}"
        assert all(0x20000000 <= address < 0x20042000 for address, _ in matches), f"Not in SRAM: {matches}"
    # packStick/sendReply may be fully inlined; verify them too if retained.
    for address, label in symbols:
        if label.startswith(("packStick(", "sendReply(")):
            assert 0x20000000 <= address < 0x20042000, f"Not in SRAM: {label}"
    assert not any(label.startswith(("pb_encode", "pb_decode", "Config_msg")) for _, label in symbols), "Legacy protobuf runtime linked"
    assert not any(label.startswith(("mbedtls_ssl_", "mbedtls_x509_", "mbedtls_rsa_", "adc_init")) for _, label in symbols), "Unused runtime linked"
    print(f"PASS: {len(required)} selected hot-path symbols in SRAM; no protobuf/TLS/RSA/X.509/ADC runtime")
