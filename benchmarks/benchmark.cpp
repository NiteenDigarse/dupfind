
#include "dupfind.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using Clock = std::chrono::steady_clock;

namespace {

constexpr std::size_t BUFFER_SIZE = 64 * 1024;
constexpr int BENCHMARK_RUNS = 3;

struct BenchmarkResult {
    double scan_time_ms = 0.0;
    double detection_time_ms = 0.0;
    double total_time_ms = 0.0;

    std::size_t files = 0;
    std::size_t duplicate_groups = 0;
    std::size_t duplicate_files = 0;

    std::uintmax_t total_bytes = 0;
    std::uintmax_t reclaimable_bytes = 0;
};

struct Dataset {
    std::string name;
    std::vector<std::size_t> group_sizes;
    std::size_t copies_per_group = 2;
};

class TemporaryDirectory {
public:
    explicit TemporaryDirectory(const fs::path& path)
        : path_(path) {
        fs::create_directories(path_);
    }

    ~TemporaryDirectory() {
        std::error_code ec;
        fs::remove_all(path_, ec);
    }

    const fs::path& path() const {
        return path_;
    }

private:
    fs::path path_;
};

void write_test_file(
    const fs::path& path,
    std::size_t file_size,
    std::uint64_t seed
) {
    std::ofstream output(path, std::ios::binary);

    if (!output) {
        throw std::runtime_error(
            "Cannot create benchmark file: " + path.string()
        );
    }

    std::array<char, BUFFER_SIZE> buffer{};

    std::uint64_t state = seed;

    std::size_t remaining = file_size;

    while (remaining > 0) {
        const std::size_t chunk_size =
            std::min(remaining, buffer.size());

        for (std::size_t i = 0; i < chunk_size; ++i) {
            state ^= state >> 12;
            state ^= state << 25;
            state ^= state >> 27;

            buffer[i] = static_cast<char>(
                (state * 2685821657736338717ULL) >> 32
            );
        }

        output.write(
            buffer.data(),
            static_cast<std::streamsize>(chunk_size)
        );

        if (!output) {
            throw std::runtime_error(
                "Failed writing benchmark file: " + path.string()
            );
        }

        remaining -= chunk_size;
    }

    output.close();

    if (!output) {
        throw std::runtime_error(
            "Failed closing benchmark file: " + path.string()
        );
    }
}

void create_dataset(
    const fs::path& root,
    const Dataset& dataset
) {
    fs::create_directories(root);

    std::size_t group_number = 0;

    for (const std::size_t file_size : dataset.group_sizes) {
        const fs::path group_directory =
            root / ("group_" + std::to_string(group_number));

        fs::create_directories(group_directory);

        const fs::path original =
            group_directory / "original.bin";

        write_test_file(
            original,
            file_size,
            1234567ULL + group_number
        );

        for (
            std::size_t copy_number = 1;
            copy_number < dataset.copies_per_group;
            ++copy_number
        ) {
            const fs::path copy =
                group_directory /
                ("copy_" + std::to_string(copy_number) + ".bin");

            fs::copy_file(
                original,
                copy,
                fs::copy_options::overwrite_existing
            );
        }

        ++group_number;
    }
}

std::size_t count_files(
    const dupfind::FileGroups& files
) {
    std::size_t count = 0;

    for (const auto& [size, paths] : files) {
        (void)size;
        count += paths.size();
    }

    return count;
}

std::uintmax_t count_total_bytes(
    const dupfind::FileGroups& files
) {
    std::uintmax_t total = 0;

    for (const auto& [size, paths] : files) {
        total += size * paths.size();
    }

    return total;
}

BenchmarkResult run_benchmark(
    const fs::path& root
) {
    BenchmarkResult result;

    // Phase 1: Directory traversal and file-size grouping.
    const auto scan_start = Clock::now();

    const dupfind::FileGroups files =
        dupfind::scan_files_by_size(root);

    const auto scan_end = Clock::now();

    result.scan_time_ms =
        std::chrono::duration<double, std::milli>(
            scan_end - scan_start
        ).count();

    result.files = count_files(files);
    result.total_bytes = count_total_bytes(files);

    // Phase 2: Hashing and duplicate verification.
    const auto detection_start = Clock::now();

    const dupfind::DuplicateGroups duplicates =
        dupfind::find_duplicates(files);

    const auto detection_end = Clock::now();

    result.detection_time_ms =
        std::chrono::duration<double, std::milli>(
            detection_end - detection_start
        ).count();

    result.total_time_ms =
        result.scan_time_ms + result.detection_time_ms;

    // Phase 3: Calculate duplicate statistics.
    for (const auto& [hash, paths] : duplicates) {
        (void)hash;

        if (paths.size() < 2) {
            continue;
        }

        ++result.duplicate_groups;
        result.duplicate_files += paths.size();

        const std::uintmax_t file_size =
            fs::file_size(paths.front());

        result.reclaimable_bytes +=
            file_size * (paths.size() - 1);
    }

    return result;
}

double average(
    const std::vector<double>& values
) {
    return std::accumulate(
        values.begin(),
        values.end(),
        0.0
    ) / values.size();
}

double minimum(
    const std::vector<double>& values
) {
    return *std::min_element(
        values.begin(),
        values.end()
    );
}

double maximum(
    const std::vector<double>& values
) {
    return *std::max_element(
        values.begin(),
        values.end()
    );
}

std::string format_bytes(std::uintmax_t bytes) {
    constexpr double KIB = 1024.0;
    constexpr double MIB = KIB * 1024.0;
    constexpr double GIB = MIB * 1024.0;

    std::ostringstream output;

    output << std::fixed << std::setprecision(2);

    if (bytes >= static_cast<std::uintmax_t>(GIB)) {
        output << bytes / GIB << " GiB";
    } else if (bytes >= static_cast<std::uintmax_t>(MIB)) {
        output << bytes / MIB << " MiB";
    } else if (bytes >= static_cast<std::uintmax_t>(KIB)) {
        output << bytes / KIB << " KiB";
    } else {
        output << bytes << " B";
    }

    return output.str();
}

void print_result(
    const Dataset& dataset,
    const BenchmarkResult& result,
    int run_number
) {
    std::cout
        << "\nRun " << run_number
        << " - " << dataset.name << '\n';

    std::cout
        << "Files discovered       : "
        << result.files << '\n';

    std::cout
        << "Total dataset size     : "
        << format_bytes(result.total_bytes) << '\n';

    std::cout
        << "Scan time              : "
        << result.scan_time_ms << " ms\n";

    std::cout
        << "Duplicate detection    : "
        << result.detection_time_ms << " ms\n";

    std::cout
        << "Total processing time  : "
        << result.total_time_ms << " ms\n";

    std::cout
        << "Duplicate groups       : "
        << result.duplicate_groups << '\n';

    std::cout
        << "Files in duplicate sets: "
        << result.duplicate_files << '\n';

    std::cout
        << "Recoverable space      : "
        << format_bytes(result.reclaimable_bytes)
        << '\n';
}

void run_scenario(
    const fs::path& root,
    const Dataset& dataset
) {
    std::cout
        << "\n========================================\n"
        << "BENCHMARK: " << dataset.name << '\n'
        << "========================================\n";

    const fs::path dataset_path = root / dataset.name;

    // Dataset creation is intentionally outside timed measurements.
    create_dataset(dataset_path, dataset);

    std::vector<double> scan_times;
    std::vector<double> detection_times;
    std::vector<double> total_times;

    BenchmarkResult last_result;

    for (int run = 1; run <= BENCHMARK_RUNS; ++run) {
        const BenchmarkResult result =
            run_benchmark(dataset_path);

        print_result(dataset, result, run);

        scan_times.push_back(result.scan_time_ms);
        detection_times.push_back(result.detection_time_ms);
        total_times.push_back(result.total_time_ms);

        last_result = result;
    }

    const std::size_t expected_files =
        dataset.group_sizes.size() * dataset.copies_per_group;

    const std::size_t expected_groups =
        dataset.group_sizes.size();

    const std::size_t expected_duplicate_files =
        expected_files;

    if (
        last_result.files != expected_files ||
        last_result.duplicate_groups != expected_groups ||
        last_result.duplicate_files != expected_duplicate_files
    ) {
        throw std::runtime_error(
            "Benchmark correctness validation failed for: " +
            dataset.name
        );
    }

    std::cout
        << "\n--- AVERAGE RESULTS (" << BENCHMARK_RUNS
        << " runs) ---\n";

    std::cout
        << "Average scan time       : "
        << average(scan_times) << " ms\n";

    std::cout
        << "Average detection time  : "
        << average(detection_times) << " ms\n";

    std::cout
        << "Average total time      : "
        << average(total_times) << " ms\n";

    std::cout
        << "Minimum total time      : "
        << minimum(total_times) << " ms\n";

    std::cout
        << "Maximum total time      : "
        << maximum(total_times) << " ms\n";

    std::cout
        << "Correctness validation  : PASSED\n";
}

} // namespace

int main() {
    try {
        std::cout
            << "========================================\n"
            << "DUPFIND PERFORMANCE BENCHMARK\n"
            << "Version: " << DUPFIND_VERSION << '\n'
            << "Runs per scenario: " << BENCHMARK_RUNS << '\n'
            << "========================================\n";

        const auto timestamp =
            Clock::now().time_since_epoch().count();

        const fs::path temporary_root =
            fs::temp_directory_path() /
            ("dupfind_benchmark_" + std::to_string(timestamp));

        TemporaryDirectory temporary_directory(temporary_root);

        const std::vector<Dataset> datasets = {
            {
                "small_files",
                std::vector<std::size_t>(100, 4 * 1024),
                5
            },
            {
                "large_files",
                std::vector<std::size_t>(6, 8 * 1024 * 1024),
                2
            },
            {
                "mixed_files",
                {
                    1 * 1024,
                    1 * 1024,
                    1 * 1024,
                    4 * 1024,
                    4 * 1024,
                    4 * 1024,
                    16 * 1024,
                    16 * 1024,
                    16 * 1024,
                    64 * 1024,
                    64 * 1024,
                    64 * 1024,
                    256 * 1024,
                    256 * 1024,
                    256 * 1024
                },
                10
            }
        };

        for (const Dataset& dataset : datasets) {
            run_scenario(
                temporary_directory.path(),
                dataset
            );
        }

        std::cout
            << "\n========================================\n"
            << "ALL BENCHMARKS COMPLETED SUCCESSFULLY\n"
            << "Correctness validation: PASSED\n"
            << "========================================\n";

        std::cout
            << "Temporary benchmark files will be removed.\n";

        return 0;
    }
    catch (const std::exception& exception) {
        std::cerr
            << "\nBENCHMARK ERROR: "
            << exception.what()
            << '\n';

        return 1;
    }
}
