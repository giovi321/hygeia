"""Split the release file hygeia-full.hex into the parts the web flasher writes.

Usage:
    python tools/hex_split.py [--sha256sums SHA256SUMS] [--version TAG] HEX OUTDIR

The Intel HEX file from the release holds four regions with gaps between them:
bootloader, partition table, otadata and the application. This script checks
that the regions sit exactly at the expected flash offsets, that the
application region is not empty and that nothing lands inside NVS or the
storage partition, then writes one .bin file per region and a manifest.json
for ESP Web Tools into OUTDIR.

With --sha256sums the HEX file is checked against the release's SHA256SUMS
first. Standard library only. Any check that fails exits with status 1 and
writes nothing.
"""

import argparse
import hashlib
import json
import os
import struct
import sys

# Offsets from the build's flash_args and partitions.csv.
PARTS = [
    # name, file, offset, end limit (first byte the region must not reach)
    ("bootloader", "bootloader.bin", 0x0, 0x8000),
    ("partition table", "partition-table.bin", 0x8000, 0x9000),
    ("otadata", "otadata.bin", 0x19000, 0x1B000),
    ("app", "hygeia.bin", 0x20000, 0x320000),
]

# Partitions the flasher must never write without an erase.
PROTECTED = ("nvs", "storage")

IMAGE_MAGIC = 0xE9
PT_MAGIC = b"\xaa\x50"


class SplitError(Exception):
    pass


def parse_hex(text):
    """Return a dict of address -> byte value from Intel HEX text."""
    mem = {}
    base = 0
    seen_eof = False
    for lineno, raw in enumerate(text.splitlines(), 1):
        line = raw.strip()
        if not line:
            continue
        if seen_eof:
            raise SplitError(f"line {lineno}: data after the end-of-file record")
        if not line.startswith(":"):
            raise SplitError(f"line {lineno}: missing ':'")
        try:
            rec = bytes.fromhex(line[1:])
        except ValueError:
            raise SplitError(f"line {lineno}: not hexadecimal") from None
        if len(rec) < 5 or len(rec) != rec[0] + 5:
            raise SplitError(f"line {lineno}: wrong record length")
        if sum(rec) & 0xFF:
            raise SplitError(f"line {lineno}: bad record checksum")
        count, addr, rtype = rec[0], (rec[1] << 8) | rec[2], rec[3]
        data = rec[4:4 + count]
        if rtype == 0x00:
            start = base + addr
            for i, b in enumerate(data):
                a = start + i
                if a in mem:
                    raise SplitError(f"line {lineno}: address 0x{a:X} written twice")
                mem[a] = b
        elif rtype == 0x01:
            seen_eof = True
        elif rtype == 0x02:
            if count != 2:
                raise SplitError(f"line {lineno}: bad segment address record")
            base = ((data[0] << 8) | data[1]) << 4
        elif rtype == 0x04:
            if count != 2:
                raise SplitError(f"line {lineno}: bad linear address record")
            base = ((data[0] << 8) | data[1]) << 16
        elif rtype in (0x03, 0x05):
            pass  # start address, not used for flashing
        else:
            raise SplitError(f"line {lineno}: unknown record type {rtype:02X}")
    if not seen_eof:
        raise SplitError("no end-of-file record")
    return mem


def regions(mem):
    """Group the addresses into contiguous (start, bytes) runs."""
    out = []
    start = prev = None
    buf = bytearray()
    for a in sorted(mem):
        if prev is not None and a != prev + 1:
            out.append((start, bytes(buf)))
            buf = bytearray()
            start = None
        if start is None:
            start = a
        buf.append(mem[a])
        prev = a
    if start is not None:
        out.append((start, bytes(buf)))
    return out


def read_partition_table(data):
    """Return a list of (name, offset, size) from a binary partition table."""
    out = []
    for i in range(0, len(data) - 31, 32):
        entry = data[i:i + 32]
        if entry[:2] != PT_MAGIC:
            break
        offset, size = struct.unpack_from("<II", entry, 4)
        name = entry[12:28].split(b"\0", 1)[0].decode("ascii", "replace")
        out.append((name, offset, size))
    return out


def check(regs):
    """Check the regions against PARTS and return {file: bytes}."""
    if len(regs) != len(PARTS):
        found = ", ".join(f"0x{s:X}+{len(d)}" for s, d in regs)
        raise SplitError(f"expected {len(PARTS)} regions, found {len(regs)}: {found}")
    files = {}
    for (name, fname, offset, limit), (start, data) in zip(PARTS, regs):
        if start != offset:
            raise SplitError(f"{name}: starts at 0x{start:X}, expected 0x{offset:X}")
        if not data:
            raise SplitError(f"{name}: empty")
        if start + len(data) > limit:
            raise SplitError(f"{name}: ends at 0x{start + len(data):X}, past 0x{limit:X}")
        files[fname] = data

    for fname in ("bootloader.bin", "hygeia.bin"):
        if files[fname][0] != IMAGE_MAGIC:
            raise SplitError(f"{fname}: no ESP image header")
    if len(files["hygeia.bin"]) < 0x1000:
        raise SplitError("app: smaller than 4 KB, the region looks empty")

    table = read_partition_table(files["partition-table.bin"])
    if not table:
        raise SplitError("partition table: no entries")
    by_name = {n: (o, s) for n, o, s in table}
    for n in PROTECTED:
        if n not in by_name:
            raise SplitError(f"partition table: no '{n}' partition")
    if by_name.get("otadata", (None,))[0] != 0x19000:
        raise SplitError("partition table: otadata is not at 0x19000")
    if by_name.get("ota_0", (None,))[0] != 0x20000:
        raise SplitError("partition table: ota_0 is not at 0x20000")
    if len(files["hygeia.bin"]) > by_name["ota_0"][1]:
        raise SplitError("app: larger than the ota_0 partition")
    for n in PROTECTED:
        p_off, p_size = by_name[n]
        for start, data in regs:
            if start < p_off + p_size and p_off < start + len(data):
                raise SplitError(f"region at 0x{start:X} overlaps the {n} partition")
    return files


def check_sums(hex_path, sums_path):
    want = None
    name = os.path.basename(hex_path)
    with open(sums_path, "r", encoding="utf-8") as f:
        for line in f:
            parts = line.split()
            if len(parts) == 2 and parts[1].lstrip("*") == name:
                if want is not None:
                    raise SplitError(f"{name} listed twice in {sums_path}")
                want = parts[0].lower()
    if want is None:
        raise SplitError(f"{name} not listed in {sums_path}")
    with open(hex_path, "rb") as f:
        got = hashlib.sha256(f.read()).hexdigest()
    if got != want:
        raise SplitError(f"{name}: SHA-256 {got} does not match {want}")


def manifest(version):
    return {
        "name": "Hygeia",
        "version": version,
        "new_install_prompt_erase": True,
        "builds": [
            {
                "chipFamily": "ESP32-S3",
                "parts": [{"path": fname, "offset": offset} for _, fname, offset, _ in PARTS],
            }
        ],
    }


def split(hex_path, outdir, version, sums_path=None):
    if sums_path:
        check_sums(hex_path, sums_path)
    with open(hex_path, "r", encoding="ascii") as f:
        files = check(regions(parse_hex(f.read())))
    os.makedirs(outdir, exist_ok=True)
    for fname, data in files.items():
        with open(os.path.join(outdir, fname), "wb") as f:
            f.write(data)
    with open(os.path.join(outdir, "manifest.json"), "w", encoding="utf-8", newline="\n") as f:
        json.dump(manifest(version), f, indent=2)
        f.write("\n")
    return files


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("hex")
    ap.add_argument("outdir")
    ap.add_argument("--version", default="unknown", help="release tag shown by the flasher")
    ap.add_argument("--sha256sums", help="SHA256SUMS file to check the HEX file against")
    args = ap.parse_args(argv)
    try:
        files = split(args.hex, args.outdir, args.version, args.sha256sums)
    except (SplitError, OSError, UnicodeDecodeError) as e:
        print(f"hex_split: {e}", file=sys.stderr)
        return 1
    for _, fname, offset, _ in PARTS:
        data = files[fname]
        print(f"0x{offset:06X} {fname:20} {len(data):8} bytes  sha256 {hashlib.sha256(data).hexdigest()}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
