#pragma once

#include "types.hpp"

#include <map>
#include <optional>
#include <string>
#include <vector>

namespace diku {

class World {
public:
    AreaInfo area;
    std::vector<Room> rooms;
    std::vector<Mob> mobs;
    std::vector<Obj> objects;
    std::vector<Shop> shops;
    std::vector<Special> specials;
    std::vector<ResetCommand> resets;

    void clear();

    Room* find_room(int vnum);
    const Room* find_room(int vnum) const;
    Mob* find_mob(int vnum);
    const Mob* find_mob(int vnum) const;
    Obj* find_obj(int vnum);
    const Obj* find_obj(int vnum) const;
    Shop* find_shop(int keeper);
    const Shop* find_shop(int keeper) const;

    int next_free_vnum(const char* kind) const;

private:
    int next_free_in_range(int low, int high, const std::vector<int>& used) const;
};

} // namespace diku
