"""Verify a public ESP32-S3 build and produce USB and application-only OTA images."""
import hashlib
import os
from pathlib import Path
import re
import struct
import subprocess
import sys
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[1]
BUILD = Path(os.getenv("PLATFORMIO_BUILD_DIR", ".pio/build")).expanduser() / "esp32-s3-devkitc-1"
PACKAGES = Path(os.getenv("PLATFORMIO_CORE_DIR", "~/.platformio")).expanduser() / "packages"
TOOLS = PACKAGES / "framework-arduinoespressif32/tools"
ESPTOOL = PACKAGES / "tool-esptoolpy/esptool.py"
SLOT_SIZE = 0x330000


def require(ok, message):
    if not ok:
        sys.exit(message)


def run(tool, *args):
    # Suppress image metadata in CI logs.
    return subprocess.check_output([sys.executable, "-B", tool, *args])


def verify_image(path):
    report = run(ESPTOOL, "--chip", "esp32s3", "image_info", "--version", "2", path)
    headers = {b"Flash size: 8MB", b"Flash mode: DIO", b"Flash freq: 80m", b"Chip ID: 9"}
    require(headers.issubset(report.splitlines()), f"Unexpected image header: {path.name}")
    for key in (b"Checksum", b"Validation hash"):
        require(re.search(rb"^" + key + rb": [0-9a-fx]+ \(valid\)$", report, re.M),
                f"Invalid image integrity: {path.name}")


def verify_slots(table):
    # ESP-IDF partition entries, excluding the trailing checksum and padding.
    slots = {(kind, subtype, offset, size)
             for magic, kind, subtype, offset, size in struct.iter_unpack("<2sBBII20x", table)
             if magic == b"\xaa\x50"}
    require({(1, 0, 0xE000, 0x2000), (0, 0x10, 0x10000, SLOT_SIZE),
             (0, 0x11, 0x340000, SLOT_SIZE)} <= slots,
            "Expected OTA data and two 0x330000-byte application slots")


def ota_image(firmware):
    require(0 < len(firmware) <= SLOT_SIZE, "Application must fit both OTA slots")
    # The digest detects corruption. This envelope is not a signature.
    return (b"ECP3220J-DOT-OTA" + struct.pack("<I", len(firmware)) +
            hashlib.sha256(firmware).digest() + firmware)


def verify_pair(usb, ota):
    # Run again after CI artifact transfer, before creating a public release.
    require(ota.read_bytes() == ota_image(usb.read_bytes()[0x10000:]),
            "OTA package does not match the USB application")


def package():
    public = (ROOT / "scripts/wifi_public.h").read_bytes()
    require(public and public == (ROOT / "include/wifi_local.h").read_bytes(),
            "Release requires the public Wi-Fi header")
    boot, table = BUILD / "bootloader.bin", BUILD / "partitions.bin"
    ota, app = TOOLS / "partitions/boot_app0.bin", BUILD / "firmware.bin"
    parts = [(0, boot), (0x8000, table), (0xE000, ota), (0x10000, app)]
    require(0 < boot.stat().st_size <= 0x8000 and ota.stat().st_size == 0x2000,
            "Boot image size mismatch")
    firmware = app.read_bytes()
    require(b"espresso setup key: %s\n" in firmware, "Missing public setup prompt")
    require(firmware[0xB0:0xD0] == hashlib.sha256((BUILD / "firmware.elf").read_bytes()).digest(),
            "Mismatched application ELF")
    verify_image(boot)
    verify_image(app)

    out = ROOT / "dist/firmware.bin"
    update = ROOT / "dist/ota.bin"
    out.parent.mkdir(exist_ok=True)
    require(not out.exists() and not update.exists(), "Release images already exist")
    with TemporaryDirectory(dir=out.parent) as directory:
        reference = Path(directory) / "partitions.bin"
        run(TOOLS / "gen_esp32part.py", TOOLS / "partitions/default_8MB.csv", reference)
        require(table.read_bytes() == reference.read_bytes(), "Expected default_8MB partitions")
        verify_slots(table.read_bytes())
        merged = Path(directory) / "merged.bin"
        run(ESPTOOL, "--chip", "esp32s3", "merge_bin", "--target-offset", "0x0", "-o", merged,
            *[item for offset, path in parts for item in (hex(offset), path)])
        # Gaps (including NVS) are erased. Stop inside app0, well before SPIFFS.
        expected = bytearray(b"\xff" * (0x10000 + len(firmware)))
        for offset, path in parts:
            block = path.read_bytes()
            expected[offset:offset + len(block)] = block
        require(merged.read_bytes() == expected, "Invalid offsets, payload or gap padding")
        payload = Path(directory) / "ota.bin"
        payload.write_bytes(ota_image(firmware))
        verify_pair(merged, payload)
        os.link(merged, out)  # Publish only after verification. Never overwrite an existing file.
        os.link(payload, update)
    print(f"Verified {out.name} at 0x0 ({len(expected)} bytes, NVS blanked, SPIFFS excluded)")
    print(f"Verified {update.name} ({len(firmware)} application bytes + 52-byte header)")


if __name__ == "__main__":
    if sys.argv[1:] == ["--verify-pair"]:
        verify_pair(ROOT / "dist/firmware.bin", ROOT / "dist/ota.bin")
    else:
        package()
