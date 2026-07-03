#include "diku/io.hpp"

#include "diku/fread.hpp"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <sstream>

namespace diku {

namespace {

bool is_file_space(int c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\f' || c == '\v';
}

FILE* open_read(const std::filesystem::path& path) {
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

std::string strip_ansi(const std::string& input) {
    std::string out;
    out.reserve(input.size());
    for (size_t i = 0; i < input.size(); ++i) {
        if (input[i] == '&' && i + 1 < input.size()) {
            ++i;
            continue;
        }
        out.push_back(input[i]);
    }
    return out;
}

void write_string(FILE* fp, const std::string& value) {
    std::fprintf(fp, "%s~", value.c_str());
}

int locks_from_exit_info(int exit_info) {
    if (exit_info == 0) return 0;
    if ((exit_info & 0x03) == 0x03) return 2;
    if ((exit_info & 0x03) == 0x01) return 1;
    if (exit_info & 0x40) return 4;
    return 1;
}

int exit_info_from_locks(int locks) {
    switch (locks) {
    case 0: return 0;
    case 1: return 0x03;
    case 2: return 0x07;
    case 3: return 0x70B;
    case 4: return 0x43;
    case 5: return 0x43;
    case 6: return 0x47;
    case 7: return 0x747;
    default: return locks > 0 ? 0x03 : 0;
    }
}

void read_area_section(World& world, FILE* fp) {
    auto& area = world.area;
    while (true) {
        const std::string key = fread_word(fp);
        if (key == "End") {
            break;
        }
        if (key == "Name") {
            area.name = fread_string(fp);
        } else if (key == "Author") {
            area.author = fread_string(fp);
        } else if (key == "Builders") {
            area.builders = fread_string(fp);
        } else if (key == "Levels") {
            area.llv = fread_number(fp);
            area.ulv = fread_number(fp);
        } else if (key == "Security") {
            area.security = fread_number(fp);
        } else if (key == "VNUMs") {
            area.lvnum = fread_number(fp);
            area.uvnum = fread_number(fp);
        } else if (key == "Recall") {
            area.recall = fread_number(fp);
        } else if (key == "Reset") {
            area.resetmsg = fread_string(fp);
        } else {
            fread_to_eol(fp);
        }
    }
}

void read_bast_rooms(World& world, FILE* fp) {
    while (true) {
        if (fread_letter(fp) != '#') {
            throw ParseError("Expected # in room section");
        }
        const int vnum = fread_number(fp);
        if (vnum == 0) {
            break;
        }

        Room room;
        room.vnum = vnum;
        room.name = fread_string(fp);
        room.description = fread_string(fp);
        room.room_flags2 = fread_number(fp);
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
            } else if (letter == 'F') {
                room.fall_chance = fread_number(fp);
            } else if (letter == 'C') {
                room.current = fread_number(fp);
                room.current_dir = fread_number(fp);
            } else if (letter == 'M') {
                fread_number(fp);
                fread_number(fp);
            } else {
                fread_to_eol(fp);
            }
        }

        world.rooms.push_back(room);
    }
}

void read_bast_mobs(World& world, FILE* fp) {
    while (true) {
        if (fread_letter(fp) != '#') {
            throw ParseError("Expected # in mob section");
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
        mob.act = fread_number(fp) | 8;
        mob.affected_by[0] = fread_number(fp);
        mob.affected_by[1] = fread_number(fp);
        mob.affected_by[2] = fread_number(fp);
        mob.affected_by[3] = fread_number(fp);
        mob.alignment = fread_number(fp);

        const char type = fread_letter(fp);
        mob.mob_type = type;
        mob.race_key = fread_word(fp);
        mob.hometown = fread_number(fp);
        mob.mob_class = fread_number(fp);
        mob.level = fread_number(fp);
        fread_to_eol(fp);
        fread_to_eol(fp);
        mob.position = fread_number(fp);
        fread_number(fp);
        mob.sex = fread_number(fp);

        if (type != 'S' && type != 'C') {
            throw ParseError("Unsupported mob type in .are file");
        }

        const int next = std::fgetc(fp);
        if (next != EOF) {
            std::ungetc(next, fp);
            if (next == '>') {
                fread_to_eol(fp);
            }
        }

        world.mobs.push_back(mob);
    }
}

void read_bast_objects(World& world, FILE* fp) {
    while (true) {
        if (fread_letter(fp) != '#') {
            throw ParseError("Expected # in object section");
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
        obj.material = fread_number(fp);
        obj.size = fread_number(fp);
        obj.volume = fread_number(fp);
        obj.craftsmanship = fread_number(fp);
        obj.extra_flags3 = fread_number(fp);
        obj.extra_flags = fread_number(fp);
        obj.wear_flags = fread_number(fp);
        obj.extra_flags2 = fread_number(fp);
        obj.anti_flags = fread_number(fp);
        obj.anti_flags2 = fread_number(fp);

        for (int i = 0; i < MAX_ITEM_VALUE; ++i) {
            obj.values[i] = fread_number(fp);
        }

        obj.weight = fread_number(fp);
        obj.cost = fread_number(fp);
        obj.condition = fread_number(fp);

        while (true) {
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
                if (obj.applies[0].location == 0) {
                    obj.applies[0] = affect;
                } else {
                    obj.applies[1] = affect;
                }
            } else if (letter == 'T') {
                fread_number(fp);
                fread_number(fp);
                fread_number(fp);
                fread_number(fp);
            } else {
                std::ungetc(letter, fp);
                obj.affected_by[0] = fread_number(fp);
                obj.affected_by[1] = fread_number(fp);
                obj.affected_by[2] = fread_number(fp);
                obj.affected_by[3] = fread_number(fp);
            }
        }

        world.objects.push_back(obj);
    }
}

void read_bast_resets(World& world, FILE* fp) {
    if (fread_letter(fp) != '#') {
        throw ParseError("Expected # before zone number in resets");
    }
    world.area.zone_number = fread_number(fp);
    world.area.resetmsg = fread_string(fp);
    world.area.llifespan = fread_number(fp);
    world.area.ulifespan = fread_number(fp);
    world.area.resetmode = fread_number(fp);
    world.area.lifespan = world.area.ulifespan;
    world.area.top_room = world.area.uvnum;
    fread_number(fp);
    fread_number(fp);
    fread_number(fp);

    while (true) {
        char letter = fread_letter(fp);
        if (letter == 'S') {
            break;
        }
        if (letter == '*') {
            ResetCommand reset;
            reset.command = '*';
            std::ostringstream comment;
            int c;
            while ((c = std::fgetc(fp)) != '\n' && c != EOF) {
                comment << static_cast<char>(c);
            }
            reset.comment = comment.str();
            world.resets.push_back(reset);
            continue;
        }

        ResetCommand reset;
        reset.command = letter;
        reset.arg0 = fread_number(fp);
        reset.arg1 = fread_number(fp);
        reset.arg2 = fread_number(fp);
        reset.arg3 = fread_number(fp);
        reset.arg4 = fread_number(fp);
        reset.arg5 = fread_number(fp);
        reset.arg6 = fread_number(fp);
        reset.arg7 = fread_number(fp);
        fread_to_eol(fp);
        world.resets.push_back(reset);
    }
}

void read_bast_shops(World& world, FILE* fp) {
    while (true) {
        if (fread_letter(fp) != '#') {
            throw ParseError("Expected # in shop section");
        }
        const int keeper = fread_number(fp);
        if (fread_letter(fp) != '~') {
            throw ParseError("Expected ~ after shop keeper");
        }
        if (fread_letter(fp) != 'N') {
            if (keeper == 0) {
                break;
            }
            throw ParseError("Expected N in shop section");
        }
        if (keeper == 0) {
            break;
        }

        Shop shop;
        shop.keeper = keeper;
        for (int i = 0; i < MAX_SELL; ++i) {
            shop.sell_items[i] = fread_number(fp);
            if (shop.sell_items[i] == 0) {
                break;
            }
        }

        shop.profit_sell = fread_number(fp) * 100;
        if (fread_letter(fp) != '.') {
            throw ParseError("Expected decimal in shop profit_sell");
        }
        shop.profit_sell += fread_number(fp);

        shop.profit_buy = fread_number(fp) * 100;
        if (fread_letter(fp) != '.') {
            throw ParseError("Expected decimal in shop profit_buy");
        }
        shop.profit_buy += fread_number(fp);

        for (int i = 0; i < MAX_BUY; ++i) {
            shop.buy_types[i] = fread_number(fp);
            if (shop.buy_types[i] == 0) {
                break;
            }
        }

        for (int i = 0; i < 7; ++i) {
            shop.shop_strings[i] = fread_string(fp);
        }

        for (int i = 0; i < 5; ++i) {
            fread_number(fp);
        }
        shop.open_hour = fread_number(fp);
        shop.close_hour = fread_number(fp);
        for (int i = 0; i < 2; ++i) {
            fread_number(fp);
        }
        fread_letter(fp);
        fread_letter(fp);
        fread_letter(fp);
        fread_string(fp);
        fread_string(fp);
        fread_number(fp);
        fread_number(fp);
        fread_letter(fp);
        fread_number(fp);
        fread_string(fp);
        if (fread_letter(fp) != 'X') {
            throw ParseError("Expected X at end of shop");
        }
        fread_to_eol(fp);
        world.shops.push_back(shop);
    }
}

void read_bast_specials(World& world, FILE* fp) {
    while (true) {
        const char letter = fread_letter(fp);
        if (letter == 'S') {
            break;
        }
        if (letter == 'M' || letter == 'O') {
            Special special;
            special.mob_vnum = fread_number(fp);
            special.function = fread_word(fp);
            world.specials.push_back(special);
        } else {
            fread_to_eol(fp);
        }
    }
}

void write_area_section(FILE* fp, const World& world) {
    const auto& area = world.area;
    std::fprintf(fp, "#AREADATA\n");
    std::fprintf(fp, "Name        ");
    write_string(fp, area.name.empty() ? "Unnamed" : area.name);
    std::fprintf(fp, "\n");
    std::fprintf(fp, "Author      ");
    write_string(fp, area.author.empty() ? "Unknown" : area.author);
    std::fprintf(fp, "\n");
    std::fprintf(fp, "Levels      %d %d\n", area.llv, area.ulv);
    std::fprintf(fp, "Security    %d\n", area.security);
    std::fprintf(fp, "VNUMs       %d %d\n", area.lvnum, area.uvnum);
    if (!area.builders.empty()) {
        std::fprintf(fp, "Builders    ");
        write_string(fp, area.builders);
        std::fprintf(fp, "\n");
    }
    if (area.recall > 0) {
        std::fprintf(fp, "Recall      %d\n", area.recall);
    }
    if (!area.resetmsg.empty()) {
        std::fprintf(fp, "Reset       ");
        write_string(fp, area.resetmsg);
        std::fprintf(fp, "\n");
    }
    std::fprintf(fp, "End\n\n");
}

void write_bast_room(FILE* fp, const Room& room) {
    std::fprintf(fp, "#%d\n", room.vnum);
    write_string(fp, room.name);
    std::fprintf(fp, "\n");
    write_string(fp, room.description);
    std::fprintf(fp, "\n");
    std::fprintf(fp, "%d\t%d\t%d\n", room.room_flags2, room.room_flags, room.sector_type);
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
    if (room.fall_chance) {
        std::fprintf(fp, "F\n%d\n", room.fall_chance);
    }
    if (room.current) {
        std::fprintf(fp, "C\n%d %d\n", room.current, room.current_dir);
    }
    std::fprintf(fp, "S\n\n");
}

void write_bast_mob(FILE* fp, const Mob& mob) {
    std::fprintf(fp, "#%d\n", mob.vnum);
    write_string(fp, mob.keywords);
    std::fprintf(fp, "\n");
    write_string(fp, mob.short_desc);
    std::fprintf(fp, "\n");
    write_string(fp, mob.long_desc);
    std::fprintf(fp, "\n");
    write_string(fp, mob.description);
    std::fprintf(fp, "\n");
    std::fprintf(fp, "%d\t%d %d %d %d\t%d S\n",
                 mob.act,
                 mob.affected_by[0],
                 mob.affected_by[1],
                 mob.affected_by[2],
                 mob.affected_by[3],
                 mob.alignment);
    std::fprintf(fp, "%s\t%d %d\n",
                 mob.race_key.empty() ? "human" : mob.race_key.c_str(),
                 mob.hometown,
                 mob.mob_class);
    std::fprintf(fp, "%d\t 0 0 1d1+1 1d1+1\n", mob.level);
    std::fprintf(fp, "0.0.0.0 0\n");
    std::fprintf(fp, "%d 0 %d\n", mob.position, mob.sex);
}

void write_bast_object(FILE* fp, const Obj& obj) {
    std::fprintf(fp, "#%d\n", obj.vnum);
    write_string(fp, obj.keywords);
    std::fprintf(fp, "\n");
    write_string(fp, obj.short_desc);
    std::fprintf(fp, "\n");
    write_string(fp, obj.long_desc);
    std::fprintf(fp, "\n");
    write_string(fp, obj.action_desc);
    std::fprintf(fp, "\n");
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
    for (const auto& extra : obj.extra_descs) {
        std::fprintf(fp, "E\n");
        write_string(fp, extra.keyword);
        std::fprintf(fp, "\n");
        write_string(fp, extra.description);
        std::fprintf(fp, "\n");
    }
    if (obj.applies[0].location || obj.applies[0].modifier) {
        std::fprintf(fp, "A\n%d %d\n", obj.applies[0].location, obj.applies[0].modifier);
    }
    if (obj.applies[1].location || obj.applies[1].modifier) {
        std::fprintf(fp, "A\n%d %d\n", obj.applies[1].location, obj.applies[1].modifier);
    }
}

void write_bast_shop(FILE* fp, const Shop& shop) {
    std::fprintf(fp, "#%d~\nN\n", shop.keeper);
    for (int i = 0; i < MAX_SELL; ++i) {
        if (shop.sell_items[i] <= 0) {
            break;
        }
        std::fprintf(fp, "%d\n", shop.sell_items[i]);
    }
    std::fprintf(fp, "%d.%02d\n", shop.profit_sell / 100, shop.profit_sell % 100);
    std::fprintf(fp, "%d.%02d\n", shop.profit_buy / 100, shop.profit_buy % 100);
    for (int i = 0; i < MAX_BUY; ++i) {
        if (shop.buy_types[i] <= 0) {
            break;
        }
        std::fprintf(fp, "%d\n", shop.buy_types[i]);
    }
    for (int i = 0; i < 7; ++i) {
        write_string(fp, shop.shop_strings[i]);
        std::fprintf(fp, "\n");
    }
    std::fprintf(fp, "0 0 0 0 0\n");
    std::fprintf(fp, "%d %d 0 0\n", shop.open_hour, shop.close_hour);
    std::fprintf(fp, "NNN\n");
    write_string(fp, "");
    std::fprintf(fp, "\n");
    write_string(fp, "");
    std::fprintf(fp, "\n0 0 N 0 \n");
    write_string(fp, "");
    std::fprintf(fp, "\nX\n");
}

} // namespace

void load_are(World& world, const std::filesystem::path& path, ProgressCallback progress) {
    world.clear();
    world.area.path = path.string();

    FILE* fp = open_read(path);
    if (progress) {
        progress("Loading " + path.string());
    }

    while (true) {
        int peek = std::fgetc(fp);
        while (peek != EOF && is_file_space(peek)) {
            peek = std::fgetc(fp);
        }
        if (peek == EOF) {
            break;
        }
        std::ungetc(peek, fp);

        if (fread_letter(fp) != '#') {
            throw ParseError("Expected # in area file");
        }
        const std::string section = fread_word(fp);
        if (section == "$") {
            break;
        }
        if (section == "AREADATA" || section == "AREA") {
            read_area_section(world, fp);
        } else if (section == "BASTROOMS" || section == "ROOMS") {
            read_bast_rooms(world, fp);
        } else if (section == "BASTMOBS" || section == "MOBILES") {
            try {
                read_bast_mobs(world, fp);
            } catch (const ParseError& ex) {
                throw ParseError(std::string("MOBS: ") + ex.what());
            }
        } else if (section == "BASTOBJECTS" || section == "OBJECTS") {
            try {
                read_bast_objects(world, fp);
            } catch (const ParseError& ex) {
                throw ParseError(std::string("OBJECTS: ") + ex.what());
            }
        } else if (section == "BASTRESETS" || section == "RESETS") {
            read_bast_resets(world, fp);
        } else if (section == "BASTSHOPS" || section == "SHOPS") {
            read_bast_shops(world, fp);
        } else if (section == "SPECIALS") {
            read_bast_specials(world, fp);
        } else if (section == "QUESTS" || section == "MOBPROGS" || section == "HELPS") {
            char line[512];
            while (std::fgets(line, sizeof(line), fp)) {
                if (line[0] == '#' && line[1] == '$') {
                    break;
                }
            }
            continue;
        } else {
            throw ParseError("Unknown section in .are file: " + section);
        }
    }

    std::fclose(fp);

    if (world.area.top_room == 0 && world.area.uvnum > 0) {
        world.area.top_room = world.area.uvnum;
    }
    if (world.area.zone_number == 0 && world.area.uvnum > 0) {
        world.area.zone_number = world.area.uvnum / 100;
    }
}

void save_are(const World& world, const std::filesystem::path& path, ProgressCallback progress) {
    if (progress) {
        progress("Saving " + path.string());
    }

    FILE* fp = open_write(path);
    write_area_section(fp, world);

    std::fprintf(fp, "#BASTMOBS\n\n");
    for (const auto& mob : world.mobs) {
        write_bast_mob(fp, mob);
    }
    std::fprintf(fp, "#0\n\n");

    std::fprintf(fp, "#BASTOBJECTS\n\n");
    for (const auto& obj : world.objects) {
        write_bast_object(fp, obj);
    }
    std::fprintf(fp, "#0\n\n");

    std::fprintf(fp, "#BASTROOMS\n\n");
    for (const auto& room : world.rooms) {
        write_bast_room(fp, room);
    }
    std::fprintf(fp, "#0\n\n");

    std::fprintf(fp, "#BASTRESETS\n");
    std::fprintf(fp, "#%d\n", world.area.zone_number > 0 ? world.area.zone_number : 1);
    write_string(fp, world.area.resetmsg.empty() ? "You hear some noises." : world.area.resetmsg);
    std::fprintf(fp, "\n");
    std::fprintf(fp, "%d %d %d %d %d %d\n",
                 world.area.llifespan > 0 ? world.area.llifespan : world.area.lifespan,
                 world.area.ulifespan > 0 ? world.area.ulifespan : world.area.lifespan,
                 world.area.resetmode,
                 0, 0, 0);
    for (const auto& reset : world.resets) {
        if (reset.command == '*') {
            std::fprintf(fp, "*%s\n", reset.comment.c_str());
            continue;
        }
        std::fprintf(fp, "%c %d %d %d %d %d %d %d %d\n",
                     reset.command,
                     reset.arg0, reset.arg1, reset.arg2, reset.arg3,
                     reset.arg4, reset.arg5, reset.arg6, reset.arg7);
    }
    std::fprintf(fp, "S\n\n");

    if (!world.shops.empty()) {
        std::fprintf(fp, "#BASTSHOPS\n\n");
        for (const auto& shop : world.shops) {
            write_bast_shop(fp, shop);
        }
        std::fprintf(fp, "#0~\nS\n\n");
    }

    if (!world.specials.empty()) {
        std::fprintf(fp, "#SPECIALS\n");
        for (const auto& special : world.specials) {
            std::fprintf(fp, "M %d %s\n", special.mob_vnum, special.function.c_str());
        }
        std::fprintf(fp, "S\n\n");
    }

    std::fprintf(fp, "#$\n");
    std::fclose(fp);
}

} // namespace diku
