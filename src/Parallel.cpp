#include "thermacad/Parallel.hpp"

#include <thread>
#include <vector>

namespace thermacad {

std::size_t resolve_thread_count(const std::size_t requested_threads) {
    const auto hardware_threads = std::thread::hardware_concurrency();
    const auto fallback_threads = hardware_threads == 0 ? 4U : hardware_threads;
    return requested_threads == 0 ? static_cast<std::size_t>(fallback_threads) : requested_threads;
}

void parallel_for_rows(
    const std::size_t rows,
    const std::size_t requested_threads,
    const std::function<void(std::size_t start_row, std::size_t end_row)>& worker) {
    const auto thread_count = std::min(rows == 0 ? 1U : rows, resolve_thread_count(requested_threads));
    if (thread_count <= 1 || rows <= 1) {
        worker(0, rows);
        return;
    }

    std::vector<std::thread> threads;
    threads.reserve(thread_count);

    const auto base_chunk = rows / thread_count;
    const auto remainder = rows % thread_count;

    std::size_t start = 0;
    for (std::size_t index = 0; index < thread_count; ++index) {
        const auto extra = index < remainder ? 1U : 0U;
        const auto end = start + base_chunk + extra;
        threads.emplace_back(worker, start, end);
        start = end;
    }

    for (auto& thread : threads) {
        thread.join();
    }
}

} // namespace thermacad
