
#ifndef DUPFIND_HPP
#define DUPFIND_HPP

#include <cstdint>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace dupfind
{
    namespace fs = std::filesystem;

    // Files grouped by their size.
    using FileGroups =
        std::map<std::uintmax_t, std::vector<fs::path>>;

    // Verified duplicate files grouped by SHA-256.
    using DuplicateGroups =
        std::map<std::string, std::vector<fs::path>>;

    // Scanner configuration.
    struct ScanOptions
    {
        std::uintmax_t min_size = 0;

        // Each pattern is matched as a substring
        // against the generic path string.
        std::vector<std::string> exclude_patterns;
    };

    // Calculate SHA-256 of a file.
    std::string calculate_sha256(
        const fs::path& file_path
    );

    // Compare two files byte by byte.
    bool files_are_identical(
        const fs::path& first,
        const fs::path& second
    );

    // Scan directory using default options.
    FileGroups scan_files_by_size(
        const fs::path& directory
    );

    // Scan directory using custom options.
    FileGroups scan_files_by_size(
        const fs::path& directory,
        const ScanOptions& options
    );

    // Find and verify duplicate files.
    DuplicateGroups find_duplicates(
        const FileGroups& files_by_size
    );
}

#endif
