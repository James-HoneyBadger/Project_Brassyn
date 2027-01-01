# SPDX-License-Identifier: GPL-3.0-only
"""Create a new, disposable Windows 2000 user hive with linear mouse motion."""
import argparse
from pathlib import Path
import hashlib
import hivex

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    assert args.source.is_file() and not args.output.exists()
    original = hashlib.sha256(args.source.read_bytes()).hexdigest()
    h = hivex.Hivex(str(args.source), write=True)
    mouse = h.node_get_child(h.node_get_child(h.root(), "Control Panel"), "Mouse")
    speed = h.node_get_value(mouse, "MouseSpeed")
    assert h.value_value(speed) == (1, "1\0".encode("utf-16le")), "unexpected mouse baseline"
    before = {h.value_key(v): h.value_value(v) for v in h.node_values(mouse)}
    h.node_set_value(mouse, dict(key="MouseSpeed", t=1, value="0\0".encode("utf-16le")))
    h.commit(str(args.output))
    r = hivex.Hivex(str(args.output))
    mouse = r.node_get_child(r.node_get_child(r.root(), "Control Panel"), "Mouse")
    after = {r.value_key(v): r.value_value(v) for v in r.node_values(mouse)}
    before["MouseSpeed"] = (1, "0\0".encode("utf-16le"))
    assert after == before
    assert hashlib.sha256(args.source.read_bytes()).hexdigest() == original
    print("Verified MouseSpeed=0 only; original hive unchanged", flush=True)

if __name__ == "__main__":
    main()
