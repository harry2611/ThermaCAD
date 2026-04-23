# ThermaCAD Sample Outputs

The following reports were generated from the included demo configurations in `data/configs/`.

## 1. `chip_demo`

- Peak temperature: `89.53 C`
- Average temperature: `27.54 C`
- Hottest cell: `(21, 19)`
- Benchmark speedup: `0.94x`

Interpretation:
This case emphasizes localized silicon hotspots. The transient solver shows strong concentration near the GPU cluster, while the square-mesh FEM pass produces a smoother steady-state distribution.

## 2. `pcb_demo`

- Peak temperature: `51.36 C`
- Average temperature: `25.83 C`
- Hottest cell: `(20, 23)`
- Benchmark speedup: `0.86x`

Interpretation:
This board-focused case demonstrates how copper planes flatten thermal gradients and keep the peak significantly below the chip-focused case.

## 3. `full_system_demo`

- Peak temperature: `84.55 C`
- Average temperature: `27.22 C`
- Hottest cell: `(19, 25)`
- Optimization improvement: `11.47 C`
- Benchmark speedup: `1.07x`

Interpretation:
This combined scenario exercises all major modules. The optimizer finds a better movable fan/component layout that reduces the peak temperature by more than `11 C`, and the multithreaded stress benchmark slightly outperforms the single-thread path on the scaled workload.

## Example Alert Set

- `Critical hotspot threshold exceeded: peak temperature is more than 55 C above ambient.`
- `Thermal ramp is steep; peak temperature rose by more than 25 C during the transient.`

## Files Produced

- `outputs/chip_demo_report.json`
- `outputs/pcb_demo_report.json`
- `outputs/full_system_report.json`

