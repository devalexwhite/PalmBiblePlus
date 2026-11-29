#!/usr/bin/env python3
"""Validate Palm OS PRC header and resource table structure for Palm Bible+."""
import struct
import sys


def verify_prc(path):
    data = open(path, "rb").read()
    if len(data) < 78:
        raise ValueError(f"PRC too small: {len(data)} bytes")

    name = data[0:32].split(b"\x00", 1)[0].decode("ascii", errors="replace")
    attrs, version = struct.unpack_from(">HH", data, 32)
    db_type = data[60:64].decode("ascii", errors="replace")
    creator = data[64:68].decode("ascii", errors="replace")
    num_records = struct.unpack_from(">H", data, 76)[0]

    table_end = 78 + num_records * 10
    if len(data) < table_end:
        raise ValueError(f"Truncated resource table: need {table_end}, got {len(data)}")

    entries = []
    seen = set()
    for i in range(num_records):
        off = 78 + i * 10
        rtype, rid, data_off = struct.unpack_from(">4sHI", data, off)
        rtype_str = rtype.decode("ascii", errors="replace")
        key = (rtype_str, rid)
        if key in seen:
            raise ValueError(f"Duplicate resource {rtype_str} ID {rid}")
        seen.add(key)
        if data_off >= len(data):
            raise ValueError(f"Resource {rtype_str} ID {rid} offset {data_off} out of bounds")
        entries.append((rtype_str, rid, data_off))

    entries_by_off = sorted(entries, key=lambda e: e[2])
    sizes = {}
    for idx, (rtype_str, rid, data_off) in enumerate(entries_by_off):
        next_off = entries_by_off[idx + 1][2] if idx + 1 < len(entries_by_off) else len(data)
        if next_off < data_off:
            raise ValueError(f"Negative size for {rtype_str} ID {rid}")
        sizes[(rtype_str, rid)] = next_off - data_off

    code_segs = sorted((rid, sizes[("code", rid)]) for (t, rid) in seen if t == "code")
    armc_segs = sorted((rid, sizes[("armc", rid)]) for (t, rid) in seen if t == "armc")
    forms = sorted(rid for (t, rid) in seen if t == "tFRM")

    print(f"PRC: {path} ({len(data)} bytes)")
    print(f"  Name:     {name}")
    print(f"  Type:     {db_type}  Creator: {creator}  Attrs: 0x{attrs:04X}  Version: {version}")
    print(f"  Records:  {num_records}")
    print(f"  Code:     {', '.join(f'code#{rid}={sz}B' for rid, sz in code_segs)}")
    if armc_segs:
        print(f"  ARMlets:  {', '.join(f'armc#{rid}={sz}B' for rid, sz in armc_segs)}")
    print(f"  Forms:    {len(forms)} tFRM resources")

    if db_type != "appl" or creator != "PBLP":
        raise ValueError(f"Unexpected type/creator: {db_type}/{creator} (expected appl/PBLP)")
    for req in [("code", 0), ("code", 1), ("data", 0), ("pref", 0)]:
        if req not in seen:
            raise ValueError(f"Missing required resource {req[0]} ID {req[1]}")
    if not forms:
        raise ValueError("Missing tFRM form resources")

    pref_off = dict(((e[0], e[1]), e[2]) for e in entries)[("pref", 0)]
    if sizes[("pref", 0)] != 10:
        raise ValueError(f"Unexpected pref ID 0 size: {sizes[('pref', 0)]} (expected 10)")
    prio, stack_sz, heap_sz = struct.unpack_from(">HII", data, pref_off)
    print(f"  pref#0:   priority={prio}  stackSize={stack_sz}  minHeapSpace={heap_sz}")
    print("PRC verification passed.")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        print(f"Usage: {sys.argv[0]} <file.prc>", file=sys.stderr)
        sys.exit(1)
    verify_prc(sys.argv[1])
