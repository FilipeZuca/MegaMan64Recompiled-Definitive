#include <algorithm>
#include <atomic>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include "zelda_debug.h"
#include "zelda_config.h"
#include "zelda_support.h"
#include "json/json.hpp"
#include "librecomp/files.hpp"
#include "librecomp/helpers.hpp"
#include "ultramodern/ultramodern.hpp"

// Layout of the save file: eight slots, each one written from the game's save buffer.
constexpr size_t slot_count = 8;
constexpr size_t slot_stride = 0x2000;
constexpr size_t slot_size = 0x1800;
constexpr size_t slot_playtime = 0x80; // u32, in frames
constexpr size_t slot_name = 0x1902;   // "RockManDashN64" once the slot has been written

constexpr int story_flag_bytes = 0x100;

static std::atomic<int> pending_stage = -1;
static std::atomic<int> current_stage = -1;
static std::atomic<int> last_loaded_slot = -1;
static std::atomic<bool> stage_invincible = false;
static std::atomic<bool> in_stage = false;
static std::filesystem::path own_save_path; // the player's save file while a stage runs on its copy (game thread only)

static std::filesystem::path marks_path() {
    return zelda64::get_app_folder_path() / "stage_marks.json";
}

static std::vector<zelda64::Stage> load_stages() {
    std::vector<zelda64::Stage> stages;
    try {
        nlohmann::json marks = nlohmann::json::object();
        std::ifstream marks_file = recomp::open_input_file_with_backup(marks_path());
        if (marks_file.good()) {
            marks = nlohmann::json::parse(marks_file, nullptr, false);
        }

        auto flags = [](const nlohmann::json& entry, const char* key) {
            std::vector<int> out;
            for (const std::string& flag : entry.value(key, std::vector<std::string>{})) {
                out.push_back(std::stoi(flag, nullptr, 0));
            }
            return out;
        };

        std::ifstream file{ zelda64::get_asset_path("stages.json") };
        for (const nlohmann::json& entry : nlohmann::json::parse(file)) {
            zelda64::Stage stage{};
            stage.id = entry.at("id");
            stage.group = entry.at("group");
            stage.name = entry.at("name");
            stage.scene = entry.at("scene");
            stage.area = entry.at("area");
            stage.chapter = entry.at("chapter");
            stage.event = std::stoi(entry.value("event", std::string{ "-1" }), nullptr, 0);
            stage.pos = entry.value("pos", std::vector<int>{});
            stage.set = flags(entry, "set");
            stage.late = flags(entry, "late");
            stage.opens = entry.value("opens", true);
            if (marks.is_object()) {
                stage.mark = marks.value(stage.id, std::string{});
            }
            stages.push_back(std::move(stage));
        }
    }
    catch (const std::exception& e) {
        fprintf(stderr, "Failed to read the stage list: %s\n", e.what());
    }
    return stages;
}

static std::vector<zelda64::Stage>& stage_list() {
    static std::vector<zelda64::Stage> stages = load_stages();
    return stages;
}

const std::vector<zelda64::Stage>& zelda64::get_stages() {
    return stage_list();
}

bool zelda64::start_stage(const std::string& id) {
    const auto& stages = stage_list();
    auto it = std::find_if(stages.begin(), stages.end(), [&](const Stage& stage) { return stage.id == id; });
    if (it == stages.end()) {
        return false;
    }
    pending_stage = int(it - stages.begin());
    return true;
}

void zelda64::repeat_stage() {
    if (current_stage >= 0) {
        pending_stage = current_stage.load();
    }
}

void zelda64::cycle_stage_mark(const std::string& id) {
    nlohmann::json marks = nlohmann::json::object();
    for (Stage& stage : stage_list()) {
        if (stage.id == id) {
            stage.mark = stage.mark.empty() ? "ok" : stage.mark == "ok" ? "bug" : "";
        }
        if (!stage.mark.empty()) {
            marks[stage.id] = stage.mark;
        }
    }
    std::ofstream file = recomp::open_output_file_with_backup(marks_path());
    file << marks.dump(4) << "\n";
    file.close();
    if (!file.good() || !recomp::finalize_output_file_with_backup(marks_path())) {
        fprintf(stderr, "Failed to write the stage marks\n");
    }
}

bool zelda64::get_stage_invincible() {
    return stage_invincible;
}

void zelda64::set_stage_invincible(bool on) {
    stage_invincible = on;
}

static void use_save_file(const std::filesystem::path& path) {
    // Waits for the pending writes to the current file first. An absolute folder replaces the default one.
    ultramodern::change_save_file(path.parent_path().u8string(), path.stem().u8string());
}

static void leave_stage() {
    if (!own_save_path.empty()) {
        use_save_file(own_save_path);
        own_save_path.clear();
        in_stage = false;
    }
}

// The slot loaded last, or the one with the most play time when none was. -1 if the file has no save.
static int pick_slot(const std::vector<char>& save) {
    int best = -1;
    uint32_t best_time = 0;
    for (int slot = 0; slot < int(slot_count); slot++) {
        const char* data = save.data() + slot * slot_stride;
        if (std::string_view{ data + slot_name, 7 } != "RockMan") {
            continue;
        }
        if (slot == last_loaded_slot) {
            return slot;
        }
        uint32_t time = 0;
        for (int i = 0; i < 4; i++) {
            time = (time << 8) | uint8_t(data[slot_playtime + i]);
        }
        if (best < 0 || time > best_time) {
            best = slot;
            best_time = time;
        }
    }
    return best;
}

// The functions below are called by patches/stage_select.c, on the game's main task.

extern "C" void recomp_stage_pending(uint8_t* rdram, recomp_context* ctx) {
    _return<s32>(ctx, pending_stage >= 0 ? 1 : 0);
}

extern "C" void recomp_stage_invincible(uint8_t* rdram, recomp_context* ctx) {
    _return<s32>(ctx, in_stage && stage_invincible ? 1 : 0);
}

extern "C" void recomp_stage_note_slot(uint8_t* rdram, recomp_context* ctx) {
    last_loaded_slot = _arg<0, s32>(rdram, ctx);
}

extern "C" void recomp_stage_end(uint8_t* rdram, recomp_context* ctx) {
    leave_stage();
}

// Puts the game on a fresh copy of the player's save file, then fills the patch's stage data and the game's save buffer.
extern "C" void recomp_stage_start(uint8_t* rdram, recomp_context* ctx) {
    PTR(uint8_t) stage_out = _arg<0, PTR(uint8_t)>(rdram, ctx);
    PTR(uint8_t) save_out = _arg<1, PTR(uint8_t)>(rdram, ctx);
    const int index = pending_stage.exchange(-1);
    const zelda64::Stage& stage = stage_list()[index];
    current_stage = index;

    leave_stage();
    const std::filesystem::path own = ultramodern::get_save_file_path();
    const std::filesystem::path copy = own.parent_path() / "stage-select" / own.filename();
    use_save_file(own);
    std::error_code ec;
    std::filesystem::remove_all(copy.parent_path(), ec); // also the backup of the last copy, which would be read instead
    std::filesystem::create_directories(copy.parent_path(), ec);
    std::filesystem::copy_file(own, copy, ec); // fails without a save: the stage then starts as a new game
    use_save_file(copy);
    own_save_path = own;
    in_stage = true;

    std::vector<char> save(slot_count * slot_stride);
    std::ifstream{ copy, std::ios::binary }.read(save.data(), save.size());
    const int slot = pick_slot(save);
    for (size_t i = 0; i < slot_size; i++) {
        MEM_B(i, save_out) = slot < 0 ? 0 : save[slot * slot_stride + i];
    }

    // sStage in patches/stage_select.c.
    constexpr size_t flags_at = 14;
    uint8_t data[flags_at + 2 * story_flag_bytes] = { uint8_t(stage.scene), uint8_t(stage.area), uint8_t(stage.chapter),
                                                      uint8_t(stage.event), uint8_t(stage.pos.size() != 4) };
    for (size_t i = 0; i < 4 && stage.pos.size() == 4; i++) {
        data[6 + i * 2] = uint8_t(stage.pos[i] >> 8);
        data[7 + i * 2] = uint8_t(stage.pos[i]);
    }
    for (int flag : stage.set) {
        data[flags_at + (flag >> 3)] |= 0x80 >> (flag & 7);
    }
    for (int flag : stage.late) {
        data[flags_at + story_flag_bytes + (flag >> 3)] |= 0x80 >> (flag & 7);
    }
    for (size_t i = 0; i < sizeof(data); i++) {
        MEM_B(i, stage_out) = data[i];
    }

    printf("[stage] %s (scene %d/%d, chapter %d, save slot %d)\n", stage.id.c_str(), stage.scene, stage.area, stage.chapter,
        slot);
    fflush(stdout);
}
