#include "diku/io.hpp"

namespace diku {

void convert_are_to_diku(const std::filesystem::path& are_path,
                         const std::filesystem::path& output_prefix,
                         ProgressCallback progress) {
    World world;
    load_are(world, are_path, progress);
    save_diku_native(world, output_prefix, progress);
}

void convert_diku_to_are(const std::filesystem::path& input,
                         const std::filesystem::path& are_path,
                         ProgressCallback progress) {
    World world;
    load_diku_native(world, input, progress);
    save_are(world, are_path, progress);
}

} // namespace diku
