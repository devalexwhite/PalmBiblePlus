#!/usr/bin/env python3
"""Prepare Linux-friendly SDK include directories under build/sdk_inc.

GCC 2.95.3 (m68k-palmos-gcc in prc-tools-remix) fails on CRLF backslash line
continuations in Palm OS SDK 5r4 headers (e.g., AlarmMgr.h), and both SDK 5r4
(Core/System/ImcUtils.h included as <IMCUtils.h>) and PalmOne SDK (68k/Hs.h
including <Common/HsCommon.h> while directories on disk are lowercase) assume a
case-insensitive filesystem.

This script stages clean LF-normalized copies/symlinks under build/sdk_inc so
shared SDK directories outside the repo remain untouched.
"""
import os
import re
import shutil
import sys


INCLUDE_RE = re.compile(rb'^\s*#\s*include\s+[<"]([^>"]+)[>"]', re.MULTILINE)


def ensure_symlink(target, link_path):
    os.makedirs(os.path.dirname(link_path), exist_ok=True)
    if os.path.lexists(link_path):
        if os.path.islink(link_path) and os.readlink(link_path) == target:
            return
        os.unlink(link_path)
    os.symlink(target, link_path)


def stage_tree(src_root, dst_root, normalize_crlf=False):
    """Mirror src_root into dst_root, stripping CR from text headers if requested."""
    if os.path.exists(dst_root):
        shutil.rmtree(dst_root)
    by_rel = {}
    by_base = {}

    for dirpath, _, filenames in os.walk(src_root):
        rel_dir = os.path.relpath(dirpath, src_root)
        if rel_dir == ".":
            rel_dir = ""
        out_dir = os.path.join(dst_root, rel_dir) if rel_dir else dst_root
        os.makedirs(out_dir, exist_ok=True)

        for name in filenames:
            rel = os.path.join(rel_dir, name) if rel_dir else name
            src_file = os.path.join(dirpath, name)
            dst_file = os.path.join(out_dir, name)
            by_rel[rel.lower()] = rel
            by_base.setdefault(name.lower(), rel)

            if normalize_crlf and name.lower().endswith((".h", ".pch", ".gcc")):
                data = open(src_file, "rb").read()
                if b"\r\n" in data:
                    open(dst_file, "wb").write(data.replace(b"\r\n", b"\n"))
                else:
                    os.symlink(src_file, dst_file)
            else:
                os.symlink(src_file, dst_file)

    return by_rel, by_base


def add_case_aliases(dst_root, by_rel, by_base):
    # Expose top-level Hs.h if this is PalmOne/Incs
    hs_h = by_rel.get("68k/hs.h")
    if hs_h:
        ensure_symlink(os.path.join(dst_root, hs_h), os.path.join(dst_root, "Hs.h"))

    # Add case aliases for any header referenced with different casing
    for rel_actual in list(by_rel.values()):
        full_path = os.path.join(dst_root, rel_actual)
        try:
            data = open(full_path, "rb").read()
        except OSError:
            continue
        for match in INCLUDE_RE.finditer(data):
            inc = match.group(1).decode("latin1").replace("\\", "/")
            if "/" in inc:
                actual = by_rel.get(inc.lower())
                if actual is not None and actual != inc:
                    ensure_symlink(
                        os.path.join(dst_root, actual),
                        os.path.join(dst_root, inc),
                    )
            else:
                actual = by_base.get(inc.lower())
                if actual is not None and os.path.basename(actual) != inc:
                    # Place alias both alongside actual header and at top level
                    actual_dir = os.path.dirname(actual)
                    alias_rel = os.path.join(actual_dir, inc) if actual_dir else inc
                    ensure_symlink(
                        os.path.join(dst_root, actual),
                        os.path.join(dst_root, alias_rel),
                    )
                    ensure_symlink(
                        os.path.join(dst_root, actual),
                        os.path.join(dst_root, inc),
                    )


def main():
    if len(sys.argv) != 4:
        print(
            f"Usage: {sys.argv[0]} <output_dir> <sdk_include_dir> <palmone_incs_dir>",
            file=sys.stderr,
        )
        sys.exit(1)

    out_root = os.path.abspath(sys.argv[1])
    sdk_src = os.path.abspath(sys.argv[2])
    palmone_src = os.path.abspath(sys.argv[3])

    for label, p in (("SDK include", sdk_src), ("PalmOne Incs", palmone_src)):
        if not os.path.isdir(p):
            print(f"Error: {label} directory not found: {p}", file=sys.stderr)
            sys.exit(1)

    sdk_dst = os.path.join(out_root, "sdk")
    palmone_dst = os.path.join(out_root, "palmone")

    sdk_rel, sdk_base = stage_tree(sdk_src, sdk_dst, normalize_crlf=True)
    add_case_aliases(sdk_dst, sdk_rel, sdk_base)

    p1_rel, p1_base = stage_tree(palmone_src, palmone_dst, normalize_crlf=True)
    add_case_aliases(palmone_dst, p1_rel, p1_base)


if __name__ == "__main__":
    main()
