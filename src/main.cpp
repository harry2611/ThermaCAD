#include <exception>
#include <iostream>
#include <string>

#include "thermacad/Benchmark.hpp"
#include "thermacad/FEMSolver.hpp"
#include "thermacad/InputParser.hpp"
#include "thermacad/Optimizer.hpp"
#include "thermacad/Parallel.hpp"
#include "thermacad/ReportWriter.hpp"
#include "thermacad/ThermalGrid.hpp"

namespace {

void print_usage() {
    std::cout << "ThermaCAD usage:\n"
              << "  thermacad --config <path> --output <path> [--threads N]\n";
}

} // namespace

int main(int argc, char** argv) {
    try {
        std::string config_path;
        std::string output_path = "outputs/report.json";
        std::size_t thread_override = 0;

        for (int index = 1; index < argc; ++index) {
            const std::string argument = argv[index];
            if (argument == "--config" && index + 1 < argc) {
                config_path = argv[++index];
            } else if (argument == "--output" && index + 1 < argc) {
                output_path = argv[++index];
            } else if (argument == "--threads" && index + 1 < argc) {
                thread_override = static_cast<std::size_t>(std::stoul(argv[++index]));
            } else if (argument == "--help" || argument == "-h") {
                print_usage();
                return 0;
            } else {
                throw std::runtime_error("Unknown argument: " + argument);
            }
        }

        if (config_path.empty()) {
            print_usage();
            return 1;
        }

        thermacad::InputParser input_parser;
        auto simulation_case = input_parser.load_case(config_path);

        const auto requested_threads = thread_override == 0 ? simulation_case.threading.requested_threads : thread_override;
        const auto thread_count = thermacad::resolve_thread_count(requested_threads);

        thermacad::ThermalGridSimulator simulator;
        thermacad::FEMSolver fem_solver;
        thermacad::Optimizer optimizer;
        thermacad::Benchmark benchmark;
        thermacad::ReportWriter report_writer;

        const auto transient_result = simulator.run(simulation_case, thread_count);
        const auto fem_result = fem_solver.solve(simulation_case);
        const auto optimization_result = optimizer.optimize(simulation_case, simulator, thread_count);
        const auto benchmark_result = benchmark.compare(simulation_case, simulator, thread_count);

        report_writer.write_json(
            output_path,
            simulation_case,
            transient_result,
            fem_result,
            optimization_result,
            benchmark_result);

        std::cout << "ThermaCAD run complete\n";
        std::cout << "  Case: " << simulation_case.name << "\n";
        std::cout << "  Peak temperature: " << transient_result.peak_temperature << " C\n";
        std::cout << "  Average temperature: " << transient_result.average_temperature << " C\n";
        std::cout << "  Hottest cell: (" << transient_result.hottest_row << ", " << transient_result.hottest_col << ")\n";
        std::cout << "  Threads: " << thread_count << "\n";
        std::cout << "  Output: " << output_path << "\n";
        return 0;
    } catch (const std::exception& exception) {
        std::cerr << "ThermaCAD error: " << exception.what() << "\n";
        return 1;
    }
}
