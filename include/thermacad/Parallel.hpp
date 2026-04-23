#pragma once

#include <cstddef>
#include <functional>

namespace thermacad {

std::size_t resolve_thread_count(std::size_t requested_threads);
void parallel_for_rows(
    std::size_t rows,
    std::size_t requested_threads,
    const std::function<void(std::size_t start_row, std::size_t end_row)>& worker);

} // namespace thermacad

