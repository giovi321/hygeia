"""Tests for tools/hex_split.py. Run from the repository root: python -m unittest tools/test_hex_split.py"""

import hashlib
import json
import os
import struct
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import hex_split  # noqa: E402

# Same layout as partitions.csv.
TABLE = [
    ("nvs", 1, 2, 0x9000, 0x10000),
    ("otadata", 1, 0, 0x19000, 0x2000),
    ("phy_init", 1, 1, 0x1B000, 0x1000),
    ("ota_0", 0, 0x10, 0x20000, 0x300000),
    ("ota_1", 0, 0x11, 0x320000, 0x300000),
    ("storage", 1, 0x83, 0x620000, 0x9E0000),
]


def partition_table(rows=TABLE):
    out = b""
    for name, ptype, sub, off, size in rows:
        out += b"\xaa\x50" + bytes([ptype, sub]) + struct.pack("<II", off, size)
        out += name.encode().ljust(16, b"\0") + b"\0" * 4
    return out.ljust(0xC00, b"\xff")


def image(size, fill):
    return bytes([0xE9]) + bytes([fill]) * (size - 1)


def default_regions():
    return [
        (0x0, image(0x5000, 0x11)),
        (0x8000, partition_table()),
        (0x19000, b"\xff" * 0x2000),
        (0x20000, image(0x12345, 0x22)),
    ]


def to_hex(regs):
    """Intel HEX with linear address records, 16 data bytes per line."""
    lines = []

    def rec(rtype, addr, data):
        body = bytes([len(data), (addr >> 8) & 0xFF, addr & 0xFF, rtype]) + data
        lines.append(":" + (body + bytes([(-sum(body)) & 0xFF])).hex().upper())

    upper = None
    for start, data in regs:
        for i in range(0, len(data), 16):
            a = start + i
            if a >> 16 != upper:
                upper = a >> 16
                rec(0x04, 0, struct.pack(">H", upper))
            rec(0x00, a & 0xFFFF, data[i:i + 16])
    rec(0x01, 0, b"")
    return "\n".join(lines) + "\n"


class HexSplitTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.dir = self.tmp.name
        self.out = os.path.join(self.dir, "out")

    def tearDown(self):
        self.tmp.cleanup()

    def write_hex(self, regs, name="hygeia-full.hex"):
        path = os.path.join(self.dir, name)
        with open(path, "w", encoding="ascii", newline="\n") as f:
            f.write(to_hex(regs))
        return path

    def test_splits_into_the_four_parts_and_writes_the_manifest(self):
        regs = default_regions()
        path = self.write_hex(regs)
        hex_split.split(path, self.out, "v9.9.9")
        for (_, fname, offset, _), (start, data) in zip(hex_split.PARTS, regs):
            self.assertEqual(offset, start)
            with open(os.path.join(self.out, fname), "rb") as f:
                self.assertEqual(f.read(), data)
        with open(os.path.join(self.out, "manifest.json"), encoding="utf-8") as f:
            m = json.load(f)
        self.assertEqual(m["version"], "v9.9.9")
        self.assertTrue(m["new_install_prompt_erase"])
        build = m["builds"][0]
        self.assertEqual(build["chipFamily"], "ESP32-S3")
        self.assertEqual(
            [(p["path"], p["offset"]) for p in build["parts"]],
            [("bootloader.bin", 0), ("partition-table.bin", 0x8000),
             ("otadata.bin", 0x19000), ("hygeia.bin", 0x20000)],
        )

    def assert_fails(self, regs, message):
        path = self.write_hex(regs)
        with self.assertRaises(hex_split.SplitError) as cm:
            hex_split.split(path, self.out, "v1")
        self.assertIn(message, str(cm.exception))
        self.assertFalse(os.path.exists(self.out), "nothing is written on failure")

    def test_missing_app_region_fails(self):
        self.assert_fails(default_regions()[:3], "expected 4 regions")

    def test_tiny_app_region_fails(self):
        regs = default_regions()
        regs[3] = (0x20000, image(0x100, 0x22))
        self.assert_fails(regs, "looks empty")

    def test_app_at_wrong_offset_fails(self):
        regs = default_regions()
        regs[3] = (0x30000, regs[3][1])
        self.assert_fails(regs, "expected 0x20000")

    def test_extra_region_in_nvs_fails(self):
        regs = default_regions()
        regs.insert(2, (0x9000, b"\x00" * 16))
        self.assert_fails(regs, "expected 4 regions")

    def test_otadata_running_past_its_partition_fails(self):
        regs = default_regions()
        regs[2] = (0x19000, b"\xff" * 0x3000)
        self.assert_fails(regs, "past 0x1B000")

    def test_app_without_image_header_fails(self):
        regs = default_regions()
        regs[3] = (0x20000, b"\x00" * 0x2000)
        self.assert_fails(regs, "no ESP image header")

    def test_partition_table_moving_ota_0_fails(self):
        rows = [r if r[0] != "ota_0" else ("ota_0", 0, 0x10, 0x30000, 0x300000) for r in TABLE]
        regs = default_regions()
        regs[1] = (0x8000, partition_table(rows))
        self.assert_fails(regs, "ota_0 is not at 0x20000")

    def test_partition_table_without_storage_fails(self):
        rows = [r for r in TABLE if r[0] != "storage"]
        regs = default_regions()
        regs[1] = (0x8000, partition_table(rows))
        self.assert_fails(regs, "no 'storage' partition")

    def test_bad_record_checksum_fails(self):
        path = self.write_hex(default_regions())
        with open(path, encoding="ascii") as f:
            lines = f.read().splitlines()
        lines[1] = lines[1][:-2] + ("00" if lines[1][-2:] != "00" else "01")
        with open(path, "w", encoding="ascii", newline="\n") as f:
            f.write("\n".join(lines) + "\n")
        with self.assertRaises(hex_split.SplitError) as cm:
            hex_split.split(path, self.out, "v1")
        self.assertIn("checksum", str(cm.exception))

    def test_sha256sums_match_and_mismatch(self):
        path = self.write_hex(default_regions())
        with open(path, "rb") as f:
            digest = hashlib.sha256(f.read()).hexdigest()
        sums = os.path.join(self.dir, "SHA256SUMS")
        with open(sums, "w", encoding="utf-8", newline="\n") as f:
            f.write(f"{'0' * 64}  hygeia.bin\n{digest}  hygeia-full.hex\n")
        hex_split.split(path, self.out, "v1", sums)
        self.assertTrue(os.path.exists(os.path.join(self.out, "hygeia.bin")))

        with open(sums, "w", encoding="utf-8", newline="\n") as f:
            f.write(f"{'0' * 64} *hygeia-full.hex\n")
        with self.assertRaises(hex_split.SplitError) as cm:
            hex_split.split(path, os.path.join(self.dir, "out2"), "v1", sums)
        self.assertIn("does not match", str(cm.exception))

    def test_main_reports_failure_with_status_1(self):
        path = self.write_hex(default_regions()[:3])
        self.assertEqual(hex_split.main([path, self.out]), 1)


if __name__ == "__main__":
    unittest.main()
