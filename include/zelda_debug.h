#ifndef __ZELDA_DEBUG_H__
#define __ZELDA_DEBUG_H__

#include <vector>
#include <string>

// Stage select (Debug tab, --stage, F5): jumps to a cutscene, map, dungeon or boss from assets/stages.json.
namespace zelda64 {
    struct Stage {
        std::string id;
        std::string group; // "cutscene", "map", "dungeon" or "boss"
        std::string name;
        int scene, area, chapter;
        int event;             // cutscene to start by force, -1 = the flags start it
        std::vector<int> pos;  // x, y, z and angle of a door that leads here; empty = the scene's own starting point
        std::vector<int> set;  // story flags on when the scene loads
        std::vector<int> late; // story flags turned on 1.2 s after arriving
        bool opens;            // false = known not to open: listed, but the menu doesn't jump to it
        std::string mark;      // "", "ok" or "bug": set by the player, kept in stage_marks.json
    };

    const std::vector<Stage>& get_stages();
    // False if there is no stage with this id.
    bool start_stage(const std::string& id);
    void repeat_stage();
    // None, OK, Bug and back to none.
    void cycle_stage_mark(const std::string& id);
    bool get_stage_invincible();
    void set_stage_invincible(bool on);
}

#endif
