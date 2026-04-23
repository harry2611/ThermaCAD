from __future__ import annotations

import json
import subprocess
from pathlib import Path
from typing import Any

import matplotlib.pyplot as plt
import streamlit as st


ROOT = Path(__file__).resolve().parents[1]
BUILD_BINARY = ROOT / "build" / "thermacad"
CONFIG_DIR = ROOT / "data" / "configs"
OUTPUT_DIR = ROOT / "outputs"


def load_report(report_path: Path) -> dict[str, Any]:
    return json.loads(report_path.read_text())


def discover_reports() -> list[Path]:
    return sorted(OUTPUT_DIR.glob("*.json"))


def discover_configs() -> list[Path]:
    return sorted(CONFIG_DIR.glob("*.json"))


def run_engine(config_path: Path, output_path: Path, threads: int) -> tuple[bool, str]:
    if not BUILD_BINARY.exists():
        return False, "Native engine not found. Build it first with `make`."

    command = [
        str(BUILD_BINARY),
        "--config",
        str(config_path),
        "--output",
        str(output_path),
        "--threads",
        str(threads),
    ]
    completed = subprocess.run(command, capture_output=True, text=True, cwd=ROOT)
    output = completed.stdout.strip() or completed.stderr.strip()
    return completed.returncode == 0, output


def render_heatmap(snapshot: dict[str, Any], fans: list[dict[str, Any]]) -> None:
    figure, axis = plt.subplots(figsize=(6.8, 5.2))
    matrix = snapshot["temperature"]
    image = axis.imshow(matrix, cmap="inferno", origin="lower")
    axis.set_title(f"Temperature Heatmap at Step {snapshot['step']}")
    axis.set_xlabel("Column")
    axis.set_ylabel("Row")

    for fan in fans:
        axis.scatter(fan["col"], fan["row"], color="cyan", edgecolors="black", s=70, marker="o")
        axis.annotate(fan["name"], (fan["col"] + 0.5, fan["row"] + 0.5), color="white", fontsize=8)

    figure.colorbar(image, ax=axis, label="Temperature (C)")
    st.pyplot(figure)


def render_time_series(report: dict[str, Any]) -> None:
    figure, axis = plt.subplots(figsize=(7.2, 4.2))
    times = report["time_series"]["time"]
    peak = report["time_series"]["peak_temperature"]
    average = report["time_series"]["average_temperature"]
    axis.plot(times, peak, label="Peak Temperature", linewidth=2.2, color="#d9480f")
    axis.plot(times, average, label="Average Temperature", linewidth=2.0, color="#1c7ed6")
    axis.set_title("Temperature vs Time")
    axis.set_xlabel("Time")
    axis.set_ylabel("Temperature (C)")
    axis.grid(alpha=0.25)
    axis.legend()
    st.pyplot(figure)


def render_fem_heatmap(report: dict[str, Any]) -> None:
    fem = report["fem"]
    if not fem.get("enabled"):
        st.info("FEM mesh solve was disabled for this case.")
        return

    figure, axis = plt.subplots(figsize=(6.8, 5.2))
    image = axis.imshow(fem["node_temperatures"], cmap="magma", origin="lower")
    axis.set_title(f"Steady-State FEM Mesh ({fem['mesh_type'].title()})")
    axis.set_xlabel("Column")
    axis.set_ylabel("Row")
    figure.colorbar(image, ax=axis, label="Temperature (C)")
    st.pyplot(figure)


def build_markdown_summary(report: dict[str, Any]) -> str:
    summary = report["summary"]
    benchmark = report["benchmark"]
    optimization = report["optimization"]
    return "\n".join(
        [
            f"# ThermaCAD Report: {report['name']}",
            "",
            "## Summary",
            f"- Peak temperature: {summary['peak_temperature']:.2f} C",
            f"- Average temperature: {summary['average_temperature']:.2f} C",
            f"- Minimum temperature: {summary['minimum_temperature']:.2f} C",
            f"- Hottest cell: ({int(summary['hottest_cell']['row'])}, {int(summary['hottest_cell']['col'])})",
            "",
            "## Alerts",
            *[f"- {alert}" for alert in summary["alerts"]],
            "",
            "## Optimization",
            f"- Enabled: {optimization['enabled']}",
            f"- Baseline peak: {optimization['baseline_peak']:.2f} C",
            f"- Optimized peak: {optimization['optimized_peak']:.2f} C",
            f"- Improvement: {optimization['improvement']:.2f} C",
            "",
            "## Performance",
            f"- Single-thread runtime: {benchmark['single_thread_ms']:.2f} ms",
            f"- Multi-thread runtime: {benchmark['multi_thread_ms']:.2f} ms",
            f"- Speedup: {benchmark['speedup']:.2f}x",
        ]
    )


def main() -> None:
    st.set_page_config(page_title="ThermaCAD Dashboard", layout="wide")
    st.title("ThermaCAD")
    st.caption("Multi-physics thermal and cooling simulation platform")

    configs = discover_configs()
    reports = discover_reports()

    with st.sidebar:
        st.header("Run Controls")
        config_labels = {config.name: config for config in configs}
        selected_config_name = st.selectbox("Simulation config", list(config_labels.keys()))
        threads = st.slider("Threads", min_value=1, max_value=16, value=4)
        output_name = st.text_input("Output report", value="full_system_report.json")
        run_clicked = st.button("Run Simulation", use_container_width=True)

        st.header("Inspect Report")
        report_labels = {report.name: report for report in discover_reports()}
        selected_report_name = st.selectbox(
            "Available reports",
            list(report_labels.keys()) if report_labels else ["No reports yet"],
        )

    if run_clicked:
        config_path = config_labels[selected_config_name]
        output_path = OUTPUT_DIR / output_name
        ok, output = run_engine(config_path, output_path, threads)
        if ok:
            st.success(output)
            reports = discover_reports()
        else:
            st.error(output)

    if not reports:
        st.info("No simulation reports found yet. Build the engine with `make`, then run a case from the sidebar.")
        st.code("make && ./build/thermacad --config data/configs/full_system_demo.json --output outputs/full_system_report.json --threads 4")
        return

    selected_report_path = (OUTPUT_DIR / selected_report_name) if selected_report_name != "No reports yet" else reports[-1]
    if not selected_report_path.exists():
        selected_report_path = reports[-1]

    report = load_report(selected_report_path)
    summary = report["summary"]
    benchmark = report["benchmark"]
    optimization = report["optimization"]
    fans = report["input"]["cooling"]["fans"]

    metric_columns = st.columns(4)
    metric_columns[0].metric("Peak Temperature", f"{summary['peak_temperature']:.2f} C")
    metric_columns[1].metric("Average Temperature", f"{summary['average_temperature']:.2f} C")
    metric_columns[2].metric("Thread Speedup", f"{benchmark['speedup']:.2f}x")
    metric_columns[3].metric("Optimization Gain", f"{optimization['improvement']:.2f} C")

    left, right = st.columns([1.25, 1.0])
    with left:
        snapshots = report["snapshots"]
        snapshot_index = st.slider("Snapshot", min_value=0, max_value=len(snapshots) - 1, value=len(snapshots) - 1)
        render_heatmap(snapshots[snapshot_index], fans)
    with right:
        st.subheader("Hotspot Alerts")
        for alert in summary["alerts"]:
            st.warning(alert)

        st.subheader("Layout Recommendation")
        if optimization["chosen_layout"]:
            for placement in optimization["chosen_layout"]:
                st.write(
                    f"{placement['target_type'].title()} `{placement['target_name']}` -> "
                    f"({int(placement['row'])}, {int(placement['col'])}) "
                    f"| peak {placement['peak_temperature']:.2f} C"
                )
        else:
            st.info("No optimized placements were produced for this report.")

    series_tab, fem_tab, raw_tab = st.tabs(["Transient", "FEM Mesh", "Export"])
    with series_tab:
        render_time_series(report)
    with fem_tab:
        render_fem_heatmap(report)
    with raw_tab:
        markdown_summary = build_markdown_summary(report)
        st.download_button(
            label="Download Markdown Report",
            data=markdown_summary,
            file_name=f"{report['name']}_summary.md",
            mime="text/markdown",
        )
        st.download_button(
            label="Download Raw JSON",
            data=json.dumps(report, indent=2),
            file_name=f"{report['name']}.json",
            mime="application/json",
        )
        st.code(markdown_summary, language="markdown")


if __name__ == "__main__":
    main()
