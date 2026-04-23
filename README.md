# ThermaCAD

ThermaCAD is a production-style thermal and cooling simulation platform for chip and PCB systems. It combines a C++17 simulation engine with a Python Streamlit dashboard to model transient heat diffusion, PCB conduction, airflow-assisted cooling, steady-state mesh solving, layout optimization, and runtime benchmarking.

## Why This Project Stands Out

- Native C++17 engine with object-oriented module boundaries
- Multithreaded transient solver using `std::thread`
- Mixed-input workflow with JSON scenarios and CSV component libraries
- Engineering dashboard with heatmaps, transient charts, hotspot alerts, and report export
- Optimization workflow for movable fans and components
- FEM-style steady-state mesh solver for board/package node temperatures

## Feature Set

### 1. Chip Thermal Grid Simulation
- Models the chip/package as a 2D matrix grid
- Supports multiple hotspots with independent radius and power levels
- Simulates transient heat diffusion with a finite-difference time stepping scheme

### 2. PCB Thermal Model
- Places components on a board as rectangular regions with custom power density
- Applies copper zones with higher conductivity multipliers
- Tracks board-level spreading and thermal accumulation

### 3. Cooling / Airflow Approximation
- Adds fans with direction, strength, and radius of influence
- Applies boundary cooling to represent enclosure and ambient exchange
- Uses velocity zones to approximate convective heat removal

### 4. FEM / Mesh Engine
- Solves a steady-state nodal temperature field over square or triangular-style meshes
- Uses iterative relaxation over node neighborhoods

### 5. Optimization Module
- Evaluates movable fan and component placements
- Searches candidate grid positions to reduce peak temperature
- Produces best-found placement recommendations

### 6. Performance Engineering
- Runs the transient solver in single-threaded and multithreaded modes
- Reports runtime and speedup using a scaled benchmark stress profile

### 7. Dashboard
- Heatmap visualization of transient snapshots
- Temperature-vs-time charts
- Hotspot alert panel
- JSON and Markdown report export

## Tech Stack

- C++17
- `std::thread`
- Python 3
- Streamlit
- matplotlib
- JSON + CSV inputs

## Project Structure

```text
ThermaCAD/
├── Makefile
├── README.md
├── requirements.txt
├── dashboard/
│   └── app.py
├── data/
│   ├── components/
│   │   └── demo_components.csv
│   └── configs/
│       ├── chip_demo.json
│       ├── pcb_demo.json
│       └── full_system_demo.json
├── docs/
│   ├── IMPLEMENTATION_PLAN.md
│   ├── INTERVIEW_GUIDE.md
│   ├── RESUME_BULLETS.md
│   └── SAMPLE_OUTPUTS.md
├── include/thermacad/
│   ├── Benchmark.hpp
│   ├── CoolingModel.hpp
│   ├── CsvParser.hpp
│   ├── FEMSolver.hpp
│   ├── InputParser.hpp
│   ├── Json.hpp
│   ├── Optimizer.hpp
│   ├── Parallel.hpp
│   ├── PCBModel.hpp
│   ├── ReportWriter.hpp
│   ├── ThermalGrid.hpp
│   └── Types.hpp
├── outputs/
├── scripts/
│   ├── run_demo.sh
│   └── verify_report.py
└── src/
    ├── Benchmark.cpp
    ├── CoolingModel.cpp
    ├── CsvParser.cpp
    ├── FEMSolver.cpp
    ├── InputParser.cpp
    ├── Json.cpp
    ├── PCBModel.cpp
    ├── Parallel.cpp
    ├── ReportWriter.cpp
    ├── ThermalGrid.cpp
    └── main.cpp
```

## Build And Run

### Build the C++ engine

```bash
make
```

### Run the full demo

```bash
./build/thermacad --config data/configs/full_system_demo.json --output outputs/full_system_report.json --threads 4
```

### Verify the generated report

```bash
python3 scripts/verify_report.py outputs/full_system_report.json
```

### Launch the dashboard

```bash
pip install -r requirements.txt
streamlit run dashboard/app.py
```

## Simulation Math

### Transient Heat Equation

ThermaCAD uses a simplified transient heat balance:

```text
∂T/∂t = αk∇²T + Q/C - h(T - Tamb) - v · ∇T
```

Where:

- `T` is temperature
- `α` is the diffusion scaling factor
- `k` is the local conductivity multiplier
- `Q` is local power input from hotspots and components
- `C` is local heat capacity
- `h` is cooling strength
- `Tamb` is ambient temperature
- `v` is the airflow velocity vector

### Finite Difference Update

For each cell `(i, j)`:

```text
T(i,j)^(n+1) = T(i,j)^n + Δt [ αkL + Q/C + A - h(T - Tamb) ]
```

Where:

- `L` is the 5-point Laplacian:

```text
L = T(i-1,j) + T(i+1,j) + T(i,j-1) + T(i,j+1) - 4T(i,j)
```

- `A` is a directional advection approximation driven by fan and airflow velocity fields

### FEM / Mesh Solve

The steady-state mesh module iteratively relaxes node temperatures using weighted neighbor contributions:

```text
Tnode = (Σ w_neighbor T_neighbor + hTamb + source) / (Σ w_neighbor + h)
```

Square meshes use orthogonal neighbors, while triangular mode adds diagonal coupling to approximate triangular cell connectivity.

## Architecture Notes

The project follows single-responsibility module boundaries:

- `InputParser`: scenario ingestion from JSON and CSV
- `PCBModel`: material and heat source stamping
- `CoolingModel`: cooling coefficient and airflow field creation
- `ThermalGridSimulator`: transient finite-difference engine
- `FEMSolver`: steady-state node solve
- `Optimizer`: placement search
- `Benchmark`: single-thread vs multithread stress comparison
- `ReportWriter`: dashboard-ready JSON output

This separation keeps the engine open for extension without tightly coupling parsing, physics, reporting, and UI concerns.

## Sample Results

Real outputs generated from the included demo cases:

| Scenario | Peak Temp | Avg Temp | Optimization Gain | Benchmark Speedup |
| --- | ---: | ---: | ---: | ---: |
| `chip_demo` | 89.53 C | 27.54 C | 0.00 C | 0.94x |
| `pcb_demo` | 51.36 C | 25.83 C | 0.00 C | 0.86x |
| `full_system_demo` | 84.55 C | 27.22 C | 11.47 C | 1.07x |

See [docs/SAMPLE_OUTPUTS.md](docs/SAMPLE_OUTPUTS.md) for a fuller write-up.

## Example CLI Output

```text
ThermaCAD run complete
  Case: full_system_demo
  Peak temperature: 84.5469 C
  Average temperature: 27.2212 C
  Hottest cell: (19, 25)
  Threads: 4
  Output: outputs/full_system_report.json
```

## Suggested Future Extensions

- Layered package modeling for silicon, TIM, spreader, and heatsink stacks
- More physically accurate CFD coupling
- Sparse linear algebra for larger FEM solves
- Genetic algorithms or simulated annealing for layout optimization
- REST service wrapper for cloud-scale parameter sweeps

