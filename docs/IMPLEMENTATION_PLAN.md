# ThermaCAD Implementation Plan

## Phase 1: Architecture And Scaffolding

1. Define the repository layout for engine, dashboard, data, docs, and outputs.
2. Establish core domain types for hotspots, components, copper zones, fans, airflow regions, and results.
3. Add native build tooling and Python dependencies.

## Phase 2: Input Pipeline

1. Implement a lightweight JSON parser to avoid external native dependencies.
2. Implement a CSV parser for component libraries.
3. Build a config loader that merges JSON scenarios with CSV-defined components.

## Phase 3: Physics Engine

1. Create a material stamping module for heat sources, conductivity, and heat capacity.
2. Add airflow and boundary cooling field generation.
3. Implement the finite-difference transient solver.
4. Add alert generation from peak, average, and ramp behavior.

## Phase 4: FEM / Mesh Solver

1. Reuse the stamped material fields from the transient engine.
2. Implement iterative steady-state relaxation for nodal temperatures.
3. Support square and triangular-style connectivity.

## Phase 5: Optimization

1. Mark movable fans and components in the input schema.
2. Generate legal candidate positions on a configurable stride.
3. Evaluate peak temperature for each candidate.
4. Persist the best-found layout and improvement metrics.

## Phase 6: Performance Engineering

1. Parallelize transient row updates with `std::thread`.
2. Add a benchmark module that compares single-thread and multithread execution.
3. Use a scaled stress profile for meaningful throughput measurements.

## Phase 7: Dashboard And Reporting

1. Export all solver results to a dashboard-ready JSON report.
2. Build a Streamlit app for heatmaps, charts, optimization results, and alerts.
3. Add Markdown and raw JSON export from the dashboard.

## Phase 8: Polish

1. Add demo scenarios and generated sample outputs.
2. Write engineering-focused documentation and math explanation.
3. Create resume bullets and interview talking points.

