#include "diku/io.hpp"

#include <filesystem>
#include <iostream>
#include <string>

namespace {

void usage() {
    std::cout
        << "Diku Edit Linux CLI\n\n"
        << "Usage:\n"
        << "  dikuedit info <file-or-directory>\n"
        << "  dikuedit load-are <file.are>\n"
        << "  dikuedit save-are <output.are>\n"
        << "  dikuedit load-diku <prefix-or-directory>\n"
        << "  dikuedit save-diku <output-prefix>\n"
        << "  dikuedit convert are-to-diku <file.are> <output-prefix>\n"
        << "  dikuedit convert diku-to-are <prefix-or-directory> <output.are>\n";
}

diku::World g_world;

void print_info(const diku::World& world) {
    std::cout << "Area: " << world.area.name << '\n';
    std::cout << "Zone: " << world.area.zone_number << '\n';
    std::cout << "Rooms: " << world.rooms.size() << '\n';
    std::cout << "Mobs: " << world.mobs.size() << '\n';
    std::cout << "Objects: " << world.objects.size() << '\n';
    std::cout << "Shops: " << world.shops.size() << '\n';
    std::cout << "Specials: " << world.specials.size() << '\n';
    std::cout << "Resets: " << world.resets.size() << '\n';
}

bool run_command(int argc, char** argv) {
    if (argc < 2) {
        usage();
        return false;
    }

    const std::string command = argv[1];
    try {
        if (command == "info") {
            if (argc < 3) {
                usage();
                return false;
            }
            const std::filesystem::path input = argv[2];
            if (input.extension() == ".are") {
                diku::load_are(g_world, input);
            } else {
                diku::load_diku_native(g_world, input);
            }
            print_info(g_world);
            return true;
        }

        if (command == "load-are") {
            if (argc < 3) {
                usage();
                return false;
            }
            diku::load_are(g_world, argv[2], [](const std::string& msg) {
                std::cout << msg << '\n';
            });
            print_info(g_world);
            return true;
        }

        if (command == "save-are") {
            if (argc < 3) {
                usage();
                return false;
            }
            diku::save_are(g_world, argv[2], [](const std::string& msg) {
                std::cout << msg << '\n';
            });
            return true;
        }

        if (command == "load-diku") {
            if (argc < 3) {
                usage();
                return false;
            }
            diku::load_diku_native(g_world, argv[2], [](const std::string& msg) {
                std::cout << msg << '\n';
            });
            print_info(g_world);
            return true;
        }

        if (command == "save-diku") {
            if (argc < 3) {
                usage();
                return false;
            }
            diku::save_diku_native(g_world, argv[2], [](const std::string& msg) {
                std::cout << msg << '\n';
            });
            return true;
        }

        if (command == "convert") {
            if (argc < 5) {
                usage();
                return false;
            }
            const std::string direction = argv[2];
            if (direction == "are-to-diku") {
                diku::convert_are_to_diku(argv[3], argv[4], [](const std::string& msg) {
                    std::cout << msg << '\n';
                });
            } else if (direction == "diku-to-are") {
                diku::convert_diku_to_are(argv[3], argv[4], [](const std::string& msg) {
                    std::cout << msg << '\n';
                });
            } else {
                usage();
                return false;
            }
            return true;
        }

        usage();
        return false;
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << '\n';
        return false;
    }
}

} // namespace

int main(int argc, char** argv) {
    return run_command(argc, argv) ? 0 : 1;
}
