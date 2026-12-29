#ifndef __ZELDA_CONFIG_H__
#define __ZELDA_CONFIG_H__

#include <filesystem>
#include <string_view>
#include "ultramodern/config.hpp"
#include "recomp_input.h"

namespace zelda64 {
    constexpr std::u8string_view program_id = u8"MegaMan64Recompiled";
    constexpr std::string_view program_name = "Mega Man 64: Recompiled";

    // TODO: Move loading configs to the runtime once we have a way to allow per-project customization.
    void load_config();
    void save_config();
    
    void reset_input_bindings();
    void reset_cont_input_bindings();
    void reset_kb_input_bindings();
    void reset_single_input_binding(recomp::InputDevice device, recomp::GameInput input);

    std::filesystem::path get_app_folder_path();
    
    bool get_debug_mode_enabled();
    void set_debug_mode_enabled(bool enabled);
    
    enum class FilmGrainMode {
        On,
        Off,
        OptionCount
    };

    NLOHMANN_JSON_SERIALIZE_ENUM(zelda64::FilmGrainMode, {
        {zelda64::FilmGrainMode::On, "On"},
        {zelda64::FilmGrainMode::Off, "Off"}
    });

    enum class TargetingMode {
        Switch,
        Hold,
        OptionCount
    };

    NLOHMANN_JSON_SERIALIZE_ENUM(zelda64::TargetingMode, {
        {zelda64::TargetingMode::Switch, "Switch"},
        {zelda64::TargetingMode::Hold, "Hold"}
    });

    TargetingMode get_targeting_mode();
    void set_targeting_mode(TargetingMode mode);

    enum class AimInvertMode {
        On,
        Off,
        OptionCount
    };

    enum class RadioBoxMode {
        Expand,
        Original,
        OptionCount
    };

    NLOHMANN_JSON_SERIALIZE_ENUM(zelda64::RadioBoxMode, {
        {zelda64::RadioBoxMode::Expand, "Expand"},
        {zelda64::RadioBoxMode::Original, "Original"}
    });

    NLOHMANN_JSON_SERIALIZE_ENUM(zelda64::AimInvertMode, {
        {zelda64::AimInvertMode::On, "On"},
        {zelda64::AimInvertMode::Off, "Off"},
    });

    RadioBoxMode get_radio_comm_box_mode();
    void set_radio_comm_box_mode(RadioBoxMode mode);

    AimInvertMode get_analog_camera_invert_mode();
    void set_analog_camera_invert_mode(AimInvertMode mode);

    enum class AnalogCamMode {
        On,
        Off,
		OptionCount
    };

    NLOHMANN_JSON_SERIALIZE_ENUM(zelda64::AnalogCamMode, {
        {zelda64::AnalogCamMode::On, "On"},
        {zelda64::AnalogCamMode::Off, "Off"}
    });

    // Values are shared with patches/mouse_camera.h.
    enum class MouseCameraMode {
        Off,
        ThirdPerson,
        FirstPerson,
        OptionCount
    };

    NLOHMANN_JSON_SERIALIZE_ENUM(zelda64::MouseCameraMode, {
        {zelda64::MouseCameraMode::Off, "Off"},
        {zelda64::MouseCameraMode::ThirdPerson, "ThirdPerson"},
        {zelda64::MouseCameraMode::FirstPerson, "FirstPerson"}
    });

    enum class FirstPersonStrafeMode {
        On,
        Off,
        OptionCount
    };

    NLOHMANN_JSON_SERIALIZE_ENUM(zelda64::FirstPersonStrafeMode, {
        {zelda64::FirstPersonStrafeMode::On, "On"},
        {zelda64::FirstPersonStrafeMode::Off, "Off"}
    });

    // Fog in first person: the game's own fog doesn't survive the close near plane, so it is either off or a light haze.
    // Values are shared with patches/mouse_camera.h.
    enum class FirstPersonFogMode {
        Off,
        Subtle,
        OptionCount
    };

    NLOHMANN_JSON_SERIALIZE_ENUM(zelda64::FirstPersonFogMode, {
        {zelda64::FirstPersonFogMode::Off, "Off"},
        {zelda64::FirstPersonFogMode::Subtle, "Subtle"}
    });

    FirstPersonFogMode get_first_person_fog_mode();
    void set_first_person_fog_mode(FirstPersonFogMode mode);

    // What changes the way the original game plays, one bit each. Values are shared with patches/mouse_camera.h.
    // ModernMovement walks where the stick points, with an eased start, stop and landing. It needs the modern camera, so
    // without it get_mouse_camera_mode() is Off and Mega Man turns in place as in the original game.
    enum GameplayFeature : uint32_t {
        FeatureSprint = 1 << 0,
        FeatureDodge = 1 << 1,
        FeatureAim = 1 << 2,
        FeatureItemMagnet = 1 << 3,
        FeatureModernMovement = 1 << 4,
        FeatureModernLayout = 1 << 5,
        FeatureAll = (1 << 6) - 1
    };

    // Modern has every feature on and Original every feature off, Custom has the player's own set.
    enum class GameplayPreset {
        Modern,
        Original,
        Custom,
        OptionCount
    };

    NLOHMANN_JSON_SERIALIZE_ENUM(zelda64::GameplayPreset, {
        {zelda64::GameplayPreset::Modern, "Modern"},
        {zelda64::GameplayPreset::Original, "Original"},
        {zelda64::GameplayPreset::Custom, "Custom"}
    });

    // Classic is the fixed layout of the original game (get_n64_input), with its own button icons.
    enum class ButtonLayout {
        Modern,
        Classic
    };

    GameplayPreset get_gameplay_preset();
    void set_gameplay_preset(GameplayPreset preset);
    // The features of the Custom preset.
    uint32_t get_custom_gameplay_features();
    void set_custom_gameplay_features(uint32_t features);
    ButtonLayout get_button_layout();
    // The features in effect, as the patches read them.
    uint32_t get_gameplay_features();
    // Changes one of the features in effect, which makes the preset Custom.
    void set_gameplay_feature(GameplayFeature feature, bool enabled);

    // Texture filtering. NearestTerrain is bilinear everywhere except the ground and walls, which draw point sampled so
    // the small clamped windows they are built from meet without a filtered border. Values shared with patches/gfx_patches.c.
    enum class TextureFilterMode {
        ThreePoint,
        Bilinear,
        NearestTerrain,
        OptionCount
    };

    NLOHMANN_JSON_SERIALIZE_ENUM(zelda64::TextureFilterMode, {
        {zelda64::TextureFilterMode::ThreePoint, "ThreePoint"},
        {zelda64::TextureFilterMode::Bilinear, "Bilinear"},
        {zelda64::TextureFilterMode::NearestTerrain, "NearestTerrain"}
    });

    TextureFilterMode get_texture_filter_mode();
    void set_texture_filter_mode(TextureFilterMode mode);

    // Strength of an optional graphics effect. The values match the levels of RT64's post effects.
    enum class EffectLevel {
        Off,
        Low,
        High,
        OptionCount
    };

    NLOHMANN_JSON_SERIALIZE_ENUM(zelda64::EffectLevel, {
        {zelda64::EffectLevel::Off, "Off"},
        {zelda64::EffectLevel::Low, "Low"},
        {zelda64::EffectLevel::High, "High"}
    });

    EffectLevel get_ambient_occlusion_level();
    void set_ambient_occlusion_level(EffectLevel level);
    EffectLevel get_contact_shadow_level();
    void set_contact_shadow_level(EffectLevel level);
    EffectLevel get_cloud_shadow_level();
    void set_cloud_shadow_level(EffectLevel level);
    EffectLevel get_global_illumination_level();
    void set_global_illumination_level(EffectLevel level);
    EffectLevel get_water_level();
    void set_water_level(EffectLevel level);
    EffectLevel get_bloom_level();
    void set_bloom_level(EffectLevel level);

    // When the background gets out of focus.
    enum class DepthOfFieldMode {
        Off,
        Cutscenes,
        Always,
        OptionCount
    };

    NLOHMANN_JSON_SERIALIZE_ENUM(zelda64::DepthOfFieldMode, {
        {zelda64::DepthOfFieldMode::Off, "Off"},
        {zelda64::DepthOfFieldMode::Cutscenes, "Cutscenes"},
        {zelda64::DepthOfFieldMode::Always, "Always"}
    });

    DepthOfFieldMode get_depth_of_field_mode();
    void set_depth_of_field_mode(DepthOfFieldMode mode);

    // Trees with real volume instead of the flat pictures of the original game.
    enum class SolidTreesMode {
        Off,
        On,
        OptionCount
    };

    NLOHMANN_JSON_SERIALIZE_ENUM(zelda64::SolidTreesMode, {
        {zelda64::SolidTreesMode::Off, "Off"},
        {zelda64::SolidTreesMode::On, "On"}
    });

    SolidTreesMode get_solid_trees_mode();
    void set_solid_trees_mode(SolidTreesMode mode);

    FirstPersonStrafeMode get_first_person_strafe_mode();
    void set_first_person_strafe_mode(FirstPersonStrafeMode mode);

    // Horizontal field of view in degrees (at 4:3) used while the mouse camera is on.
    int get_mouse_camera_fov();
    void set_mouse_camera_fov(int fov);

    // The camera in effect: Off (the original camera) without FeatureModernMovement, otherwise the player's view.
    MouseCameraMode get_mouse_camera_mode();
    // The view the player chose, ThirdPerson or FirstPerson.
    MouseCameraMode get_camera_view();
    void set_camera_view(MouseCameraMode view);
    // Swaps between first and third person. Does nothing while the mouse camera is off.
    void toggle_mouse_camera_perspective();

    FilmGrainMode get_film_grain_mode();
    void set_film_grain_mode(FilmGrainMode mode);

    AimInvertMode get_invert_y_axis_mode();
    void set_invert_y_axis_mode(AimInvertMode mode);

    void open_quit_game_prompt();
};

#endif
