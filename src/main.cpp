#include "dupfind.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <memory>
#include <stdexcept>
#include <sstream>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include <openssl/evp.h>

namespace dupfind
{
    namespace
    {
        constexpr std::size_t BUFFER_SIZE = 64 * 1024;

        void print_warning(
            const fs::path& path,
            const std::string& message,
            const std::error_code& ec
        )
        {
            std::cerr
                << "Warning: "
                << message
                << ": "
                << path.string()
                << " ("
                << ec.message()
                << ")\n";
        }

        void print_warning(
            const fs::path& path,
            const std::string& message
        )
        {
            std::cerr
                << "Warning: "
                << message
                << ": "
                << path.string()
                << '\n';
        }

        // Metadata checks are best-effort protection against files changing
        // while they are being read. They cannot detect every possible race.
        struct FileSnapshot
        {
            std::uintmax_t size;
            fs::file_time_type last_write_time;
        };

        FileSnapshot get_file_snapshot(const fs::path& path)
        {
            std::error_code ec;

            const std::uintmax_t size = fs::file_size(path, ec);
            if (ec)
            {
                throw std::runtime_error(
                    "Cannot inspect file size: " + path.string() +
                    " (" + ec.message() + ")"
                );
            }

            const fs::file_time_type write_time =
                fs::last_write_time(path, ec);

            if (ec)
            {
                throw std::runtime_error(
                    "Cannot inspect file modification time: " +
                    path.string() + " (" + ec.message() + ")"
                );
            }

            return {size, write_time};
        }

        bool same_snapshot(
            const FileSnapshot& first,
            const FileSnapshot& second
        )
        {
            return first.size == second.size &&
                   first.last_write_time == second.last_write_time;
        }

        bool is_excluded(
            const fs::path& path,
            const ScanOptions& options
        )
        {
            const std::string path_string = path.generic_string();

            for (const auto& pattern : options.exclude_patterns)
            {
                if (!pattern.empty() &&
                    path_string.find(pattern) != std::string::npos)
                {
                    return true;
                }
            }

            return false;
        }
    }

    // --------------------------------------------------
    // SHA-256 HASHING
    // --------------------------------------------------

    std::string calculate_sha256(const fs::path& file_path)
    {
        const FileSnapshot snapshot_before =
            get_file_snapshot(file_path);

        std::ifstream file(file_path, std::ios::binary);

        if (!file.is_open())
        {
            throw std::runtime_error(
                "Cannot open file for hashing: " + file_path.string()
            );
        }

        using EVPContext = std::unique_ptr<
            EVP_MD_CTX,
            decltype(&EVP_MD_CTX_free)
        >;

        EVPContext context(EVP_MD_CTX_new(), EVP_MD_CTX_free);

        if (!context)
        {
            throw std::runtime_error(
                "Failed to create SHA-256 context"
            );
        }

        if (EVP_DigestInit_ex(
                context.get(),
                EVP_sha256(),
                nullptr) != 1)
        {
            throw std::runtime_error(
                "Failed to initialize SHA-256"
            );
        }

        std::array<unsigned char, BUFFER_SIZE> buffer{};

        while (true)
        {
            file.read(
                reinterpret_cast<char*>(buffer.data()),
                static_cast<std::streamsize>(buffer.size())
            );

            const std::streamsize bytes_read = file.gcount();

            if (bytes_read > 0)
            {
                if (EVP_DigestUpdate(
                        context.get(),
                        buffer.data(),
                        static_cast<std::size_t>(bytes_read)) != 1)
                {
                    throw std::runtime_error(
                        "Failed to update SHA-256"
                    );
                }
            }

            // badbit must be checked before eofbit. A stream can have more
            // than one state bit set, and an I/O error must not be hidden.
            if (file.bad())
            {
                throw std::runtime_error(
                    "I/O error while reading file: " + file_path.string()
                );
            }

            if (file.eof())
            {
                break;
            }

            if (file.fail())
            {
                throw std::runtime_error(
                    "Unexpected read failure: " + file_path.string()
                );
            }
        }

        std::array<unsigned char, EVP_MAX_MD_SIZE> digest{};
        unsigned int digest_length = 0;

        if (EVP_DigestFinal_ex(
                context.get(),
                digest.data(),
                &digest_length) != 1)
        {
            throw std::runtime_error(
                "Failed to finalize SHA-256"
            );
        }

        const FileSnapshot snapshot_after =
            get_file_snapshot(file_path);

        if (!same_snapshot(snapshot_before, snapshot_after))
        {
            throw std::runtime_error(
                "File changed while it was being hashed: " +
                file_path.string()
            );
        }

        constexpr char hex_chars[] = "0123456789abcdef";

        std::string hex_digest;
        hex_digest.reserve(digest_length * 2);

        for (unsigned int i = 0; i < digest_length; ++i)
        {
            hex_digest.push_back(hex_chars[digest[i] >> 4]);
            hex_digest.push_back(hex_chars[digest[i] & 0x0F]);
        }

        return hex_digest;
    }

    // --------------------------------------------------
    // BYTE-BY-BYTE FILE VERIFICATION
    // --------------------------------------------------

    bool files_are_identical(
        const fs::path& first,
        const fs::path& second
    )
    {
        const FileSnapshot first_before =
            get_file_snapshot(first);

        const FileSnapshot second_before =
            get_file_snapshot(second);

        if (first_before.size != second_before.size)
        {
            return false;
        }

        std::ifstream first_file(first, std::ios::binary);
        std::ifstream second_file(second, std::ios::binary);

        if (!first_file || !second_file)
        {
            throw std::runtime_error(
                "Cannot open files for content verification"
            );
        }

        std::array<char, BUFFER_SIZE> first_buffer{};
        std::array<char, BUFFER_SIZE> second_buffer{};

        while (true)
        {
            first_file.read(
                first_buffer.data(),
                static_cast<std::streamsize>(first_buffer.size())
            );

            second_file.read(
                second_buffer.data(),
                static_cast<std::streamsize>(second_buffer.size())
            );

            const std::streamsize first_read = first_file.gcount();
            const std::streamsize second_read = second_file.gcount();

            if (first_file.bad() || second_file.bad())
            {
                throw std::runtime_error(
                    "I/O error during byte-by-byte file verification"
                );
            }

            if ((first_file.fail() && !first_file.eof()) ||
                (second_file.fail() && !second_file.eof()))
            {
                throw std::runtime_error(
                    "Unexpected read failure during file verification"
                );
            }

            if (first_read != second_read)
            {
                return false;
            }

            if (!std::equal(
                    first_buffer.begin(),
                    first_buffer.begin() + first_read,
                    second_buffer.begin()))
            {
                return false;
            }

            if (first_file.eof() && second_file.eof())
            {
                const FileSnapshot first_after =
                    get_file_snapshot(first);

                const FileSnapshot second_after =
                    get_file_snapshot(second);

                if (!same_snapshot(first_before, first_after) ||
                    !same_snapshot(second_before, second_after))
                {
                    throw std::runtime_error(
                        "A file changed during byte-by-byte verification"
                    );
                }

                return true;
            }

            if (first_file.eof() != second_file.eof())
            {
                return false;
            }
        }
    }

    // --------------------------------------------------
    // FILE SCANNER
    // --------------------------------------------------

    FileGroups scan_files_by_size(const fs::path& directory)
    {
        return scan_files_by_size(directory, ScanOptions{});
    }

    FileGroups scan_files_by_size(
        const fs::path& directory,
        const ScanOptions& options
    )
    {
        std::error_code ec;

        const fs::file_status root_status =
            fs::symlink_status(directory, ec);

        if (ec)
        {
            throw std::runtime_error(
                "Cannot access directory: " + directory.string() +
                " (" + ec.message() + ")"
            );
        }

        if (fs::is_symlink(root_status))
        {
            throw std::runtime_error(
                "Root directory cannot be a symbolic link"
            );
        }

        if (!fs::is_directory(root_status))
        {
            throw std::runtime_error(
                "Path is not a directory: " + directory.string()
            );
        }

        FileGroups files_by_size;

        // Use an explicit stack instead of recursive_directory_iterator.
        // This lets us skip an inaccessible child directory and continue
        // processing other directories that are still pending.
        std::vector<std::pair<fs::path, bool>> pending_directories;
        pending_directories.emplace_back(directory, true);

        const fs::directory_iterator end;

        while (!pending_directories.empty())
        {
            const auto [current_directory, is_root] =
                std::move(pending_directories.back());

            pending_directories.pop_back();

            ec.clear();

            fs::directory_iterator iterator(
                current_directory,
                fs::directory_options::none,
                ec
            );

            if (ec)
            {
                if (is_root)
                {
                    throw std::runtime_error(
                        "Cannot start directory traversal: " +
                        current_directory.string() +
                        " (" + ec.message() + ")"
                    );
                }

                print_warning(
                    current_directory,
                    "Cannot access subdirectory; skipping",
                    ec
                );

                continue;
            }

            while (iterator != end)
            {
                const fs::directory_entry entry = *iterator;
                const fs::path current_path = entry.path();

                const fs::file_status status =
                    fs::symlink_status(current_path, ec);

                if (ec)
                {
                    print_warning(
                        current_path,
                        "Cannot read file status; skipping entry",
                        ec
                    );
                    ec.clear();
                }
                else if (fs::is_symlink(status))
                {
                    // Never follow symbolic links.
                }
                else if (fs::is_directory(status))
                {
                    if (!is_excluded(current_path, options))
                    {
                        pending_directories.emplace_back(
                            current_path,
                            false
                        );
                    }
                }
                else if (fs::is_regular_file(status))
                {
                    if (!is_excluded(current_path, options))
                    {
                        const std::uintmax_t size =
                            fs::file_size(current_path, ec);

                        if (ec)
                        {
                            print_warning(
                                current_path,
                                "Cannot get file size; skipping file",
                                ec
                            );
                            ec.clear();
                        }
                        else if (size >= options.min_size)
                        {
                            files_by_size[size].push_back(current_path);
                        }
                    }
                }

                iterator.increment(ec);

                if (ec)
                {
                    // The iterator may no longer be usable after an
                    // increment error. Skip the remaining entries in this
                    // directory, but continue with directories already
                    // discovered and stored on the stack.
                    print_warning(
                        current_directory,
                        "Cannot continue reading directory; remaining entries skipped",
                        ec
                    );
                    ec.clear();
                    break;
                }
            }
        }

        return files_by_size;
    }

    // --------------------------------------------------
    // DUPLICATE DETECTION
    // --------------------------------------------------

    DuplicateGroups find_duplicates(const FileGroups& files_by_size)
    {
        DuplicateGroups duplicates;

        for (const auto& [size, paths] : files_by_size)
        {
            (void)size;

            // Size prefilter.
            if (paths.size() < 2)
            {
                continue;
            }

            std::map<std::string, std::vector<fs::path>> hash_groups;

            // A single file hashing failure must not abort other candidates.
            for (const auto& path : paths)
            {
                try
                {
                    const std::string hash = calculate_sha256(path);
                    hash_groups[hash].push_back(path);
                }
                catch (const std::exception& error)
                {
                    print_warning(
                        path,
                        std::string("Skipping file after hashing failure: ") +
                        error.what()
                    );
                }
            }

            for (const auto& [hash, hash_paths] : hash_groups)
            {
                if (hash_paths.size() < 2)
                {
                    continue;
                }

                // A digest is only a candidate-grouping key. Byte comparison
                // remains the final equality check.
                std::vector<std::vector<fs::path>> content_groups;

                for (const auto& candidate : hash_paths)
                {
                    bool placed_in_group = false;
                    bool verification_failed = false;

                    for (auto& group : content_groups)
                    {
                        try
                        {
                            if (files_are_identical(group.front(), candidate))
                            {
                                group.push_back(candidate);
                                placed_in_group = true;
                                break;
                            }
                        }
                        catch (const std::exception& error)
                        {
                            verification_failed = true;

                            print_warning(
                                candidate,
                                std::string("Could not verify file contents: ") +
                                error.what()
                            );
                        }
                    }

                    if (!placed_in_group && !verification_failed)
                    {
                        content_groups.push_back({candidate});
                    }
                }

                for (auto& group : content_groups)
                {
                    if (group.size() < 2)
                    {
                        continue;
                    }

                    // The public API uses a map keyed by string. In the
                    // theoretical event of distinct contents sharing one
                    // SHA-256 digest, suffixes preserve separate groups.
                    std::string group_key = hash;

                    if (duplicates.find(group_key) != duplicates.end())
                    {
                        std::size_t collision_index = 2;

                        do
                        {
                            group_key =
                                hash + "#collision-" +
                                std::to_string(collision_index++);
                        }
                        while (duplicates.find(group_key) != duplicates.end());
                    }

                    duplicates.emplace(
                        std::move(group_key),
                        std::move(group)
                    );
                }
            }
        }

        return duplicates;
    }
}

// ==================================================
// CLI AND REPORTING IMPLEMENTATION
// ==================================================

#ifndef DUPFIND_TESTING

namespace
{
    namespace fs = dupfind::fs;

    struct CLIOptions
    {
        fs::path directory;
        fs::path json_report_path;
        dupfind::ScanOptions scan_options;

        bool help = false;
        bool version = false;
        bool write_json_report = false;
    };

    struct ReportSummary
    {
        std::uintmax_t files_discovered = 0;
        std::uintmax_t total_bytes_discovered = 0;
        std::uintmax_t duplicate_groups = 0;
        std::uintmax_t duplicate_files = 0;
        std::uintmax_t reclaimable_bytes = 0;
    };

    struct DuplicateReportEntry
    {
        std::string sha256;
        std::uintmax_t file_size_bytes = 0;
        std::uintmax_t reclaimable_bytes = 0;
        std::vector<fs::path> files;
    };

    using PathSizeMap = std::map<fs::path, std::uintmax_t>;

    std::uintmax_t checked_add(
        std::uintmax_t first,
        std::uintmax_t second,
        const std::string& description
    )
    {
        if (second >
            std::numeric_limits<std::uintmax_t>::max() - first)
        {
            throw std::overflow_error(description + " overflow");
        }

        return first + second;
    }

    std::uintmax_t checked_multiply(
        std::uintmax_t first,
        std::uintmax_t second,
        const std::string& description
    )
    {
        if (first != 0 &&
            second >
                std::numeric_limits<std::uintmax_t>::max() / first)
        {
            throw std::overflow_error(description + " overflow");
        }

        return first * second;
    }

    std::string format_bytes(std::uintmax_t bytes)
    {
        constexpr std::uintmax_t KIB = 1024ULL;
        constexpr std::uintmax_t MIB = KIB * 1024ULL;
        constexpr std::uintmax_t GIB = MIB * 1024ULL;
        constexpr std::uintmax_t TIB = GIB * 1024ULL;

        const char* unit = "B";
        long double value = static_cast<long double>(bytes);

        if (bytes >= TIB)
        {
            unit = "TiB";
            value /= static_cast<long double>(TIB);
        }
        else if (bytes >= GIB)
        {
            unit = "GiB";
            value /= static_cast<long double>(GIB);
        }
        else if (bytes >= MIB)
        {
            unit = "MiB";
            value /= static_cast<long double>(MIB);
        }
        else if (bytes >= KIB)
        {
            unit = "KiB";
            value /= static_cast<long double>(KIB);
        }

        std::ostringstream output;

        if (unit == std::string("B"))
        {
            output << bytes << " B";
        }
        else
        {
            output << std::fixed << std::setprecision(2)
                   << value << ' ' << unit;
        }

        return output.str();
    }

    std::string path_to_utf8(const fs::path& path)
    {
        const auto utf8 = path.u8string();

        return std::string(
            reinterpret_cast<const char*>(utf8.data()),
            utf8.size()
        );
    }

    std::string json_escape(const std::string& value)
    {
        constexpr char hex_digits[] = "0123456789abcdef";

        std::string escaped;
        escaped.reserve(value.size() + 8);

        for (const unsigned char character : value)
        {
            switch (character)
            {
                case '"':
                    escaped += "\\\"";
                    break;

                case '\\':
                    escaped += "\\\\";
                    break;

                case '\b':
                    escaped += "\\b";
                    break;

                case '\f':
                    escaped += "\\f";
                    break;

                case '\n':
                    escaped += "\\n";
                    break;

                case '\r':
                    escaped += "\\r";
                    break;

                case '\t':
                    escaped += "\\t";
                    break;

                default:
                    if (character < 0x20)
                    {
                        escaped += "\\u00";
                        escaped.push_back(hex_digits[character >> 4]);
                        escaped.push_back(hex_digits[character & 0x0F]);
                    }
                    else
                    {
                        // Filesystem paths are converted to UTF-8 before
                        // reaching this function. Preserve UTF-8 byte sequences.
                        escaped.push_back(static_cast<char>(character));
                    }
                    break;
            }
        }

        return escaped;
    }

    std::string digest_from_group_key(const std::string& group_key)
    {
        const std::size_t marker =
            group_key.find("#collision-");

        return group_key.substr(0, marker);
    }

    ReportSummary build_report_summary(
        const dupfind::FileGroups& files_by_size,
        const dupfind::DuplicateGroups& duplicates,
        PathSizeMap& path_sizes,
        std::vector<DuplicateReportEntry>& entries
    )
    {
        ReportSummary summary;

        for (const auto& [size, paths] : files_by_size)
        {
            summary.files_discovered = checked_add(
                summary.files_discovered,
                static_cast<std::uintmax_t>(paths.size()),
                "Discovered file count"
            );

            const std::uintmax_t group_bytes = checked_multiply(
                size,
                static_cast<std::uintmax_t>(paths.size()),
                "Discovered byte count"
            );

            summary.total_bytes_discovered = checked_add(
                summary.total_bytes_discovered,
                group_bytes,
                "Discovered byte count"
            );

            for (const auto& path : paths)
            {
                path_sizes.emplace(path, size);
            }
        }

        summary.duplicate_groups =
            static_cast<std::uintmax_t>(duplicates.size());

        entries.reserve(duplicates.size());

        for (const auto& [group_key, paths] : duplicates)
        {
            if (paths.size() < 2)
            {
                continue;
            }

            const auto size_iterator = path_sizes.find(paths.front());

            if (size_iterator == path_sizes.end())
            {
                throw std::runtime_error(
                    "Cannot determine duplicate file size for report: " +
                    paths.front().string()
                );
            }

            const std::uintmax_t file_size = size_iterator->second;
            const std::uintmax_t duplicate_count =
                static_cast<std::uintmax_t>(paths.size() - 1);

            const std::uintmax_t reclaimable = checked_multiply(
                file_size,
                duplicate_count,
                "Reclaimable storage"
            );

            summary.duplicate_files = checked_add(
                summary.duplicate_files,
                static_cast<std::uintmax_t>(paths.size()),
                "Duplicate file count"
            );

            summary.reclaimable_bytes = checked_add(
                summary.reclaimable_bytes,
                reclaimable,
                "Total reclaimable storage"
            );

            DuplicateReportEntry entry;
            entry.sha256 = digest_from_group_key(group_key);
            entry.file_size_bytes = file_size;
            entry.reclaimable_bytes = reclaimable;
            entry.files = paths;

            entries.push_back(std::move(entry));
        }

        return summary;
    }

    void print_human_report(
        const fs::path& directory,
        const ReportSummary& summary,
        const std::vector<DuplicateReportEntry>& entries
    )
    {
        std::cout
            << "\ndupfind - Duplicate File Finder\n"
            << "Scanning: "
            << directory.string()
            << "\n";

        std::cout
            << "\n========== DUPLICATE FILES ==========\n";

        if (entries.empty())
        {
            std::cout << "\nNo duplicate files found.\n";
        }
        else
        {
            for (std::size_t index = 0; index < entries.size(); ++index)
            {
                const auto& entry = entries[index];

                std::cout
                    << "\nGroup " << (index + 1) << '\n'
                    << "SHA-256: " << entry.sha256 << '\n'
                    << "File size: "
                    << format_bytes(entry.file_size_bytes) << '\n'
                    << "Recoverable: "
                    << format_bytes(entry.reclaimable_bytes) << '\n';

                for (const auto& path : entry.files)
                {
                    std::cout
                        << "  "
                        << path.string()
                        << '\n';
                }
            }
        }

        std::cout
            << "\n========== SCAN SUMMARY ==========\n"
            << "Files discovered: "
            << summary.files_discovered
            << '\n'
            << "Duplicate groups: "
            << summary.duplicate_groups
            << '\n'
            << "Files in duplicate groups: "
            << summary.duplicate_files
            << '\n'
            << "Potentially recoverable storage: "
            << format_bytes(summary.reclaimable_bytes)
            << "\n\n"
            << "Scan completed successfully.\n";
    }

    // Validate the JSON destination before starting an expensive scan.
    // symlink_status is intentional: it also detects dangling symlinks,
    // which fs::exists() would treat as non-existent.
    void validate_json_report_destination(
        const fs::path& report_path
    )
    {
        if (report_path.empty() || report_path.filename().empty())
        {
            throw std::runtime_error(
                "JSON report path must name a file"
            );
        }

        fs::path parent_path = report_path.parent_path();

        if (parent_path.empty())
        {
            parent_path = ".";
        }

        std::error_code parent_error;
        const fs::file_status parent_status =
            fs::status(parent_path, parent_error);

        if (parent_error)
        {
            throw std::runtime_error(
                "Cannot access JSON report directory: " +
                parent_path.string() + " (" + parent_error.message() + ")"
            );
        }

        if (!fs::is_directory(parent_status))
        {
            throw std::runtime_error(
                "JSON report parent path is not a directory: " +
                parent_path.string()
            );
        }

        std::error_code destination_error;
        const fs::file_status destination_status =
            fs::symlink_status(report_path, destination_error);

        if (destination_error == std::errc::no_such_file_or_directory)
        {
            // Expected for a destination that does not exist yet.
            destination_error.clear();
        }

        if (destination_error)
        {
            throw std::runtime_error(
                "Cannot inspect JSON report path: " +
                report_path.string() + " (" + destination_error.message() + ")"
            );
        }

        if (destination_status.type() != fs::file_type::not_found)
        {
            throw std::runtime_error(
                "JSON report path already exists; refusing to overwrite: " +
                report_path.string()
            );
        }
    }

    void write_json_report(
        const fs::path& report_path,
        const fs::path& directory,
        const ReportSummary& summary,
        const std::vector<DuplicateReportEntry>& entries
    )
    {
        // Recheck immediately before opening the file. The same validation
        // is also performed before scanning, so existing destinations fail fast.
        validate_json_report_destination(report_path);

        std::ofstream output(
            report_path,
            std::ios::binary | std::ios::trunc
        );

        if (!output.is_open())
        {
            throw std::runtime_error(
                "Cannot create JSON report: " + report_path.string()
            );
        }

        output
            << "{\n"
            << "  \"schema_version\": 1,\n"
            << "  \"application\": \"dupfind\",\n"
            << "  \"version\": \""
            << DUPFIND_VERSION
            << "\",\n"
            << "  \"scan_directory\": \""
            << json_escape(path_to_utf8(directory))
            << "\",\n"
            << "  \"summary\": {\n"
            << "    \"files_discovered\": "
            << summary.files_discovered
            << ",\n"
            << "    \"total_bytes_discovered\": "
            << summary.total_bytes_discovered
            << ",\n"
            << "    \"duplicate_groups\": "
            << summary.duplicate_groups
            << ",\n"
            << "    \"duplicate_files\": "
            << summary.duplicate_files
            << ",\n"
            << "    \"reclaimable_bytes\": "
            << summary.reclaimable_bytes
            << ",\n"
            << "    \"reclaimable_human\": \""
            << json_escape(format_bytes(summary.reclaimable_bytes))
            << "\"\n"
            << "  },\n"
            << "  \"duplicates\": [";

        if (!entries.empty())
        {
            output << '\n';
        }

        for (std::size_t index = 0; index < entries.size(); ++index)
        {
            const auto& entry = entries[index];

            output
                << "    {\n"
                << "      \"sha256\": \""
                << entry.sha256
                << "\",\n"
                << "      \"file_size_bytes\": "
                << entry.file_size_bytes
                << ",\n"
                << "      \"reclaimable_bytes\": "
                << entry.reclaimable_bytes
                << ",\n"
                << "      \"files\": [";

            if (!entry.files.empty())
            {
                output << '\n';
            }

            for (std::size_t file_index = 0;
                 file_index < entry.files.size();
                 ++file_index)
            {
                output
                    << "        \""
                    << json_escape(path_to_utf8(entry.files[file_index]))
                    << "\"";

                if (file_index + 1 < entry.files.size())
                {
                    output << ',';
                }

                output << '\n';
            }

            output << "      ]\n    }";

            if (index + 1 < entries.size())
            {
                output << ',';
            }

            output << '\n';
        }

        output
            << "  ]\n"
            << "}\n";

        output.flush();

        if (!output)
        {
            throw std::runtime_error(
                "Failed while writing JSON report: " +
                report_path.string()
            );
        }
    }

    std::uintmax_t parse_size(const std::string& input)
    {
        if (input.empty())
        {
            throw std::invalid_argument(
                "Minimum size cannot be empty"
            );
        }

        std::size_t digit_count = 0;

        while (digit_count < input.size() &&
               std::isdigit(
                   static_cast<unsigned char>(input[digit_count])))
        {
            ++digit_count;
        }

        if (digit_count == 0)
        {
            throw std::invalid_argument(
                "Invalid size value: " + input
            );
        }

        const std::string number = input.substr(0, digit_count);
        std::string suffix = input.substr(digit_count);

        std::transform(
            suffix.begin(),
            suffix.end(),
            suffix.begin(),
            [](unsigned char character)
            {
                return static_cast<char>(std::toupper(character));
            }
        );

        const unsigned long long parsed = std::stoull(number);

        if (parsed >
            std::numeric_limits<std::uintmax_t>::max())
        {
            throw std::invalid_argument(
                "Size value is too large"
            );
        }

        const std::uintmax_t value =
            static_cast<std::uintmax_t>(parsed);

        std::uintmax_t multiplier = 1;

        if (suffix.empty() || suffix == "B")
        {
            multiplier = 1;
        }
        else if (suffix == "KB" || suffix == "KIB")
        {
            multiplier = 1024ULL;
        }
        else if (suffix == "MB" || suffix == "MIB")
        {
            multiplier = 1024ULL * 1024ULL;
        }
        else if (suffix == "GB" || suffix == "GIB")
        {
            multiplier = 1024ULL * 1024ULL * 1024ULL;
        }
        else
        {
            throw std::invalid_argument(
                "Unsupported size unit: " + suffix
            );
        }

        if (value >
            std::numeric_limits<std::uintmax_t>::max() / multiplier)
        {
            throw std::invalid_argument(
                "Size value overflows"
            );
        }

        return value * multiplier;
    }

    void print_help()
    {
        std::cout
            << "\n"
            << "dupfind - Duplicate File Finder\n\n"
            << "Usage:\n"
            << "  dupfind [OPTIONS] <directory>\n\n"
            << "Options:\n"
            << "  --help              Show this help message\n"
            << "  --version           Show application version\n"
            << "  --min-size SIZE     Minimum file size\n"
            << "  --exclude PATTERN   Exclude paths containing PATTERN\n"
            << "  --json FILE         Write a JSON report to FILE\n\n"
            << "Size units:\n"
            << "  B, KB, KiB, MB, MiB, GB, GiB\n\n"
            << "Examples:\n"
            << "  dupfind ~/Documents\n"
            << "  dupfind ~/Documents --min-size 1MB\n"
            << "  dupfind ~/Documents --exclude backup\n"
            << "  dupfind ~/Documents --json report.json\n"
            << "  dupfind ~/Documents --min-size 500KB --json report.json\n\n"
            << "Safety:\n"
            << "  dupfind never deletes files automatically.\n"
            << "  Symbolic links are not followed.\n\n";
    }

    CLIOptions parse_arguments(int argc, char* argv[])
    {
        CLIOptions options;
        bool positional_only = false;

        for (int i = 1; i < argc; ++i)
        {
            const std::string argument = argv[i];

            if (!positional_only && argument == "--")
            {
                positional_only = true;
                continue;
            }

            if (!positional_only && argument == "--help")
            {
                options.help = true;
            }
            else if (!positional_only && argument == "--version")
            {
                options.version = true;
            }
            else if (!positional_only && argument == "--min-size")
            {
                if (i + 1 >= argc)
                {
                    throw std::invalid_argument(
                        "--min-size requires a value"
                    );
                }

                options.scan_options.min_size = parse_size(argv[++i]);
            }
            else if (!positional_only &&
                     argument.rfind("--min-size=", 0) == 0)
            {
                options.scan_options.min_size =
                    parse_size(argument.substr(11));
            }
            else if (!positional_only && argument == "--exclude")
            {
                if (i + 1 >= argc)
                {
                    throw std::invalid_argument(
                        "--exclude requires a pattern"
                    );
                }

                const std::string pattern = argv[++i];

                if (pattern.empty())
                {
                    throw std::invalid_argument(
                        "Exclude pattern cannot be empty"
                    );
                }

                options.scan_options.exclude_patterns.push_back(pattern);
            }
            else if (!positional_only &&
                     argument.rfind("--exclude=", 0) == 0)
            {
                const std::string pattern = argument.substr(10);

                if (pattern.empty())
                {
                    throw std::invalid_argument(
                        "Exclude pattern cannot be empty"
                    );
                }

                options.scan_options.exclude_patterns.push_back(pattern);
            }
            else if (!positional_only && argument == "--json")
            {
                if (i + 1 >= argc)
                {
                    throw std::invalid_argument(
                        "--json requires an output file path"
                    );
                }

                const std::string report_path = argv[++i];

                if (report_path.empty())
                {
                    throw std::invalid_argument(
                        "JSON report path cannot be empty"
                    );
                }

                options.json_report_path = report_path;
                options.write_json_report = true;
            }
            else if (!positional_only &&
                     argument.rfind("--json=", 0) == 0)
            {
                const std::string report_path = argument.substr(7);

                if (report_path.empty())
                {
                    throw std::invalid_argument(
                        "JSON report path cannot be empty"
                    );
                }

                options.json_report_path = report_path;
                options.write_json_report = true;
            }
            else if (!positional_only &&
                     argument.size() > 1 &&
                     argument[0] == '-')
            {
                throw std::invalid_argument(
                    "Unknown option: " + argument
                );
            }
            else
            {
                if (!options.directory.empty())
                {
                    throw std::invalid_argument(
                        "Only one directory can be specified"
                    );
                }

                options.directory = argument;
            }
        }

        if (!options.help &&
            !options.version &&
            options.directory.empty())
        {
            throw std::invalid_argument(
                "A directory path is required"
            );
        }

        return options;
    }
}

int main(int argc, char* argv[])
{
    try
    {
        const CLIOptions options = parse_arguments(argc, argv);

        if (options.help)
        {
            print_help();
            return 0;
        }

        if (options.version)
        {
            std::cout
                << "dupfind version "
                << DUPFIND_VERSION
                << '\n';

            return 0;
        }

        // Fail before scanning if the requested JSON destination is invalid.
        if (options.write_json_report)
        {
            validate_json_report_destination(
                options.json_report_path
            );
        }

        const auto files_by_size =
            dupfind::scan_files_by_size(
                options.directory,
                options.scan_options
            );

        const auto duplicates =
            dupfind::find_duplicates(files_by_size);

        PathSizeMap path_sizes;
        std::vector<DuplicateReportEntry> report_entries;

        const ReportSummary summary = build_report_summary(
            files_by_size,
            duplicates,
            path_sizes,
            report_entries
        );

        print_human_report(
            options.directory,
            summary,
            report_entries
        );

        if (options.write_json_report)
        {
            write_json_report(
                options.json_report_path,
                options.directory,
                summary,
                report_entries
            );

            std::cout
                << "JSON report written to: "
                << options.json_report_path.string()
                << '\n';
        }
    }
    catch (const std::exception& error)
    {
        std::cerr
            << "\nError: "
            << error.what()
            << '\n';

        return 1;
    }

    return 0;
}

#endif
