#include "diku/io.hpp"

#include <filesystem>
#include <iostream>
#include <stdexcept>

namespace {

void expect_true(bool value, const char* message) {
    if (!value) {
        throw std::runtime_error(message);
    }
}

void test_are_roundtrip(const std::filesystem::path& are_path) {
    diku::World original;
    diku::load_are(original, are_path);

    const auto temp_are = std::filesystem::temp_directory_path() / "dikuedit-test.are";
    diku::save_are(original, temp_are);
    diku::World roundtrip;
    diku::load_are(roundtrip, temp_are);

    expect_true(!roundtrip.rooms.empty() || original.rooms.empty(), "rooms roundtrip failed");
    expect_true(roundtrip.mobs.size() == original.mobs.size(), "mob count mismatch");
    expect_true(roundtrip.objects.size() == original.objects.size(), "object count mismatch");
}

void test_diku_roundtrip(const std::filesystem::path& directory) {
    diku::World original;
    diku::load_diku_native(original, directory);

    const auto temp_dir = std::filesystem::temp_directory_path() / "dikuedit-diku-test";
    std::filesystem::create_directories(temp_dir);
    diku::save_diku_native(original, temp_dir / "30");

    diku::World roundtrip;
    diku::load_diku_native(roundtrip, temp_dir);

    expect_true(!roundtrip.rooms.empty(), "diku rooms missing");
    expect_true(!roundtrip.mobs.empty(), "diku mobs missing");
    expect_true(!roundtrip.objects.empty(), "diku objects missing");
    expect_true(!roundtrip.specials.empty(), "diku specials missing");
}

} // namespace

int main(int argc, char** argv) {
    try {
        if (argc < 2) {
            std::cerr << "Usage: diku-core-tests <are-file-or-diku-directory>\n";
            return 1;
        }

        const std::filesystem::path input = argv[1];
        if (input.extension() == ".are") {
            test_are_roundtrip(input);
        } else {
            test_diku_roundtrip(input);
        }

        std::cout << "OK\n";
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "FAILED: " << ex.what() << '\n';
        return 1;
    }
}
