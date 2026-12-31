"""Fails when the public API and its documentation disagree.

Every `public static func` in r6/scripts/SpudUtils needs a `///` comment directly above it and a heading in docs/
holding its exact signature. Every documented signature must exist. Every native a script declares must be registered
by the plugin with the same types, and the other way round.
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
errors = []

# The engine's names for types a script declares differently.
ENGINE = {"ref<MappinSystem>": "handle:gamemappinsMappinSystem", "NewMappinID": "gameNewMappinID"}

api, declared = set(), {}
for path in sorted((ROOT / "r6/scripts/SpudUtils").rglob("*.reds")):
    owner, previous = "", ""
    for line in path.read_text(encoding="utf-8").splitlines():
        text = line.strip()
        if m := re.match(r"public (?:abstract |final )*class (\w+)", text):
            owner = m[1]
        elif m := re.match(r"native func (\w+)\((.*)\) -> (.+);", text):
            types = [ENGINE.get(t, t) for t in (p.split(":")[1].strip() for p in m[2].split(",") if p.strip())]
            declared[m[1]] = (m[3], types)
        elif m := re.match(r"public static func (\w+\(.*\) -> .+?) \{", text):
            api.add(f"{owner}.{m[1]}")
            if not previous.startswith("///"):
                errors.append(f"{path.name}: {owner}.{m[1]} has no /// comment")
        elif re.match(r"public (?!abstract|final|class|static func)", text) or text.startswith("public static func"):
            errors.append(f"{path.name}: public declaration this check cannot read: {text}")
        previous = text

documented = set()
for path in sorted((ROOT / "docs").glob("*.md")):
    documented |= set(re.findall(r"^### `(.+ -> .+)`$", path.read_text(encoding="utf-8"), re.M))

registered = {}
for path in sorted((ROOT / "plugin/src").glob("*.cpp")):
    for name, ret, params in re.findall(r'SPUDUTILS_NATIVE\((\w+), "([^"]+)"(.*)\);', path.read_text(encoding="utf-8")):
        registered[name] = (ret, re.findall(r'\{"([^"]+)",', params))

errors += [f"not documented: {s}" for s in sorted(api - documented)]
errors += [f"documented but not in the scripts: {s}" for s in sorted(documented - api)]
for name in sorted(declared.keys() | registered.keys()):
    if declared.get(name) != registered.get(name):
        errors.append(f"native {name}: script {declared.get(name)}, plugin {registered.get(name)}")

for error in errors:
    print(error)
print(f"{len(api)} public functions, {len(declared)} natives, {len(errors)} problems")
sys.exit(1 if errors or not api else 0)
