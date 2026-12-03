#include "dupfind.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

namespace fs = std::filesystem;

class TestSkipped : public std::runtime_error
{
public:
    explicit TestSkipped(const std::string& message)
        : std::runtime_error(message)
    {
    }
};

class TestDirectory
{
private:
    fs::path path_;

public:
    TestDirectory()
    {
        const auto timestamp =
            std::chrono::steady_clock::now()
                .time_since_epoch()
                .count();

        path_ = fs::temp_directory_path() /
            ("dupfind_advanced_" + std::to_string(timestamp));

        fs::create_directories(path_);
    }

    ~TestDirectory()
    {
        std::error_code ec;

        // Restore the restricted test directory if a test exits early.
        fs::permissions(
            path_ / "restricted",
            fs::perms::owner_all,
            fs::perm_options::replace,
            ec
        );

        ec.clear();
        fs::permissions(
            path_,
            fs::perms::owner_all,
            fs::perm_options::add,
            ec
        );

        ec.clear();
        fs::remove_all(path_, ec);
    }

    const fs::path& path() const
    {
        return path_;
    }
};

void require(bool condition, const std::string& message)
{
    if (!condition)
    {
        throw std::runtime_error(message);
    }
}

void write_file(
    const fs::path& path,
    const std::string& content
)
{
    std::ofstream file(path, std::ios::binary);

    if (!file)
    {
        throw std::runtime_error("Cannot create test file");
    }

    file.write(
        content.data(),
        static_cast<std::streamsize>(content.size())
    );

    if (!file)
    {
        throw std::runtime_error("Cannot write test file");
    }
}

std::size_t count_files(const dupfind::FileGroups& groups)
{
    std::size_t count = 0;

    for (const auto& [size, paths] : groups)
    {
        (void)size;
        count += paths.size();
    }

    return count;
}

void test_identical_files()
{
    TestDirectory directory;

    const auto first = directory.path() / "first.txt";
    const auto second = directory.path() / "second.txt";

    write_file(first, "same content");
    write_file(second, "same content");

    require(
        dupfind::files_are_identical(first, second),
        "Identical files were not recognized"
    );
}

void test_different_content_same_size()
{
    TestDirectory directory;

    const auto first = directory.path() / "first.txt";
    const auto second = directory.path() / "second.txt";

    write_file(first, "hello");
    write_file(second, "world");

    require(
        fs::file_size(first) == fs::file_size(second),
        "Test files must have the same size"
    );

    require(
        !dupfind::files_are_identical(first, second),
        "Different files were incorrectly considered identical"
    );
}

void test_identical_empty_files()
{
    TestDirectory directory;

    const auto first = directory.path() / "empty1.txt";
    const auto second = directory.path() / "empty2.txt";

    write_file(first, "");
    write_file(second, "");

    require(
        dupfind::files_are_identical(first, second),
        "Empty files should be identical"
    );
}

void test_different_file_sizes()
{
    TestDirectory directory;

    const auto first = directory.path() / "first.txt";
    const auto second = directory.path() / "second.txt";

    write_file(first, "short");
    write_file(second, "a much longer content");

    require(
        !dupfind::files_are_identical(first, second),
        "Files with different sizes were considered identical"
    );
}

void test_minimum_size_filter()
{
    TestDirectory directory;

    write_file(directory.path() / "small.txt", "small");
    write_file(
        directory.path() / "large.bin",
        std::string(2048, 'A')
    );

    dupfind::ScanOptions options;
    options.min_size = 1024;

    const auto groups = dupfind::scan_files_by_size(
        directory.path(),
        options
    );

    require(
        count_files(groups) == 1,
        "Minimum-size filter did not exclude small files"
    );

    require(
        groups.begin()->first == 2048,
        "Unexpected file size after filtering"
    );
}

void test_exclude_directory()
{
    TestDirectory directory;

    fs::create_directories(directory.path() / "excluded");

    write_file(directory.path() / "included.txt", "included");
    write_file(
        directory.path() / "excluded" / "hidden.txt",
        "excluded"
    );

    dupfind::ScanOptions options;
    options.exclude_patterns = {"excluded"};

    const auto groups = dupfind::scan_files_by_size(
        directory.path(),
        options
    );

    require(
        count_files(groups) == 1,
        "Excluded directory was scanned"
    );
}

void test_symlink_safety()
{
    TestDirectory directory;

    const auto target = directory.path() / "target.txt";
    write_file(target, "target content");

    const auto real_directory = directory.path() / "real";
    fs::create_directories(real_directory);

    write_file(real_directory / "nested.txt", "nested content");

    std::error_code ec;

    fs::create_symlink(
        target.filename(),
        directory.path() / "file_link.txt",
        ec
    );

    if (ec)
    {
        throw TestSkipped("File symlink creation unavailable");
    }

    ec.clear();

    fs::create_directory_symlink(
        real_directory.filename(),
        directory.path() / "directory_link",
        ec
    );

    if (ec)
    {
        throw TestSkipped("Directory symlink creation unavailable");
    }

    const auto groups = dupfind::scan_files_by_size(directory.path());

    require(
        count_files(groups) == 2,
        "Scanner followed a symlink or skipped a regular file"
    );
}

void test_duplicate_detection()
{
    TestDirectory directory;

    write_file(directory.path() / "first.txt", "duplicate");
    write_file(directory.path() / "second.txt", "duplicate");
    write_file(directory.path() / "different.txt", "not duplicate");

    const auto size_groups =
        dupfind::scan_files_by_size(directory.path());

    const auto duplicates =
        dupfind::find_duplicates(size_groups);

    require(
        duplicates.size() == 1,
        "Expected exactly one duplicate group"
    );

    require(
        duplicates.begin()->second.size() == 2,
        "Expected exactly two files in duplicate group"
    );
}

// This test is capability-aware: some environments (for example, root
// containers or Windows configurations) may still be able to enumerate a
// directory after its POSIX-style permissions are restricted.
void test_inaccessible_subdirectory_is_skipped()
{
    TestDirectory directory;

    const auto accessible = directory.path() / "accessible";
    const auto restricted = directory.path() / "restricted";

    fs::create_directories(accessible);
    fs::create_directories(restricted);

    write_file(accessible / "first.txt", "same sibling content");
    write_file(accessible / "second.txt", "same sibling content");
    write_file(restricted / "hidden.txt", "restricted content");

    std::error_code ec;

    fs::permissions(
        restricted,
        fs::perms::none,
        fs::perm_options::replace,
        ec
    );

    if (ec)
    {
        throw TestSkipped("Cannot change directory permissions");
    }

    // Probe whether this process is genuinely blocked from enumerating it.
    ec.clear();
    fs::directory_iterator probe(restricted, ec);

    if (!ec)
    {
        fs::permissions(
            restricted,
            fs::perms::owner_all,
            fs::perm_options::replace,
            ec
        );

        throw TestSkipped(
            "Environment can still access restricted directory"
        );
    }

    if (ec != std::errc::permission_denied)
    {
        std::error_code restore_error;
        fs::permissions(
            restricted,
            fs::perms::owner_all,
            fs::perm_options::replace,
            restore_error
        );

        throw TestSkipped(
            "Permission restriction could not be verified"
        );
    }

    // The scanner should warn and skip the inaccessible child, but it must
    // still discover both files in the accessible sibling directory.
    const auto groups = dupfind::scan_files_by_size(directory.path());

    std::error_code restore_error;
    fs::permissions(
        restricted,
        fs::perms::owner_all,
        fs::perm_options::replace,
        restore_error
    );

    require(
        count_files(groups) == 2,
        "Scanner did not continue with accessible sibling directory"
    );

    const auto duplicates = dupfind::find_duplicates(groups);

    require(
        duplicates.size() == 1 &&
        duplicates.begin()->second.size() == 2,
        "Accessible sibling duplicate pair was not detected"
    );
}

int main()
{
    using Test = std::pair<std::string, std::function<void()>>;

    const std::vector<Test> tests =
    {
        {"Identical Files", test_identical_files},
        {"Different Content Same Size", test_different_content_same_size},
        {"Identical Empty Files", test_identical_empty_files},
        {"Different File Sizes", test_different_file_sizes},
        {"Minimum Size Filter", test_minimum_size_filter},
        {"Exclude Directory", test_exclude_directory},
        {"Symlink Safety", test_symlink_safety},
        {"Duplicate Detection Verification", test_duplicate_detection},
        {"Inaccessible Subdirectory Isolation", test_inaccessible_subdirectory_is_skipped}
    };

    int passed = 0;
    int failed = 0;
    int skipped = 0;

    std::cout << "\n========== ADVANCED TEST SUITE ==========\n";

    for (const auto& [name, test] : tests)
    {
        try
        {
            test();
            ++passed;
            std::cout << "[PASS] " << name << '\n';
        }
        catch (const TestSkipped& reason)
        {
            ++skipped;
            std::cout
                << "[SKIP] " << name
                << " - " << reason.what() << '\n';
        }
        catch (const std::exception& error)
        {
            ++failed;
            std::cout
                << "[FAIL] " << name
                << " - " << error.what() << '\n';
        }
    }

    std::cout << "\n========== TEST SUMMARY ==========\n";
    std::cout << "Passed: " << passed << '\n';
    std::cout << "Failed: " << failed << '\n';
    std::cout << "Skipped: " << skipped << '\n';

    return failed == 0 ? 0 : 1;
}
