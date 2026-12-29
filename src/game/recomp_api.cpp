#include <cmath>

#include "recomp.h"
#include "librecomp/overlays.hpp"
#include "zelda_config.h"
#include "recomp_input.h"
#include "recomp_ui.h"
#include "zelda_render.h"
#include "zelda_sound.h"
#include "librecomp/helpers.hpp"
#include "librecomp/mods.hpp"
// #include "../patches/input.h"
// #include "../patches/graphics.h"
// #include "../patches/sound.h"
#include "ultramodern/ultramodern.hpp"
#include "ultramodern/config.hpp"

extern "C" void recomp_update_inputs(uint8_t* rdram, recomp_context* ctx) {
    recomp::poll_inputs();
}

extern "C" void sqrtf_recomp(uint8_t* rdram, recomp_context* ctx) {
    ctx->f0.fl = sqrtf(ctx->f12.fl);
}

extern "C" void __ll_rshift_recomp(uint8_t * rdram, recomp_context * ctx) {
    int64_t a = (ctx->r4 << 32) | ((ctx->r5 << 0) & 0xFFFFFFFFu);
    int64_t b = (ctx->r6 << 32) | ((ctx->r7 << 0) & 0xFFFFFFFFu);
    int64_t ret = a >> b;

    ctx->r2 = (int32_t)(ret >> 32);
    ctx->r3 = (int32_t)(ret >> 0);
}

extern "C" void recomp_puts(uint8_t* rdram, recomp_context* ctx) {
    PTR(char) cur_str = _arg<0, PTR(char)>(rdram, ctx);
    u32 length = _arg<1, u32>(rdram, ctx);

    for (u32 i = 0; i < length; i++) {
        fputc(MEM_B(i, (gpr)cur_str), stdout);
    }
    fflush(stdout); // stdout is redirected to stdout.log (play-test.ps1), fully buffered otherwise.
}

extern "C" void recomp_exit(uint8_t* rdram, recomp_context* ctx) {
    ultramodern::quit();
}

extern "C" void recomp_get_gyro_deltas(uint8_t* rdram, recomp_context* ctx) {
    float* x_out = _arg<0, float*>(rdram, ctx);
    float* y_out = _arg<1, float*>(rdram, ctx);

    recomp::get_gyro_deltas(x_out, y_out);
}

extern "C" void recomp_get_mouse_deltas(uint8_t* rdram, recomp_context* ctx) {
    float* x_out = _arg<0, float*>(rdram, ctx);
    float* y_out = _arg<1, float*>(rdram, ctx);

    recomp::get_mouse_deltas(x_out, y_out);
}

extern "C" void recomp_get_mouse_camera_mode(uint8_t* rdram, recomp_context* ctx) {
    _return<s32>(ctx, static_cast<s32>(zelda64::get_mouse_camera_mode()));
}

extern "C" void recomp_get_first_person_fog(uint8_t* rdram, recomp_context* ctx) {
    _return<s32>(ctx, static_cast<s32>(zelda64::get_first_person_fog_mode()));
}

// 1 while the HD texture pack is on (F8 or the mods menu).
extern "C" void recomp_get_hd_textures(uint8_t* rdram, recomp_context* ctx) {
    _return<s32>(ctx, recomp::mods::is_mod_enabled("mm64_hd_textures") ? 1 : 0);
}

// 1 while the characters cast real shadows (graphics menu).
extern "C" void recomp_get_shadows(uint8_t* rdram, recomp_context* ctx) {
    _return<s32>(ctx, zelda64::get_contact_shadow_level() != zelda64::EffectLevel::Off ? 1 : 0);
}

// 1 while the trees are drawn as solid models (graphics menu).
extern "C" void recomp_get_solid_trees(uint8_t* rdram, recomp_context* ctx) {
    _return<s32>(ctx, zelda64::get_solid_trees_mode() == zelda64::SolidTreesMode::On ? 1 : 0);
}

// Mega Man's real shadow fades out when he jumps, in percent (graphics menu).
extern "C" void recomp_set_player_shadow(uint8_t* rdram, recomp_context* ctx) {
    zelda64::renderer::set_player_shadow_strength(_arg<0, s32>(rdram, ctx) / 100.0f);
}

// The display list of a frame is ready: display list, 1 if the scene follows the previous frame, 16.16 fractions of the
// translation of the view or NULL.
extern "C" void recomp_capture_scene(uint8_t* rdram, recomp_context* ctx) {
    zelda64::renderer::capture_scene(rdram, _arg<0, u32>(rdram, ctx), _arg<1, s32>(rdram, ctx) != 0,
        (_arg<2, u32>(rdram, ctx) != 0) ? _arg<2, s32*>(rdram, ctx) : nullptr);
}

// What Mega Man aims at, for the depth of field (graphics menu).
extern "C" void recomp_set_aim_distance(uint8_t* rdram, recomp_context* ctx) {
    zelda64::renderer::set_aim_distance(_arg<0, s32>(rdram, ctx));
}

extern "C" void recomp_get_texture_filter(uint8_t* rdram, recomp_context* ctx) {
    _return<s32>(ctx, static_cast<s32>(zelda64::get_texture_filter_mode()));
}

extern "C" void recomp_get_gameplay(uint8_t* rdram, recomp_context* ctx) {
    _return<s32>(ctx, (s32)zelda64::get_gameplay_features());
}

extern "C" void recomp_get_mouse_camera_fov(uint8_t* rdram, recomp_context* ctx) {
    _return<s32>(ctx, zelda64::get_mouse_camera_fov());
}

extern "C" void recomp_get_mouse_camera_aim(uint8_t* rdram, recomp_context* ctx) {
    _return<s32>(ctx, recomp::get_mouse_camera_aim_held() ? 1 : 0);
}

extern "C" void recomp_get_camera_distance_presses(uint8_t* rdram, recomp_context* ctx) {
    _return<s32>(ctx, recomp::consume_camera_distance_presses());
}

extern "C" void recomp_get_focus_presses(uint8_t* rdram, recomp_context* ctx) {
    _return<s32>(ctx, recomp::consume_focus_presses());
}

// Prompt glyph style (0 PlayStation, 1 Xbox, 2 keyboard) in the low byte, and bit 24 = 1 for DualSense (monochrome) vs
// 0 for DualShock (classic colored). Bit 25 = 1 while the settings menu is open over the game.
extern "C" void recomp_get_prompt_style(uint8_t* rdram, recomp_context* ctx) {
    s32 style = (s32)recomp::get_prompt_style();
    s32 dualsense = recomp::is_dualsense_controller() ? 1 : 0;
    _return<s32>(ctx, style | (dualsense << 24) | (recomp::game_input_disabled() << 25));
}

// What to show for one of the game's buttons (N64 bit) on the device in use, see recomp::get_prompt_binding. The key's
// name goes to the patch's buffer of PROMPT_LABEL_SIZE (8) characters, padded with zeros.
extern "C" void recomp_get_prompt_binding(uint8_t* rdram, recomp_context* ctx) {
    constexpr size_t label_size = 8;
    gpr out = ctx->r5;
    std::string label;
    u32 button = _arg<0, u32>(rdram, ctx); // PROMPT_LOCK_ON and PROMPT_MOUSE_FIRST in mouse_camera.h
    s32 glyph = recomp::get_prompt_binding((button & 0x10000) ? recomp::GameInput::LOCK_ON :
        recomp::get_input_from_n64_button((uint16_t)button), label, (button & 0x20000) != 0);
    for (size_t i = 0; i < label_size; i++) {
        MEM_B(i, out) = i < label.size() && i < label_size - 1 ? label[i] : 0;
    }
    _return<s32>(ctx, glyph);
}

extern "C" void recomp_stop_sprint(uint8_t* rdram, recomp_context* ctx) {
    recomp::stop_sprint();
}

extern "C" void recomp_get_sprint_held(uint8_t* rdram, recomp_context* ctx) {
    _return<s32>(ctx, recomp::get_sprint_held() ? 1 : 0);
}

extern "C" void recomp_get_mouse_camera_wheel(uint8_t* rdram, recomp_context* ctx) {
    _return<s32>(ctx, recomp::consume_mouse_camera_wheel());
}

extern "C" void recomp_get_mouse_camera_deltas(uint8_t* rdram, recomp_context* ctx) {
    float* x_out = _arg<0, float*>(rdram, ctx);
    float* y_out = _arg<1, float*>(rdram, ctx);

    recomp::consume_mouse_camera_deltas(x_out, y_out);
}

extern "C" void recomp_powf(uint8_t* rdram, recomp_context* ctx) {
    float a = _arg<0, float>(rdram, ctx);
    float b = ctx->f14.fl; //_arg<1, float>(rdram, ctx);

    _return(ctx, std::pow(a, b));
}

extern "C" void recomp_get_target_framerate(uint8_t* rdram, recomp_context* ctx) {
    int frame_divisor = _arg<0, u32>(rdram, ctx);

    _return(ctx, ultramodern::get_target_framerate(60 / frame_divisor));
}

extern "C" void recomp_get_window_resolution(uint8_t* rdram, recomp_context* ctx) {
    int width, height;
    recompui::get_window_size(width, height);

    gpr width_out = _arg<0, PTR(u32)>(rdram, ctx);
    gpr height_out = _arg<1, PTR(u32)>(rdram, ctx);

    MEM_W(0, width_out) = (u32)width;
    MEM_W(0, height_out) = (u32)height;
}

extern "C" void recomp_get_target_aspect_ratio(uint8_t* rdram, recomp_context* ctx) {
    ultramodern::renderer::GraphicsConfig graphics_config = ultramodern::renderer::get_graphics_config();
    float original = _arg<0, float>(rdram, ctx);
    int width, height;
    recompui::get_window_size(width, height);

    switch (graphics_config.ar_option) {
        case ultramodern::renderer::AspectRatio::Original:
        default:
            _return(ctx, original);
            return;
        case ultramodern::renderer::AspectRatio::Expand:
            _return(ctx, std::max(static_cast<float>(width) / height, original));
            return;
    }
}

extern "C" void recomp_get_target_hud_aspect_ratio(uint8_t* rdram, recomp_context* ctx) {
    ultramodern::renderer::GraphicsConfig graphics_config = ultramodern::renderer::get_graphics_config();
    float original = _arg<0, float>(rdram, ctx);
    float current;
    int width, height;
    recompui::get_window_size(width, height);

    if (graphics_config.ar_option == ultramodern::renderer::AspectRatio::Original) {
        _return(ctx, original);
        return;
    }

    current = static_cast<float>(width) / height;

    switch (graphics_config.hr_option) {
        case ultramodern::renderer::HUDRatioMode::Original:
        default:
            _return(ctx, original);
            return;
        case ultramodern::renderer::HUDRatioMode::Clamp16x9:
            if (current < (16.0f / 9.0f)) {
                _return(ctx, std::max(current, original));
            } else {
                _return(ctx, 16.0f / 9.0f);
            }
            return;
        case ultramodern::renderer::HUDRatioMode::Full:
            _return(ctx, std::max(current, original));
            return;
    }
}

extern "C" void recomp_get_targeting_mode(uint8_t* rdram, recomp_context* ctx) {
    _return(ctx, static_cast<int>(zelda64::get_targeting_mode()));
}

extern "C" void recomp_get_bgm_volume(uint8_t* rdram, recomp_context* ctx) {
    _return(ctx, zelda64::get_bgm_volume() / 100.0f);
}

/*extern "C" void recomp_get_sfx_volume(uint8_t* rdram, recomp_context* ctx) {
    _return(ctx, zelda64::get_sfx_volume() / 100.0f);
}

extern "C" void recomp_get_voice_volume(uint8_t* rdram, recomp_context* ctx) {
    _return(ctx, zelda64::get_voice_volume() / 100.0f);
}*/

extern "C" void recomp_time_us(uint8_t* rdram, recomp_context* ctx) {
    _return(ctx, static_cast<u32>(std::chrono::duration_cast<std::chrono::microseconds>(ultramodern::time_since_start()).count()));
}

extern "C" void recomp_load_overlays(uint8_t * rdram, recomp_context * ctx) {
    u32 rom = ctx->r18;
    PTR(void) ram = ctx->r16;
    u32 size = ctx->r17;

    load_overlays(rom, ram, size);
}

extern "C" void recomp_high_precision_fb_enabled(uint8_t * rdram, recomp_context * ctx) {
    _return(ctx, static_cast<s32>(zelda64::renderer::RT64HighPrecisionFBEnabled()));
}

extern "C" void recomp_get_resolution_scale(uint8_t* rdram, recomp_context* ctx) {
    _return(ctx, ultramodern::get_resolution_scale());
}

extern "C" void recomp_get_inverted_axes(uint8_t* rdram, recomp_context* ctx) {
    s32* x_out = _arg<0, s32*>(rdram, ctx);
    s32* y_out = _arg<1, s32*>(rdram, ctx);

    zelda64::RadioBoxMode mode = zelda64::get_radio_comm_box_mode();

    // *x_out = (mode == zelda64::AimInvertMode::InvertX || mode == zelda64::AimInvertMode::InvertBoth);
    // *y_out = (mode == zelda64::AimInvertMode::InvertY || mode == zelda64::AimInvertMode::InvertBoth);
}


extern "C" void recomp_get_analog_inverted_axes(uint8_t* rdram, recomp_context* ctx) {
    s32* x_out = _arg<0, s32*>(rdram, ctx);
    s32* y_out = _arg<1, s32*>(rdram, ctx);

    zelda64::AimInvertMode mode = zelda64::get_analog_camera_invert_mode();

    // *x_out = (mode == zelda64::AimInvertMode::InvertX || mode == zelda64::AimInvertMode::InvertBoth);
    // *y_out = (mode == zelda64::AimInvertMode::InvertY || mode == zelda64::AimInvertMode::InvertBoth);
}

extern "C" void recomp_get_invert_y_axis_mode(uint8_t* rdram, recomp_context* ctx) {
    _return<s32>(ctx, zelda64::get_invert_y_axis_mode() == zelda64::AimInvertMode::On);
}

extern "C" void recomp_get_camera_inputs(uint8_t* rdram, recomp_context* ctx) {
    float* x_out = _arg<0, float*>(rdram, ctx);
    float* y_out = _arg<1, float*>(rdram, ctx);

    // TODO expose this in the menu
    constexpr float radial_deadzone = 0.05f;

    float x, y;

    recomp::get_right_analog(&x, &y);

    float magnitude = sqrtf(x * x + y * y);

    if (magnitude < radial_deadzone) {
        *x_out = 0.0f;
        *y_out = 0.0f;
    }
    else {
        float x_normalized = x / magnitude;
        float y_normalized = y / magnitude;

        *x_out = x_normalized * ((magnitude - radial_deadzone) / (1 - radial_deadzone));
        *y_out = y_normalized * ((magnitude - radial_deadzone) / (1 - radial_deadzone));
    }
}

extern "C" void recomp_set_right_analog_suppressed(uint8_t* rdram, recomp_context* ctx) {
    s32 suppressed = _arg<0, s32>(rdram, ctx);

    recomp::set_right_analog_suppressed(suppressed);
}
