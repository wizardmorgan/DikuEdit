#include "diku/world.hpp"

#include <algorithm>
#include <set>

namespace diku {

void World::clear() {
    area = AreaInfo{};
    rooms.clear();
    mobs.clear();
    objects.clear();
    shops.clear();
    specials.clear();
    resets.clear();
}

Room* World::find_room(int vnum) {
    for (auto& room : rooms) {
        if (room.vnum == vnum) {
            return &room;
        }
    }
    return nullptr;
}

const Room* World::find_room(int vnum) const {
    for (const auto& room : rooms) {
        if (room.vnum == vnum) {
            return &room;
        }
    }
    return nullptr;
}

Mob* World::find_mob(int vnum) {
    for (auto& mob : mobs) {
        if (mob.vnum == vnum) {
            return &mob;
        }
    }
    return nullptr;
}

const Mob* World::find_mob(int vnum) const {
    for (const auto& mob : mobs) {
        if (mob.vnum == vnum) {
            return &mob;
        }
    }
    return nullptr;
}

Obj* World::find_obj(int vnum) {
    for (auto& obj : objects) {
        if (obj.vnum == vnum) {
            return &obj;
        }
    }
    return nullptr;
}

const Obj* World::find_obj(int vnum) const {
    for (const auto& obj : objects) {
        if (obj.vnum == vnum) {
            return &obj;
        }
    }
    return nullptr;
}

Shop* World::find_shop(int keeper) {
    for (auto& shop : shops) {
        if (shop.keeper == keeper) {
            return &shop;
        }
    }
    return nullptr;
}

const Shop* World::find_shop(int keeper) const {
    for (const auto& shop : shops) {
        if (shop.keeper == keeper) {
            return &shop;
        }
    }
    return nullptr;
}

int World::next_free_in_range(int low, int high, const std::vector<int>& used) const {
    std::set<int> taken(used.begin(), used.end());
    for (int vnum = low; vnum <= high; ++vnum) {
        if (!taken.count(vnum)) {
            return vnum;
        }
    }
    return high + 1;
}

int World::next_free_vnum(const char* kind) const {
    if (kind == std::string("room")) {
        std::vector<int> used;
        used.reserve(rooms.size());
        for (const auto& room : rooms) {
            used.push_back(room.vnum);
        }
        const int low = area.lvnum > 0 ? area.lvnum : 1;
        const int high = area.uvnum > 0 ? area.uvnum : 32767;
        return next_free_in_range(low, high, used);
    }
    if (kind == std::string("mob")) {
        std::vector<int> used;
        used.reserve(mobs.size());
        for (const auto& mob : mobs) {
            used.push_back(mob.vnum);
        }
        const int low = area.lvnum > 0 ? area.lvnum : 1;
        const int high = area.uvnum > 0 ? area.uvnum : 32767;
        return next_free_in_range(low, high, used);
    }
    std::vector<int> used;
    used.reserve(objects.size());
    for (const auto& obj : objects) {
        used.push_back(obj.vnum);
    }
    const int low = area.lvnum > 0 ? area.lvnum : 1;
    const int high = area.uvnum > 0 ? area.uvnum : 32767;
    return next_free_in_range(low, high, used);
}

} // namespace diku
