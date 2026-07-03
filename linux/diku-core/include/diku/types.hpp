#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace diku {

constexpr int MAX_DIR = 10;
constexpr int MAX_ITEM_VALUE = 8;
constexpr int MAX_SELL = 50;
constexpr int MAX_BUY = 20;
constexpr int NUM_AFFECT_VECTORS = 6;

struct ExtraDesc {
    std::string keyword;
    std::string description;
};

struct Exit {
    int direction = 0;
    std::string description;
    std::string keyword;
    int locks = 0;
    int key = 0;
    int dest = 0;
};

struct Room {
    int vnum = 0;
    std::string name;
    std::string description;
    int zone_number = 0;
    int room_flags = 0;
    int room_flags2 = 0;
    int sector_type = 0;
    int fall_chance = 0;
    int current = 0;
    int current_dir = 0;
    std::vector<Exit> exits;
    std::vector<ExtraDesc> extra_descs;
};

struct Mob {
    int vnum = 0;
    std::string keywords;
    std::string short_desc;
    std::string long_desc;
    std::string description;
    int act = 0;
    int affected_by[NUM_AFFECT_VECTORS]{};
    int alignment = 0;
    std::string race_key;
    int hometown = 0;
    int mob_class = 0;
    int level = 1;
    int hit_dice = 0;
    int mana_dice = 0;
    int ac_dice = 0;
    int dam_dice = 0;
    int gold = 0;
    int position = 8;
    int default_pos = 8;
    int sex = 0;
    char mob_type = 'S';
};

struct ObjAffect {
    int location = 0;
    int modifier = 0;
};

struct Obj {
    int vnum = 0;
    std::string keywords;
    std::string short_desc;
    std::string long_desc;
    std::string action_desc;
    int item_type = 0;
    int material = 0;
    int size = 0;
    int volume = 0;
    int craftsmanship = 0;
    int extra_flags = 0;
    int extra_flags2 = 0;
    int extra_flags3 = 0;
    int wear_flags = 0;
    int anti_flags = 0;
    int anti_flags2 = 0;
    int values[MAX_ITEM_VALUE]{};
    int weight = 0;
    int cost = 0;
    int rent = 0;
    int level = 0;
    int condition = 100;
    int affected_by[NUM_AFFECT_VECTORS]{};
    ObjAffect applies[2]{};
    std::vector<ExtraDesc> extra_descs;
};

struct Shop {
    int keeper = 0;
    int sell_items[MAX_SELL]{};
    int profit_sell = 120;
    int profit_buy = 80;
    int buy_types[MAX_BUY]{};
    std::string shop_strings[7];
    int open_hour = 0;
    int close_hour = 24;
};

struct Special {
    int mob_vnum = 0;
    std::string function;
};

struct ResetCommand {
    char command = 0;
    int arg0 = 0;
    int arg1 = 0;
    int arg2 = 0;
    int arg3 = 0;
    int arg4 = 0;
    int arg5 = 0;
    int arg6 = 0;
    int arg7 = 0;
    std::string comment;
};

struct AreaInfo {
    std::string name;
    std::string author;
    std::string builders;
    std::string resetmsg;
    std::string path;
    int vnum = 0;
    int llv = 1;
    int ulv = 65;
    int security = 0;
    int lvnum = 0;
    int uvnum = 0;
    int recall = 0;
    int resetmode = 2;
    int llifespan = 15;
    int ulifespan = 15;
    int zone_number = 0;
    int top_room = 0;
    int lifespan = 15;
};

} // namespace diku
