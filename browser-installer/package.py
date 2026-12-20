"""Package a verified ESP32 PlatformIO build for ESP Web Tools."""
import argparse
import ast
import hashlib
import json
from pathlib import Path
import re
import shutil
import struct

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("config", type=Path)
parser.add_argument("envdump", type=Path)
parser.add_argument("output", type=Path)
args = parser.parse_args()
config = json.loads(args.config.read_text(encoding="utf-8"))
assets = args.config.parent
output = args.output
output.mkdir(parents=True, exist_ok=False)
dump = args.envdump.read_text(encoding="utf-8-sig")
extra_images = re.search(r"'FLASH_EXTRA_IMAGES':\s*(\[.*?\])", dump, re.S)
mcu = re.search(r"'BOARD_MCU':\s*'([^']+)'", dump)
app = re.search(r"'ESP32_APP_OFFSET':\s*'([^']+)'", dump)
if not extra_images or not mcu or mcu.group(1) != config["board_mcu"]:
    raise SystemExit("Unexpected PlatformIO target or missing upload metadata")
extras = {int(offset, 0): Path(path) for offset, path in ast.literal_eval(extra_images.group(1))}
bootloader_offset = int(config["bootloader_offset"], 0)
partition_offset = int(config["partition_offset"], 0)
ota_data_offset = int(config["ota_data_offset"], 0)
app_offset = int(config["application_offset"], 0)
if set(extras) != {bootloader_offset, partition_offset, ota_data_offset}:
    raise SystemExit("Unexpected bootloader, partition table, or OTA data offset")
if not app or int(app.group(1), 0) != app_offset:
    raise SystemExit("Unexpected application offset")
partition_table = extras[partition_offset].read_bytes()
partition_entries = [
    struct.unpack_from("<HBBII", partition_table, i)
    for i in range(0, len(partition_table) - 31, 32)
]
app_slot = next((size for magic, kind, subtype, offset, size in partition_entries
                 if magic == 0x50AA and kind == 0 and subtype in (0x00, 0x10) and offset == app_offset), 0)
application = extras[bootloader_offset].with_name("firmware.bin")
if not app_slot or not 0 < application.stat().st_size <= app_slot:
    raise SystemExit("Application image exceeds the verified partition or the partition is missing")
files = sorted({**extras, app_offset: application}.items())
digest = hashlib.sha256()
for i, (offset, source) in enumerate(files):
    payload = source.read_bytes()
    if not payload or (i + 1 < len(files) and offset + len(payload) > files[i+1][0]):
        raise SystemExit(f"Empty or overlapping flash image: {source.name}")
    digest.update(struct.pack("<I", offset))
    digest.update(struct.pack("<I", len(payload)))
    digest.update(payload)
    if offset in (bootloader_offset, app_offset):
        if len(payload) < 24 or payload[0] != 0xE9 or struct.unpack_from("<H", payload, 12)[0] != config["image_chip_id"]:
            raise SystemExit(f"Invalid image for the configured ESP32 chip: {source.name}")

version = digest.hexdigest()[:16]
release = output / "firmware" / version
release.mkdir(parents=True)
parts = []
for offset, source in files:
    dest = release / source.name
    shutil.copyfile(source, dest)
    parts.append({"path": dest.relative_to(output).as_posix(), "offset": offset})

manifest = {"name": config["name"], "version": version, "new_install_prompt_erase": False,
            "builds": [{"chipFamily": config["chip_family"], "improv": False, "parts": parts}]}
(output / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
for name in ("index.html", "esp32-c3-oled.png"):
    shutil.copyfile(assets / "web" / name, output / name)
shutil.copyfile(assets.parent / "images" / "install-firmware.png", output / "install-firmware.png")
print(f"Packaged {config['name']} {version}")
