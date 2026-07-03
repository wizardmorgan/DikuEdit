#include "diku/io.hpp"

#include "diku/fread.hpp"

#include <algorithm>
#include <cstdio>
#include <filesystem>

namespace diku {

namespace {

FILE* open_read(const std::filesystem::path& path) {
    if (!std::filesystem::exists(path)) {
        return nullptr;
    }
    FILE* fp = std::fopen(path.string().c_str(), "r");
    if (!fp) {
        throw ParseError("Unable to open file for reading: " + path.string());
    }
    return fp;
}

FILE* open_write(const std::filesystem::path& path) {
    std::error_code ec;
    if (path.has_parent_path()) {
        std::filesystem::create_directories(path.parent_path(), ec);
    }
    FILE* fp = std::fopen(path.string().c_str(), "w");
    if (!fp) {
        throw ParseError("Unable to open file for writing: " + path.string());
    }
    return fp;
}

void write_string(FILE* fp, const std::string& value) {
    std::fprintf(fp, "%s~", value.c_str());
}

int infer_zone_number(const World& world) {
    if (world.area.zone_number > 0) {
        return world.area.zone_number;
    }
    if (world.area.uvnum > 0) {
        return world.area.uvnum / 100;
    }
    if (!world.rooms.empty()) {
        return world.rooms.front().vnum / 100;
    }
    return 1;
}

int infer_top_room(const World& world) {
    if (world.area.top_room > 0) {
        return world.area.top_room;
    }
    if (world.area.uvnum > 0) {
        return world.area.uvnum;
    }
    int top = 0;
    for (const auto& room : world.rooms) {
        top = std::max(top, room.vnum);
    }
    return top;
}

void load_wld(World& world, const std::filesystem::path& path) {
    FILE* fp = open_read(path);
    if (!fp) {
        return;
    }

    while (true) {
        if (fread_letter(fp) != '#') {
            throw ParseError("Expected # in .wld file");
        }
        const int vnum = fread_number(fp);
        if (vnum == 0) {
            break;
        }

        Room room;
        room.vnum = vnum;
        room.name = fread_string(fp);
        room.description = fread_string(fp);
        room.zone_number = fread_number(fp);
        room.room_flags = fread_number(fp);
        room.sector_type = fread_number(fp);

        while (true) {
            const char letter = fread_letter(fp);
            if (letter == 'S' || letter == 's') {
                break;
            }
            if (letter == 'D') {
                Exit exit;
                exit.direction = fread_number(fp);
                exit.description = fread_string(fp);
                exit.keyword = fread_string(fp);
                exit.locks = fread_number(fp);
                exit.key = fread_number(fp);
                exit.dest = fread_number(fp);
                room.exits.push_back(exit);
            } else if (letter == 'E') {
                ExtraDesc extra;
                extra.keyword = fread_string(fp);
                extra.description = fread_string(fp);
                room.extra_descs.push_back(extra);
            } else {
                fread_to_eol(fp);
            }
        }

        world.rooms.push_back(room);
    }

    std::fclose(fp);
}

void save_wld(const World& world, const std::filesystem::path& path) {
    FILE* fp = open_write(path);
    for (const auto& room : world.rooms) {
        std::fprintf(fp, "#%d\n", room.vnum);
        write_string(fp, room.name);
        std::fprintf(fp, "\n");
        write_string(fp, room.description);
        std::fprintf(fp, "\n");
        std::fprintf(fp, "%d %d %d\n",
                     room.zone_number > 0 ? room.zone_number : infer_zone_number(world),
                     room.room_flags,
                     room.sector_type);
        for (const auto& exit : room.exits) {
            std::fprintf(fp, "D%d\n", exit.direction);
            write_string(fp, exit.description);
            std::fprintf(fp, "\n");
            write_string(fp, exit.keyword);
            std::fprintf(fp, "\n");
            std::fprintf(fp, "%d %d %d\n", exit.locks, exit.key, exit.dest);
        }
        for (const auto& extra : room.extra_descs) {
            std::fprintf(fp, "E\n");
            write_string(fp, extra.keyword);
            std::fprintf(fp, "\n");
            write_string(fp, extra.description);
            std::fprintf(fp, "\n");
        }
        std::fprintf(fp, "S\n");
    }
    std::fprintf(fp, "#0\n");
    std::fclose(fp);
}

void load_mob(World& world, const std::filesystem::path& path) {
    FILE* fp = open_read(path);
    if (!fp) {
        return;
    }

    while (true) {
        if (fread_letter(fp) != '#') {
            throw ParseError("Expected # in .mob file");
        }
        const int vnum = fread_number(fp);
        if (vnum == 0) {
            break;
        }

        Mob mob;
        mob.vnum = vnum;
        mob.keywords = fread_string(fp);
        mob.short_desc = fread_string(fp);
        mob.long_desc = fread_string(fp);
        mob.description = fread_string(fp);
        mob.act = fread_number(fp);
        mob.affected_by[0] = fread_number(fp);
        mob.alignment = fread_number(fp);

        const char type = fread_letter(fp);
        mob.mob_type = type;
        if (type == 'S') {
            mob.level = fread_number(fp);
            (void)fread_word(fp);
            (void)fread_word(fp);
            (void)fread_word(fp);
            (void)fread_word(fp);
            mob.gold = fread_number(fp);
            mob.position = fread_number(fp);
            mob.default_pos = fread_number(fp);
            mob.sex = fread_number(fp);
        } else {
            mob.race_key = fread_word(fp);
            mob.hometown = fread_number(fp);
            mob.mob_class = fread_number(fp);
            mob.level = fread_number(fp);
            for (int i = 0; i < 11; ++i) {
                fread_number(fp);
            }
            fread_word(fp);
            fread_number(fp);
            fread_number(fp);
            fread_number(fp);
            mob.sex = fread_number(fp);
        }

        world.mobs.push_back(mob);
    }

    std::fclose(fp);
}

void save_mob(const World& world, const std::filesystem::path& path) {
    FILE* fp = open_write(path);
    for (const auto& mob : world.mobs) {
        std::fprintf(fp, "#%d\n", mob.vnum);
        write_string(fp, mob.keywords);
        std::fprintf(fp, "\n");
        write_string(fp, mob.short_desc);
        std::fprintf(fp, "\n");
        write_string(fp, mob.long_desc);
        std::fprintf(fp, "\n");
        write_string(fp, mob.description);
        std::fprintf(fp, "\n");

        if (!mob.race_key.empty()) {
            std::fprintf(fp, "%d %d %d %d S\n",
                         mob.act,
                         mob.affected_by[0],
                         mob.affected_by[1],
                         mob.alignment);
            std::fprintf(fp, "%s %d %d\n",
                         mob.race_key.c_str(),
                         mob.hometown,
                         mob.mob_class);
            std::fprintf(fp, "%d 0 0 1d1+1 1d1+1\n", mob.level);
            std::fprintf(fp, "0.0.0.0 0\n");
            std::fprintf(fp, "%d 0 %d\n", mob.position, mob.sex);
        } else {
            std::fprintf(fp, "%d %d %d S\n", mob.act, mob.affected_by[0], mob.alignment);
            std::fprintf(fp, "%d %d %d %d %d\n",
                         mob.level,
                         mob.hit_dice,
                         mob.mana_dice,
                         mob.ac_dice,
                         mob.dam_dice);
            std::fprintf(fp, "%d\n", mob.gold);
            std::fprintf(fp, "%d %d %d\n", mob.position, mob.default_pos, mob.sex);
        }
    }
    std::fprintf(fp, "#0\n");
    std::fclose(fp);
}

void load_obj(World& world, const std::filesystem::path& path) {
    FILE* fp = open_read(path);
    if (!fp) {
        return;
    }

    while (true) {
        if (fread_letter(fp) != '#') {
            throw ParseError("Expected # in .obj file");
        }
        const int vnum = fread_number(fp);
        if (vnum == 0) {
            break;
        }

        Obj obj;
        obj.vnum = vnum;
        obj.keywords = fread_string(fp);
        obj.short_desc = fread_string(fp);
        obj.long_desc = fread_string(fp);
        obj.action_desc = fread_string(fp);
        obj.item_type = fread_number(fp);
        obj.extra_flags = fread_number(fp);
        obj.wear_flags = fread_number(fp);
        obj.weight = fread_number(fp);
        obj.cost = fread_number(fp);
        obj.rent = fread_number(fp);
        obj.values[0] = fread_number(fp);
        obj.values[1] = fread_number(fp);
        obj.values[2] = fread_number(fp);
        obj.values[3] = fread_number(fp);

        while (true) {
            const int next = std::fgetc(fp);
            if (next == EOF) {
                break;
            }
            if (next == '#') {
                std::ungetc(next, fp);
                break;
            }
            std::ungetc(next, fp);
            const char letter = fread_letter(fp);
            if (letter == '#') {
                std::ungetc('#', fp);
                break;
            }
            if (letter == 'E') {
                ExtraDesc extra;
                extra.keyword = fread_string(fp);
                extra.description = fread_string(fp);
                obj.extra_descs.push_back(extra);
            } else if (letter == 'A') {
                ObjAffect affect;
                affect.location = fread_number(fp);
                affect.modifier = fread_number(fp);
                if (obj.applies[0].location == 0 && obj.applies[0].modifier == 0) {
                    obj.applies[0] = affect;
                } else {
                    obj.applies[1] = affect;
                }
            } else {
                fread_to_eol(fp);
            }
        }

        world.objects.push_back(obj);
    }

    std::fclose(fp);
}

void save_obj(const World& world, const std::filesystem::path& path) {
    FILE* fp = open_write(path);
    for (const auto& obj : world.objects) {
        std::fprintf(fp, "#%d\n", obj.vnum);
        write_string(fp, obj.keywords);
        std::fprintf(fp, "\n");
        write_string(fp, obj.short_desc);
        std::fprintf(fp, "\n");
        write_string(fp, obj.long_desc);
        std::fprintf(fp, "\n");
        write_string(fp, obj.action_desc);
        std::fprintf(fp, "\n");

        if (obj.material || obj.size || obj.volume || obj.craftsmanship || obj.anti_flags) {
            std::fprintf(fp, "%d %d %d %d %d %d %d %d %d %d %d\n",
                         obj.item_type,
                         obj.material,
                         obj.size,
                         obj.volume,
                         obj.craftsmanship,
                         obj.extra_flags3,
                         obj.extra_flags,
                         obj.wear_flags,
                         obj.extra_flags2,
                         obj.anti_flags,
                         obj.anti_flags2);
            std::fprintf(fp, "%d %d %d %d %d %d %d %d\n",
                         obj.values[0], obj.values[1], obj.values[2], obj.values[3],
                         obj.values[4], obj.values[5], obj.values[6], obj.values[7]);
            std::fprintf(fp, "%d %d %d %d %d %d %d\n",
                         obj.weight, obj.cost, obj.condition,
                         obj.affected_by[0], obj.affected_by[1], obj.affected_by[2], obj.affected_by[3]);
        } else {
            std::fprintf(fp, "%d %d %d %d %d %d\n",
                         obj.item_type,
                         obj.extra_flags,
                         obj.wear_flags,
                         obj.weight,
                         obj.cost,
                         obj.rent);
            std::fprintf(fp, "%d %d %d %d\n",
                         obj.values[0], obj.values[1], obj.values[2], obj.values[3]);
        }

        for (const auto& extra : obj.extra_descs) {
            std::fprintf(fp, "E\n");
            write_string(fp, extra.keyword);
            std::fprintf(fp, "\n");
            write_string(fp, extra.description);
            std::fprintf(fp, "\n");
        }
        for (const auto& affect : obj.applies) {
            if (affect.location || affect.modifier) {
                std::fprintf(fp, "A\n%d %d\n", affect.location, affect.modifier);
            }
        }
    }
    std::fprintf(fp, "#0\n");
    std::fclose(fp);
}

void load_zon(World& world, const std::filesystem::path& path) {
    FILE* fp = open_read(path);
    if (!fp) {
        return;
    }

    if (fread_letter(fp) != '#') {
        throw ParseError("Expected # in .zon file");
    }
    world.area.zone_number = fread_number(fp);
    world.area.name = fread_string(fp);
    world.area.top_room = fread_number(fp);
    world.area.lifespan = fread_number(fp);
    world.area.resetmode = fread_number(fp);
    world.area.llifespan = world.area.lifespan;
    world.area.ulifespan = world.area.lifespan;

    while (true) {
        char letter = fread_letter(fp);
        if (letter == 'S') {
            break;
        }
        if (letter == '*') {
            ResetCommand reset;
            reset.command = '*';
            std::string comment;
            int c;
            while ((c = std::fgetc(fp)) != '\n' && c != EOF) {
                comment.push_back(static_cast<char>(c));
            }
            reset.comment = comment;
            world.resets.push_back(reset);
            continue;
        }

        ResetCommand reset;
        reset.command = letter;
        reset.arg0 = fread_number(fp);
        reset.arg1 = fread_number(fp);
        reset.arg2 = fread_number(fp);
        reset.arg3 = fread_number(fp);
        if (letter == 'M' || letter == 'O') {
            reset.arg4 = fread_number(fp);
        }
        fread_to_eol(fp);
        world.resets.push_back(reset);
    }

    std::fclose(fp);
}

void save_zon(const World& world, const std::filesystem::path& path) {
    FILE* fp = open_write(path);
    const int zone = infer_zone_number(world);
    const int top = infer_top_room(world);
    const int lifespan = world.area.lifespan > 0 ? world.area.lifespan : 15;
    const int resetmode = world.area.resetmode;

    std::fprintf(fp, "#%d\n", zone);
    write_string(fp, world.area.name.empty() ? "Unnamed Zone" : world.area.name);
    std::fprintf(fp, "\n");
    std::fprintf(fp, "%d %d %d\n", top, lifespan, resetmode);

    for (const auto& reset : world.resets) {
        if (reset.command == '*') {
            std::fprintf(fp, "*%s\n", reset.comment.c_str());
            continue;
        }
        if (reset.command == 'M' || reset.command == 'O') {
            std::fprintf(fp, "%c %d %d %d %d %d\n",
                         reset.command,
                         reset.arg0, reset.arg1, reset.arg2, reset.arg3, reset.arg4);
        } else {
            std::fprintf(fp, "%c %d %d %d %d\n",
                         reset.command,
                         reset.arg0, reset.arg1, reset.arg2, reset.arg3);
        }
    }
    std::fprintf(fp, "S\n");
    std::fclose(fp);
}

void load_shp(World& world, const std::filesystem::path& path) {
    FILE* fp = open_read(path);
    if (!fp) {
        return;
    }

  std::string header = fread_string(fp);
  (void)header;

    while (true) {
        if (fread_letter(fp) != '#') {
            break;
        }
        const int keeper = fread_number(fp);
        if (fread_letter(fp) != '~') {
            throw ParseError("Expected ~ after shop keeper in .shp");
        }
        if (keeper == 0) {
            break;
        }

        Shop shop;
        shop.keeper = keeper;
        while (true) {
            const int item = fread_number(fp);
            if (item <= 0) {
                break;
            }
            for (int i = 0; i < MAX_SELL; ++i) {
                if (shop.sell_items[i] == 0) {
                    shop.sell_items[i] = item;
                    break;
                }
            }
        }

        const int sell_whole = fread_number(fp);
        const char dot = fread_letter(fp);
        const int sell_frac = fread_number(fp);
        shop.profit_sell = sell_whole * 100 + (dot == '.' ? sell_frac : 0);

        const int buy_whole = fread_number(fp);
        const char dot2 = fread_letter(fp);
        const int buy_frac = fread_number(fp);
        shop.profit_buy = buy_whole * 100 + (dot2 == '.' ? buy_frac : 0);

        while (true) {
            const int buy_type = fread_number(fp);
            if (buy_type <= 0) {
                break;
            }
            for (int i = 0; i < MAX_BUY; ++i) {
                if (shop.buy_types[i] == 0) {
                    shop.buy_types[i] = buy_type;
                    break;
                }
            }
        }

        for (int i = 0; i < 7; ++i) {
            shop.shop_strings[i] = fread_string(fp);
        }

        fread_number(fp);
        fread_number(fp);
        shop.open_hour = fread_number(fp);
        shop.close_hour = fread_number(fp);
        fread_to_eol(fp);
        world.shops.push_back(shop);
    }

    std::fclose(fp);
}

void save_shp(const World& world, const std::filesystem::path& path) {
    FILE* fp = open_write(path);
    std::fprintf(fp, "DikuMUD Shop File~\n");
    for (const auto& shop : world.shops) {
        std::fprintf(fp, "#%d~\n", shop.keeper);
        for (int i = 0; i < MAX_SELL; ++i) {
            if (shop.sell_items[i] <= 0) {
                break;
            }
            std::fprintf(fp, "%d\n", shop.sell_items[i]);
        }
        std::fprintf(fp, "-1\n");
        std::fprintf(fp, "%d.%02d\n", shop.profit_sell / 100, shop.profit_sell % 100);
        std::fprintf(fp, "%d.%02d\n", shop.profit_buy / 100, shop.profit_buy % 100);
        for (int i = 0; i < MAX_BUY; ++i) {
            if (shop.buy_types[i] <= 0) {
                break;
            }
            std::fprintf(fp, "%d\n", shop.buy_types[i]);
        }
        std::fprintf(fp, "-1\n");
        for (int i = 0; i < 7; ++i) {
            write_string(fp, shop.shop_strings[i]);
            std::fprintf(fp, "\n");
        }
        std::fprintf(fp, "0 0 0 0 0\n");
        std::fprintf(fp, "%d %d\n", shop.open_hour, shop.close_hour);
    }
    std::fprintf(fp, "$~\n");
    std::fclose(fp);
}

void load_spe(World& world, const std::filesystem::path& path) {
    FILE* fp = open_read(path);
    if (!fp) {
        return;
    }

    while (true) {
        const char letter = fread_letter(fp);
        if (letter == 'S') {
            break;
        }
        if (letter == 'M') {
            Special special;
            special.mob_vnum = fread_number(fp);
            special.function = fread_word(fp);
            world.specials.push_back(special);
        } else {
            fread_to_eol(fp);
        }
    }

    std::fclose(fp);
}

void save_spe(const World& world, const std::filesystem::path& path) {
    FILE* fp = open_write(path);
    for (const auto& special : world.specials) {
        std::fprintf(fp, "M %d %s\n", special.mob_vnum, special.function.c_str());
    }
    std::fprintf(fp, "S\n");
    std::fclose(fp);
}

} // namespace

DikuBundlePaths bundle_paths_for_prefix(const std::filesystem::path& prefix) {
    const auto stem = prefix.stem().string();
    const auto parent = prefix.has_parent_path() ? prefix.parent_path() : std::filesystem::path(".");
    const std::string base = stem.empty() ? prefix.string() : stem;
    return {
        parent / (base + ".zon"),
        parent / (base + ".wld"),
        parent / (base + ".mob"),
        parent / (base + ".obj"),
        parent / (base + ".shp"),
        parent / (base + ".spe"),
    };
}

DikuBundlePaths bundle_paths_for_directory(const std::filesystem::path& directory, int zone_number) {
    const std::string base = std::to_string(zone_number);
    return bundle_paths_for_prefix(directory / base);
}

void load_diku_bundle(World& world, const DikuBundlePaths& paths, ProgressCallback progress) {
    world.clear();
    if (progress) {
        progress("Loading Diku native bundle");
    }
    auto load_step = [&](const char* label, const auto& fn) {
        try {
            fn();
        } catch (const ParseError& ex) {
            throw ParseError(std::string(label) + ": " + ex.what());
        }
    };

    load_step("zon", [&] { load_zon(world, paths.zon); });
    load_step("wld", [&] { load_wld(world, paths.wld); });
    load_step("mob", [&] { load_mob(world, paths.mob); });
    load_step("obj", [&] { load_obj(world, paths.obj); });
    load_step("shp", [&] { load_shp(world, paths.shp); });
    load_step("spe", [&] { load_spe(world, paths.spe); });
}

void save_diku_bundle(const World& world, const DikuBundlePaths& paths, ProgressCallback progress) {
    if (progress) {
        progress("Saving Diku native bundle");
    }
    save_zon(world, paths.zon);
    save_wld(world, paths.wld);
    save_mob(world, paths.mob);
    save_obj(world, paths.obj);
    if (!world.shops.empty()) {
        save_shp(world, paths.shp);
    }
    if (!world.specials.empty()) {
        save_spe(world, paths.spe);
    }
}

void load_diku_native(World& world, const std::filesystem::path& input, ProgressCallback progress) {
    if (std::filesystem::is_directory(input)) {
        int zone = world.area.zone_number;
        for (const auto& entry : std::filesystem::directory_iterator(input)) {
            if (entry.path().extension() == ".zon") {
                zone = std::stoi(entry.path().stem().string());
                break;
            }
        }
        if (zone <= 0) {
            zone = 1;
        }
        load_diku_bundle(world, bundle_paths_for_directory(input, zone), progress);
        return;
    }

    const auto ext = input.extension().string();
    if (ext == ".zon" || ext == ".wld" || ext == ".mob" || ext == ".obj" || ext == ".shp" || ext == ".spe") {
        load_diku_bundle(world, bundle_paths_for_prefix(input), progress);
        return;
    }

    throw ParseError("Unsupported Diku native input: " + input.string());
}

void save_diku_native(const World& world, const std::filesystem::path& output_prefix, ProgressCallback progress) {
    save_diku_bundle(world, bundle_paths_for_prefix(output_prefix), progress);
}

} // namespace diku
