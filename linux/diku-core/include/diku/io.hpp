#pragma once

#include "world.hpp"

#include <filesystem>
#include <functional>
#include <string>

namespace diku {

using ProgressCallback = std::function<void(const std::string&)>;

struct DikuBundlePaths {
    std::filesystem::path zon;
    std::filesystem::path wld;
    std::filesystem::path mob;
    std::filesystem::path obj;
    std::filesystem::path shp;
    std::filesystem::path spe;
};

DikuBundlePaths bundle_paths_for_prefix(const std::filesystem::path& prefix);
DikuBundlePaths bundle_paths_for_directory(const std::filesystem::path& directory, int zone_number);

void load_are(World& world, const std::filesystem::path& path, ProgressCallback progress = {});
void save_are(const World& world, const std::filesystem::path& path, ProgressCallback progress = {});

void load_diku_bundle(World& world, const DikuBundlePaths& paths, ProgressCallback progress = {});
void save_diku_bundle(const World& world, const DikuBundlePaths& paths, ProgressCallback progress = {});

void load_diku_native(World& world, const std::filesystem::path& input, ProgressCallback progress = {});
void save_diku_native(const World& world, const std::filesystem::path& output_prefix, ProgressCallback progress = {});

void convert_are_to_diku(const std::filesystem::path& are_path,
                         const std::filesystem::path& output_prefix,
                         ProgressCallback progress = {});

void convert_diku_to_are(const std::filesystem::path& input,
                         const std::filesystem::path& are_path,
                         ProgressCallback progress = {});

} // namespace diku
