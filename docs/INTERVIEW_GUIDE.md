# Interview Explanation

## 1. What Is ThermaCAD?

ThermaCAD is a simplified Cadence-style thermal engineering platform. It models how heat moves across chip and PCB grids, approximates cooling from fans and airflow, solves a steady-state mesh view of the system, and explores layout changes to reduce peak temperature.

## 2. Why C++ For The Backend?

I used C++17 because the core simulation is numerically intensive and benefits from deterministic memory control, strong type modeling, and native multithreading with `std::thread`. That makes it a good fit for repeated grid updates and benchmark instrumentation.

## 3. How Does The Transient Solver Work?

The board is represented as a 2D grid. Each time step updates every cell with:

- a diffusion term from neighboring cells
- a source term from hotspots and powered components
- a cooling term from boundary and airflow conditions
- an advection-style term from velocity zones and fans

This gives a practical approximation of transient heat spread without requiring a full CFD solver.

## 4. How Did You Model PCB And Cooling Effects?

PCB components stamp power density and thermal mass into rectangular regions. Copper zones increase local conductivity. Fans create directional cooling fields with configurable radius and angle. Velocity zones approximate airflow corridors through the enclosure.

## 5. What Does The FEM Module Do?

The FEM-style module solves a steady-state nodal temperature field using iterative relaxation. Square mode uses orthogonal neighbors, and triangular mode adds diagonal coupling. It gives a second thermal view that complements the transient solver.

## 6. How Did You Handle Optimization?

I added an optimization pass that evaluates candidate locations for movable fans and components. For each candidate, the engine reruns a reduced transient simulation and records the resulting peak temperature. The best layout is returned in the output report.

## 7. How Did You Approach Performance?

The transient solver parallelizes row ranges with `std::thread`. I also added a benchmark module that compares single-thread and multithread execution on a scaled stress profile so the runtime comparison reflects real compute load rather than tiny demo-grid overhead.

## 8. What Would You Improve Next?

- Replace the simple airflow approximation with a more accurate pressure/velocity model
- Add layered package materials and heatsink stacks
- Introduce sparse matrix solvers for larger steady-state meshes
- Expand optimization from brute-force placement search to heuristic or evolutionary methods

