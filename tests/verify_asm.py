#!/usr/bin/env python3
"""Check direct calls do not enter the middle of another Win64 unwind region."""
from pathlib import Path
import re

root = Path(__file__).resolve().parents[1]

def expand(path):
    for number, line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
        include = re.fullmatch(r'\.include "([^"]+)"', line.strip())
        if include:
            yield from expand(path.parent / include[1])
        else:
            yield path, number, line.split("#", 1)[0].strip()

regions, calls = {}, []
owner = None
for path, number, line in expand(root / "src/main.s"):
    # Macro definitions are not functions; actual enter invocations are.
    if match := re.fullmatch(r"enter (\w+)", line):
        assert owner is None, (path, number, owner)
        owner = match[1]
    elif match := re.fullmatch(r"\.seh_proc (\w+)", line):
        owner = match[1]
    if match := re.match(r"(\w+):", line):
        regions[match[1]] = (owner, path, number)
    if match := re.fullmatch(r"call (\w+)", line):
        calls.append((match[1], path, number))
    if re.search(r"\bleave$", line) or line == ".seh_endproc":
        owner = None

for target, caller, number in calls:
    if target in regions:
        owner, path, line = regions[target]
        assert owner in (None, target), (
            f"{caller.relative_to(root)}:{number}: call {target} enters "
            f"{owner}'s unwind region at {path.relative_to(root)}:{line}"
        )
print("PASS: direct internal calls have independent leaf/non-leaf unwind boundaries")
