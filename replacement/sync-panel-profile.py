#!/usr/bin/env python3
"""Copy shared application pins and tray display preferences between panel profiles."""
import os
import re
import sys
import tempfile
from pathlib import Path

source, target = map(Path, sys.argv[1:3])
if not source.is_file() or not target.is_file():
    raise SystemExit(0)

def selected(section, line):
    if section == "[taskbar]":
        return line.startswith("apps\\") or line.startswith("size=")
    if section == "[statusnotifier]":
        return line.startswith(("showApp=", "hideApp=", "fixedApp="))
    return False

shared = {}
section = ""
for line in source.read_text(encoding="utf-8").splitlines(keepends=True):
    if re.fullmatch(r"\[[^]]+\]", line.strip()):
        section = line.strip()
    elif selected(section, line):
        shared.setdefault(section, []).append(line)

# Do not remove pins or tray settings if the source was incomplete.
if not any(line.startswith("apps\\size=") for line in shared.get("[taskbar]", [])):
    shared.pop("[taskbar]", None)
if not any(line.startswith("showApp=") for line in shared.get("[statusnotifier]", [])):
    shared.pop("[statusnotifier]", None)

result = []
section = ""
seen = set()
for line in target.read_text(encoding="utf-8").splitlines(keepends=True):
    if re.fullmatch(r"\[[^]]+\]", line.strip()):
        section = line.strip()
        result.append(line)
        if section in shared:
            result.extend(shared[section])
            seen.add(section)
    elif section not in shared or not selected(section, line):
        result.append(line)
for section, lines in shared.items():
    if section not in seen:
        result.extend(["\n", section + "\n", *lines])

# Preserve every other setting and atomically replace the target profile.
fd, temporary = tempfile.mkstemp(prefix=".panel-sync-", dir=target.parent)
try:
    with os.fdopen(fd, "w", encoding="utf-8") as output:
        output.writelines(result)
    os.chmod(temporary, target.stat().st_mode & 0o777)
    os.replace(temporary, target)
finally:
    if os.path.exists(temporary):
        os.unlink(temporary)
