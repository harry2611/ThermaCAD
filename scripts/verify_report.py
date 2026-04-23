#!/usr/bin/env python3

import json
import sys
from pathlib import Path


def main() -> int:
    if len(sys.argv) != 2:
        print("usage: verify_report.py <report.json>")
        return 1

    report_path = Path(sys.argv[1])
    if not report_path.exists():
        print(f"missing report: {report_path}")
        return 1

    report = json.loads(report_path.read_text())
    required_top_level = [
        "name",
        "input",
        "summary",
        "time_series",
        "snapshots",
        "fem",
        "optimization",
        "benchmark",
    ]
    for key in required_top_level:
        if key not in report:
            raise SystemExit(f"missing key: {key}")

    peak_series = report["time_series"]["peak_temperature"]
    if not peak_series:
        raise SystemExit("peak_temperature series is empty")

    snapshots = report["snapshots"]
    if not snapshots:
        raise SystemExit("snapshots are empty")

    print(
        f"report ok: {report['name']} | peak={report['summary']['peak_temperature']:.2f} C | "
        f"snapshots={len(snapshots)}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

