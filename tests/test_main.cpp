
#include "dupfind.hpp"

#include <iostream>
#include <fstream>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>
#include <functional>
#include <chrono>
#include <stdexcept>
#include <system_error>

namespace fs = std::filesystem;

// --------------------------------------------------
// Test Utilities
// --------------------------------------------------

class TestDirectory
{
private:
    fs::path path_;

public:
    TestDirectory()
    {
        auto timestamp =
            std::chrono::steady_clock::now()
                .time_since_epoch()
                .count();

        path_ =
            fs::temp_directory_path() /
            ("dupfind_test_" + std::to_string(timestamp));

        fs::create_directories(path_);
    }

    ~TestDirectory()
    {
        std::error_code ec;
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
    std::string_view content)
{
    std::ofstream file(
        path,
        std::ios::binary
    );

    if (!file)
    {
        throw std::runtime_error(
            "Could not create test file: " + path.string()
        );
    }

    file.write(
        content.data(),
        static_cast<std::streamsize>(content.size())
    );

    if (!file)
    {
        throw std::runtime_error(
            "Could not write test file: " + path.string()
        );
    }
}


bool contains_filename(
    const std::vector<fs::path>& paths,
    const std::string& filename)
{
    for (const auto& path : paths)
    {
        if (path.filename() == filename)
        {
            return true;
        }
    }

    return false;
}


// --------------------------------------------------
// Test Cases
// --------------------------------------------------

void test_file_size_grouping()
{
    TestDirectory test_dir;

    write_file(test_dir.path() / "a.txt", "hello");
    write_file(test_dir.path() / "b.txt", "world");
    write_file(test_dir.path() / "c.txt", "hello world");

    auto groups =
        dupfind::scan_files_by_size(test_dir.path());

    require(
        groups.at(5).size() == 2,
        "Two 5-byte files should be grouped together"
    );
}


void test_sha256_hash()
{
    TestDirectory test_dir;

    auto file = test_dir.path() / "abc.txt";

    write_file(file, "abc");

    std::string hash =
        dupfind::calculate_sha256(file);

    const std::string expected =
        "ba7816bf8f01cfea414140de5dae2223"
        "b00361a396177a9cb410ff61f20015ad";

    require(
        hash == expected,
        "SHA-256 hash does not match expected value"
    );
}


void test_empty_file_hash()
{
    TestDirectory test_dir;

    auto file = test_dir.path() / "empty.txt";

    write_file(file, "");

    std::string hash =
        dupfind::calculate_sha256(file);

    const std::string expected =
        "e3b0c44298fc1c149afbf4c8996fb924"
        "27ae41e4649b934ca495991b7852b855";

    require(
        hash == expected,
        "Empty file SHA-256 hash is incorrect"
    );
}


void test_duplicate_detection()
{
    TestDirectory test_dir;

    write_file(test_dir.path() / "a.txt", "duplicate");
    write_file(test_dir.path() / "b.txt", "duplicate");
    write_file(test_dir.path() / "c.txt", "different");

    auto groups =
        dupfind::scan_files_by_size(test_dir.path());

    auto duplicates =
        dupfind::find_duplicates(groups);

    require(
        duplicates.size() == 1,
        "Expected exactly one duplicate group"
    );

    require(
        duplicates.begin()->second.size() == 2,
        "Expected two files in duplicate group"
    );

    require(
        contains_filename(
            duplicates.begin()->second,
            "a.txt"
        ),
        "a.txt missing from duplicate group"
    );

    require(
        contains_filename(
            duplicates.begin()->second,
            "b.txt"
        ),
        "b.txt missing from duplicate group"
    );
}


void test_empty_files()
{
    TestDirectory test_dir;

    write_file(test_dir.path() / "empty1.txt", "");
    write_file(test_dir.path() / "empty2.txt", "");
    write_file(test_dir.path() / "empty3.txt", "");

    auto groups =
        dupfind::scan_files_by_size(test_dir.path());

    auto duplicates =
        dupfind::find_duplicates(groups);

    require(
        duplicates.size() == 1,
        "Expected one duplicate group for empty files"
    );

    require(
        duplicates.begin()->second.size() == 3,
        "Expected all three empty files in the group"
    );
}


void test_nested_directories()
{
    TestDirectory test_dir;

    fs::create_directories(
        test_dir.path() / "documents" / "backup"
    );

    write_file(test_dir.path() / "a.txt", "same content");

    write_file(
        test_dir.path() / "documents" / "b.txt",
        "same content"
    );

    write_file(
        test_dir.path() / "documents" / "backup" / "c.txt",
        "same content"
    );

    auto groups =
        dupfind::scan_files_by_size(test_dir.path());

    auto duplicates =
        dupfind::find_duplicates(groups);

    require(
        duplicates.size() == 1,
        "Nested duplicate files were not detected"
    );

    require(
        duplicates.begin()->second.size() == 3,
        "Expected three nested duplicate files"
    );
}


void test_large_files()
{
    TestDirectory test_dir;

    fs::path first =
        test_dir.path() / "large1.bin";

    fs::path second =
        test_dir.path() / "large2.bin";

    std::string content(
        2 * 1024 * 1024,
        'A'
    );

    write_file(first, content);
    write_file(second, content);

    auto groups =
        dupfind::scan_files_by_size(test_dir.path());

    auto duplicates =
        dupfind::find_duplicates(groups);

    require(
        duplicates.size() == 1,
        "Large duplicate files were not detected"
    );

    require(
        duplicates.begin()->second.size() == 2,
        "Expected two large duplicate files"
    );
}


void test_different_content_same_size()
{
    TestDirectory test_dir;

    write_file(test_dir.path() / "first.txt", "hello");
    write_file(test_dir.path() / "second.txt", "world");

    auto groups =
        dupfind::scan_files_by_size(test_dir.path());

    auto duplicates =
        dupfind::find_duplicates(groups);

    require(
        duplicates.empty(),
        "Different content files were incorrectly marked as duplicates"
    );
}


void test_empty_directory()
{
    TestDirectory test_dir;

    auto groups =
        dupfind::scan_files_by_size(test_dir.path());

    require(
        groups.empty(),
        "Empty directory should produce no file groups"
    );
}


void test_single_file()
{
    TestDirectory test_dir;

    write_file(test_dir.path() / "single.txt", "only one file");

    auto groups =
        dupfind::scan_files_by_size(test_dir.path());

    auto duplicates =
        dupfind::find_duplicates(groups);

    require(
        duplicates.empty(),
        "Single file should not produce duplicates"
    );
}


void test_invalid_directory()
{
    TestDirectory test_dir;

    fs::path invalid_path =
        test_dir.path() / "does_not_exist";

    bool exception_thrown = false;

    try
    {
        dupfind::scan_files_by_size(invalid_path);
    }
    catch (const std::exception&)
    {
        exception_thrown = true;
    }

    require(
        exception_thrown,
        "Invalid directory should produce an exception"
    );
}


// --------------------------------------------------
// Test Runner
// --------------------------------------------------

int main()
{
    using TestCase =
        std::pair<std::string, std::function<void()>>;

    std::vector<TestCase> tests =
    {
        {"File Size Grouping", test_file_size_grouping},
        {"SHA-256 Hash", test_sha256_hash},
        {"Empty File Hash", test_empty_file_hash},
        {"Duplicate Detection", test_duplicate_detection},
        {"Empty Files", test_empty_files},
        {"Nested Directories", test_nested_directories},
        {"Large Files", test_large_files},
        {"Different Content Same Size", test_different_content_same_size},
        {"Empty Directory", test_empty_directory},
        {"Single File", test_single_file},
        {"Invalid Directory", test_invalid_directory}
    };

    int passed = 0;
    int failed = 0;

    std::cout << "\n========== DUPFIND TEST SUITE ==========\n";

    for (const auto& [name, test] : tests)
    {
        try
        {
            test();

            std::cout << "[PASS] " << name << '\n';

            ++passed;
        }
        catch (const std::exception& error)
        {
            std::cout << "[FAIL] " << name
                      << " : " << error.what() << '\n';

            ++failed;
        }
    }

    std::cout << "\n========== TEST SUMMARY ==========\n";

    std::cout << "Total Tests : " << tests.size() << '\n';
    std::cout << "Passed      : " << passed << '\n';
    std::cout << "Failed      : " << failed << '\n';

    return failed == 0 ? 0 : 1;
}
