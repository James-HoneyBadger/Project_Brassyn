# SPDX-License-Identifier: GPL-3.0-only
"""Measure visible Windows pointer displacement on a plain synthetic desktop.

This test measures per-step cursor response after a settling interval. It does
not measure physical USB latency, display refresh cadence, or human comfort.
All frames and results remain local to the private replay directory.
"""
import json
from pathlib import Path

WIDTH, HEIGHT, STRIDE = 1280, 720, 5120


def cursor(path):
    data = Path(path).read_bytes()
    if len(data) != STRIDE * HEIGHT:
        raise ValueError("unexpected framebuffer size")
    # Ignore icons, taskbar and screen borders. The experiment starts centered.
    bg = data[200 * STRIDE + 400 * 4:200 * STRIDE + 400 * 4 + 3]
    points = []
    for y in range(120, 660):
        row = data[y * STRIDE:(y + 1) * STRIDE]
        for x in range(320, 1160):
            if row[x * 4:x * 4 + 3] != bg:
                points.append((x, y))
    if not points:
        raise ValueError("cursor not visible on the plain desktop")
    xs, ys = zip(*points)
    if max(xs) - min(xs) > 24 or max(ys) - min(ys) > 28:
        raise ValueError("desktop not plain or pointer not uniquely isolated")
    return min(xs), min(ys)


def exercise(work, frame, move, wait):
    before = cursor(frame("pointer-start"))
    initial = before
    measurements = []
    steps = []
    for axis, magnitudes in ((0, (2, 4, 6, 7, 10, 11, 20, 32)),
                             (1, (4, 7, 11, 20))):
        for n in magnitudes:
            for sign in (1, -1):
                steps.append((sign * n, 0) if axis == 0 else (0, sign * n))
    for i, (dx, dy) in enumerate(steps):
        move(dx, dy)
        wait(.35)
        after = cursor(frame("pointer-step-" + str(i)))
        observed = [after[0] - before[0], after[1] - before[1]]
        measurements.append({"input": [dx, dy], "observed": observed})
        before = after
    result = {
        "measurements": measurements,
        "returned_to_origin": before == initial,
        "exact_linear": all(r["input"] == r["observed"] for r in measurements),
        "measurement_scope": "settled guest framebuffer cursor displacement; not physical transport latency"
    }
    (Path(work) / "mouse-trajectory.json").write_text(json.dumps(result, indent=2))
    print("Pointer trajectory:", json.dumps(result), flush=True)
    return result
