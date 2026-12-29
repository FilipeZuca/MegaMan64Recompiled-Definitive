#include <array>
#include <mutex>
#include <memory>
#include <cstring>
#include <variant>
#include <algorithm>
#include <unordered_set>

#define HLSL_CPU
#include "hle/rt64_application.h"
#include "rt64_render_hooks.h"
#include "overloaded.h"

#include "ultramodern/ultramodern.hpp"
#include "ultramodern/config.hpp"

#include "zelda_render.h"
#include "zelda_config.h"
#include "recomp_ui.h"
#include "concurrentqueue.h"

static RT64::UserConfiguration::Antialiasing device_max_msaa = RT64::UserConfiguration::Antialiasing::None;
static bool sample_positions_supported = false;
static bool high_precision_fb_enabled = false;

static uint8_t DMEM[0x1000];
static uint8_t IMEM[0x1000];

struct TexturePackEnableAction {
    std::string mod_id;
};

struct TexturePackDisableAction {
    std::string mod_id;
};

struct TexturePackSecondaryEnableAction {
    std::string mod_id;
};

struct TexturePackSecondaryDisableAction {
    std::string mod_id;
};

struct TexturePackUpdateAction {
};

using TexturePackAction = std::variant<TexturePackEnableAction, TexturePackDisableAction, TexturePackSecondaryEnableAction, TexturePackSecondaryDisableAction, TexturePackUpdateAction>;

static moodycamel::ConcurrentQueue<TexturePackAction> texture_pack_action_queue;

unsigned int MI_INTR_REG = 0;

unsigned int DPC_START_REG = 0;
unsigned int DPC_END_REG = 0;
unsigned int DPC_CURRENT_REG = 0;
unsigned int DPC_STATUS_REG = 0;
unsigned int DPC_CLOCK_REG = 0;
unsigned int DPC_BUFBUSY_REG = 0;
unsigned int DPC_PIPEBUSY_REG = 0;
unsigned int DPC_TMEM_REG = 0;

void dummy_check_interrupts() {}

RT64::UserConfiguration::Antialiasing compute_max_supported_aa(plume::RenderSampleCounts bits) {
    if (bits & plume::RenderSampleCount::Bits::COUNT_2) {
        if (bits & plume::RenderSampleCount::Bits::COUNT_4) {
            if (bits & plume::RenderSampleCount::Bits::COUNT_8) {
                return RT64::UserConfiguration::Antialiasing::MSAA8X;
            }
            return RT64::UserConfiguration::Antialiasing::MSAA4X;
        }
        return RT64::UserConfiguration::Antialiasing::MSAA2X;
    };
    return RT64::UserConfiguration::Antialiasing::None;
}

RT64::UserConfiguration::AspectRatio to_rt64(ultramodern::renderer::AspectRatio option) {
    switch (option) {
        case ultramodern::renderer::AspectRatio::Original:
            return RT64::UserConfiguration::AspectRatio::Original;
        case ultramodern::renderer::AspectRatio::Expand:
            return RT64::UserConfiguration::AspectRatio::Expand;
        case ultramodern::renderer::AspectRatio::Manual:
            return RT64::UserConfiguration::AspectRatio::Manual;
        case ultramodern::renderer::AspectRatio::OptionCount:
            return RT64::UserConfiguration::AspectRatio::OptionCount;
    }
}

RT64::UserConfiguration::Antialiasing to_rt64(ultramodern::renderer::Antialiasing option) {
    switch (option) {
        case ultramodern::renderer::Antialiasing::None:
            return RT64::UserConfiguration::Antialiasing::None;
        case ultramodern::renderer::Antialiasing::MSAA2X:
            return RT64::UserConfiguration::Antialiasing::MSAA2X;
        case ultramodern::renderer::Antialiasing::MSAA4X:
            return RT64::UserConfiguration::Antialiasing::MSAA4X;
        case ultramodern::renderer::Antialiasing::MSAA8X:
            return RT64::UserConfiguration::Antialiasing::MSAA8X;
        case ultramodern::renderer::Antialiasing::OptionCount:
            return RT64::UserConfiguration::Antialiasing::OptionCount;
    }
}

RT64::UserConfiguration::RefreshRate to_rt64(ultramodern::renderer::RefreshRate option) {
    switch (option) {
        case ultramodern::renderer::RefreshRate::Original:
            return RT64::UserConfiguration::RefreshRate::Original;
        case ultramodern::renderer::RefreshRate::Display:
            return RT64::UserConfiguration::RefreshRate::Display;
        case ultramodern::renderer::RefreshRate::Manual:
            return RT64::UserConfiguration::RefreshRate::Manual;
        case ultramodern::renderer::RefreshRate::OptionCount:
            return RT64::UserConfiguration::RefreshRate::OptionCount;
    }
}

RT64::UserConfiguration::InternalColorFormat to_rt64(ultramodern::renderer::HighPrecisionFramebuffer option) {
    switch (option) {
        case ultramodern::renderer::HighPrecisionFramebuffer::Off:
            return RT64::UserConfiguration::InternalColorFormat::Standard;
        case ultramodern::renderer::HighPrecisionFramebuffer::On:
            return RT64::UserConfiguration::InternalColorFormat::High;
        case ultramodern::renderer::HighPrecisionFramebuffer::Auto:
            return RT64::UserConfiguration::InternalColorFormat::Automatic;
        case ultramodern::renderer::HighPrecisionFramebuffer::OptionCount:
            return RT64::UserConfiguration::InternalColorFormat::OptionCount;
    }
}

void set_application_user_config(RT64::Application* application, const ultramodern::renderer::GraphicsConfig& config) {
    switch (config.res_option) {
        default:
        case ultramodern::renderer::Resolution::Auto:
            application->userConfig.resolution = RT64::UserConfiguration::Resolution::WindowIntegerScale;
            application->userConfig.downsampleMultiplier = 1;
            break;
        case ultramodern::renderer::Resolution::Original:
            application->userConfig.resolution = RT64::UserConfiguration::Resolution::Manual;
            application->userConfig.resolutionMultiplier = std::max(config.ds_option, 1);
            application->userConfig.downsampleMultiplier = std::max(config.ds_option, 1);
            break;
        case ultramodern::renderer::Resolution::Original2x:
            application->userConfig.resolution = RT64::UserConfiguration::Resolution::Manual;
            application->userConfig.resolutionMultiplier = 2.0 * std::max(config.ds_option, 1);
            application->userConfig.downsampleMultiplier = std::max(config.ds_option, 1);
            break;
    }

    switch (config.hr_option) {
        default:
        case ultramodern::renderer::HUDRatioMode::Original:
            application->userConfig.extAspectRatio = RT64::UserConfiguration::AspectRatio::Original;
            break;
        case ultramodern::renderer::HUDRatioMode::Clamp16x9:
            application->userConfig.extAspectRatio = RT64::UserConfiguration::AspectRatio::Manual;
            application->userConfig.extAspectTarget = 16.0/9.0;
            break;
        case ultramodern::renderer::HUDRatioMode::Full:
            application->userConfig.extAspectRatio = RT64::UserConfiguration::AspectRatio::Expand;
            break;
    }

    application->userConfig.aspectRatio = to_rt64(config.ar_option);
    application->userConfig.antialiasing = to_rt64(config.msaa_option);
    application->userConfig.refreshRate = to_rt64(config.rr_option);
    application->userConfig.refreshRateTarget = config.rr_manual_value;
    application->userConfig.internalColorFormat = to_rt64(config.hpfb_option);
    application->userConfig.displayBuffering = RT64::UserConfiguration::DisplayBuffering::Triple;
}

ultramodern::renderer::SetupResult map_setup_result(RT64::Application::SetupResult rt64_result) {
    switch (rt64_result) {
        case RT64::Application::SetupResult::Success:
            return ultramodern::renderer::SetupResult::Success;
        case RT64::Application::SetupResult::DynamicLibrariesNotFound:
            return ultramodern::renderer::SetupResult::DynamicLibrariesNotFound;
        case RT64::Application::SetupResult::InvalidGraphicsAPI:
            return ultramodern::renderer::SetupResult::InvalidGraphicsAPI;
        case RT64::Application::SetupResult::GraphicsAPINotFound:
            return ultramodern::renderer::SetupResult::GraphicsAPINotFound;
        case RT64::Application::SetupResult::GraphicsDeviceNotFound:
            return ultramodern::renderer::SetupResult::GraphicsDeviceNotFound;
    }

    fprintf(stderr, "Unhandled `RT64::Application::SetupResult` ?\n");
    assert(false);
    std::exit(EXIT_FAILURE);
}

ultramodern::renderer::GraphicsApi map_graphics_api(RT64::UserConfiguration::GraphicsAPI api) {
    switch (api) {
        case RT64::UserConfiguration::GraphicsAPI::D3D12:
            return ultramodern::renderer::GraphicsApi::D3D12;
        case RT64::UserConfiguration::GraphicsAPI::Vulkan:
            return ultramodern::renderer::GraphicsApi::Vulkan;
        case RT64::UserConfiguration::GraphicsAPI::Metal:
            return ultramodern::renderer::GraphicsApi::Metal;
        case RT64::UserConfiguration::GraphicsAPI::Automatic:
            return ultramodern::renderer::GraphicsApi::Auto;
    }

    fprintf(stderr, "Unhandled `RT64::UserConfiguration::GraphicsAPI` ?\n");
    assert(false);
    std::exit(EXIT_FAILURE);
}

zelda64::renderer::RT64Context::RT64Context(uint8_t* rdram, ultramodern::renderer::WindowHandle window_handle, bool debug) {
    static unsigned char dummy_rom_header[0x40];
    recompui::set_render_hooks();

    // Set up the RT64 application core fields.
    RT64::Application::Core appCore{};
#if defined(_WIN32)
    appCore.window = window_handle.window;
#elif defined(__linux__) || defined(__ANDROID__)
    appCore.window = window_handle;
#elif defined(__APPLE__)
    appCore.window.window = window_handle.window;
    appCore.window.view = window_handle.view;
#endif

    appCore.checkInterrupts = dummy_check_interrupts;

    appCore.HEADER = dummy_rom_header;
    appCore.RDRAM = rdram;
    appCore.DMEM = DMEM;
    appCore.IMEM = IMEM;

    appCore.MI_INTR_REG = &MI_INTR_REG;

    appCore.DPC_START_REG = &DPC_START_REG;
    appCore.DPC_END_REG = &DPC_END_REG;
    appCore.DPC_CURRENT_REG = &DPC_CURRENT_REG;
    appCore.DPC_STATUS_REG = &DPC_STATUS_REG;
    appCore.DPC_CLOCK_REG = &DPC_CLOCK_REG;
    appCore.DPC_BUFBUSY_REG = &DPC_BUFBUSY_REG;
    appCore.DPC_PIPEBUSY_REG = &DPC_PIPEBUSY_REG;
    appCore.DPC_TMEM_REG = &DPC_TMEM_REG;

    ultramodern::renderer::ViRegs* vi_regs = ultramodern::renderer::get_vi_regs();

    appCore.VI_STATUS_REG = &vi_regs->VI_STATUS_REG;
    appCore.VI_ORIGIN_REG = &vi_regs->VI_ORIGIN_REG;
    appCore.VI_WIDTH_REG = &vi_regs->VI_WIDTH_REG;
    appCore.VI_INTR_REG = &vi_regs->VI_INTR_REG;
    appCore.VI_V_CURRENT_LINE_REG = &vi_regs->VI_V_CURRENT_LINE_REG;
    appCore.VI_TIMING_REG = &vi_regs->VI_TIMING_REG;
    appCore.VI_V_SYNC_REG = &vi_regs->VI_V_SYNC_REG;
    appCore.VI_H_SYNC_REG = &vi_regs->VI_H_SYNC_REG;
    appCore.VI_LEAP_REG = &vi_regs->VI_LEAP_REG;
    appCore.VI_H_START_REG = &vi_regs->VI_H_START_REG;
    appCore.VI_V_START_REG = &vi_regs->VI_V_START_REG;
    appCore.VI_V_BURST_REG = &vi_regs->VI_V_BURST_REG;
    appCore.VI_X_SCALE_REG = &vi_regs->VI_X_SCALE_REG;
    appCore.VI_Y_SCALE_REG = &vi_regs->VI_Y_SCALE_REG;

    // Set up the RT64 application configuration fields.
    RT64::ApplicationConfiguration appConfig;
    appConfig.useConfigurationFile = false;

    // Create the RT64 application.
    app = std::make_unique<RT64::Application>(appCore, appConfig);

    // Set initial user config settings based on the current settings.
    auto& cur_config = ultramodern::renderer::get_graphics_config();
    set_application_user_config(app.get(), cur_config);
    app->userConfig.developerMode = debug;
    // Texture filter comes from the Graphics menu (zelda64::TextureFilterMode) and is applied every frame in send_dl.
    app->userConfig.threePointFiltering = zelda64::get_texture_filter_mode() == zelda64::TextureFilterMode::ThreePoint;
    // Force gbi depth branches to prevent LODs from kicking in.
    app->enhancementConfig.f3dex.forceBranch = true;
    // Scale LODs based on the output resolution.
    app->enhancementConfig.textureLOD.scale = true;
    // Pick an API if the user has set an override.
    switch (cur_config.api_option) {
        case ultramodern::renderer::GraphicsApi::D3D12:
            app->userConfig.graphicsAPI = RT64::UserConfiguration::GraphicsAPI::D3D12;
            break;
        case ultramodern::renderer::GraphicsApi::Vulkan:
            app->userConfig.graphicsAPI = RT64::UserConfiguration::GraphicsAPI::Vulkan;
            break;
        case ultramodern::renderer::GraphicsApi::Metal:
            app->userConfig.graphicsAPI = RT64::UserConfiguration::GraphicsAPI::Metal;
            break;
        case ultramodern::renderer::GraphicsApi::Auto:
            app->userConfig.graphicsAPI = RT64::UserConfiguration::GraphicsAPI::Automatic;
            break;
    }

    // Set up the RT64 application.
    uint32_t thread_id = 0;
#ifdef _WIN32
    thread_id = window_handle.thread_id;
#endif
    setup_result = map_setup_result(app->setup(thread_id));
    // Get the API that RT64 chose.
    chosen_api = map_graphics_api(app->chosenGraphicsAPI);
    if (setup_result != ultramodern::renderer::SetupResult::Success) {
        app = nullptr;
        return;
    }

    // Set the application's fullscreen state.
    app->setFullScreen(cur_config.wm_option == ultramodern::renderer::WindowMode::Fullscreen);

    // Check if the selected device actually supports MSAA sample positions and MSAA for for the formats that will be used
    // and downgrade the configuration accordingly.
    if (app->device->getCapabilities().sampleLocations) {
        plume::RenderSampleCounts color_sample_counts = app->device->getSampleCountsSupported(plume::RenderFormat::R8G8B8A8_UNORM);
        plume::RenderSampleCounts depth_sample_counts = app->device->getSampleCountsSupported(plume::RenderFormat::D32_FLOAT);
        plume::RenderSampleCounts common_sample_counts = color_sample_counts & depth_sample_counts;
        device_max_msaa = compute_max_supported_aa(common_sample_counts);
        sample_positions_supported = true;
    }
    else {
        device_max_msaa = RT64::UserConfiguration::Antialiasing::None;
        sample_positions_supported = false;
    }

    high_precision_fb_enabled = app->shaderLibrary->usesHDR;
}

zelda64::renderer::RT64Context::~RT64Context() = default;

// The shadows need a light that stays put in the world while the camera turns. It comes from above and a little to the
// side in every place. Down is positive in the game's world.
constexpr float scene_light_direction[3] = { 0.507f, -0.761f, 0.406f };
constexpr float scene_light_right[3] = { -0.625f, 0.0f, 0.781f }; // Perpendicular to it.
constexpr float world_up[3] = { 0.0f, -1.0f, 0.0f };

// Matrix tags of patches/tag_helper.h that cast shadows: actors, static actors, bosses, Mega Man and drops.
constexpr uint32_t shadow_caster_tags = (1 << 1) | (1 << 2) | (1 << 3) | (1 << 4) | (1 << 5);
constexpr uint32_t solid_tree_tag = 1u << 15;

// View of the scene: rotation in 3x3 s16 (4.12, one row per view axis) and translation in 3 s32 after them.
constexpr uint32_t view_matrix = 0x1D4760;
constexpr uint32_t view_translation = view_matrix + 0x14;

struct SceneCamera {
    float rows[3][3]; // One per view axis.
    float position[3]; // In the world.
    uint32_t cuts; // Changes every time the camera jumps somewhere else.
};

// The game draws everything already in view space, so the camera is read from its view matrix.
static SceneCamera read_scene_camera(const uint8_t* rdram, const int32_t* view_fraction) {
    constexpr float cut_distance = 300.0f;
    constexpr float cut_cosine = 0.9f;
    constexpr float world_loop = 7168.0f; // The city moves everything this far along z when it runs out of map.
    static SceneCamera previous = {};
    static float loop_offset = 0.0f;
    SceneCamera camera = {};
    float translation[3];
    for (int row = 0; row < 3; row++) {
        translation[row] = float(*reinterpret_cast<const int32_t*>(rdram + view_translation + row * sizeof(int32_t))) + ((view_fraction != nullptr) ? view_fraction[row] / 65536.0f : 0.0f);
        for (int column = 0; column < 3; column++) {
            const uint32_t address = view_matrix + (row * 3 + column) * sizeof(int16_t);
            camera.rows[row][column] = *reinterpret_cast<const int16_t*>(rdram + (address ^ 2)) / 4096.0f;
        }
    }

    // The matrix is rounded and the camera can be tens of thousands of units away from the origin. The transpose would move it by
    // several units every time that it turns, but the inverse gives back the position that the game used.
    auto cross = [](const float (&a)[3], const float (&b)[3], float (&result)[3]) {
        for (int i = 0; i < 3; i++) {
            result[i] = a[(i + 1) % 3] * b[(i + 2) % 3] - a[(i + 2) % 3] * b[(i + 1) % 3];
        }
    };
    auto dot = [](const float (&a)[3], const float (&b)[3]) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; };
    auto normalize = [&](float (&a)[3]) {
        const float length = std::max(std::sqrt(dot(a, a)), 1e-6f);
        for (float& value : a) {
            value /= length;
        }
    };
    float cofactors[3][3];
    for (int row = 0; row < 3; row++) {
        cross(camera.rows[(row + 1) % 3], camera.rows[(row + 2) % 3], cofactors[row]);
    }
    const float determinant = dot(camera.rows[0], cofactors[0]);
    if (std::abs(determinant) > 0.1f) {
        for (int axis = 0; axis < 3; axis++) {
            camera.position[axis] = -(cofactors[0][axis] * translation[0] + cofactors[1][axis] * translation[1] + cofactors[2][axis] * translation[2]) / determinant;
        }
    }

    normalize(camera.rows[2]);
    const float slant = dot(camera.rows[0], camera.rows[2]);
    for (int column = 0; column < 3; column++) {
        camera.rows[0][column] -= camera.rows[2][column] * slant;
    }
    normalize(camera.rows[0]);
    cross(camera.rows[2], camera.rows[0], camera.rows[1]);
    if (determinant < 0.0f) {
        for (float& value : camera.rows[1]) {
            value = -value;
        }
    }

    // Nothing around the player changes in a loop, so the light can't notice it either.
    camera.position[2] += loop_offset;
    const float moved_z = previous.position[2] - camera.position[2];
    if (std::abs(std::abs(moved_z) - world_loop) < cut_distance) {
        const float offset = std::copysign(world_loop, moved_z);
        loop_offset += offset;
        camera.position[2] += offset;
    }

    const float moved = std::hypot(camera.position[0] - previous.position[0], camera.position[1] - previous.position[1], camera.position[2] - previous.position[2]);
    const bool cut = (dot(camera.rows[2], previous.rows[2]) < cut_cosine) || (moved > cut_distance);
    camera.cuts = previous.cuts + (cut ? 1 : 0);
    previous = camera;
    return camera;
}

static interop::float3 rotate_to_view(const SceneCamera& camera, const float (&direction)[3]) {
    float view[3];
    for (int row = 0; row < 3; row++) {
        view[row] = camera.rows[row][0] * direction[0] + camera.rows[row][1] * direction[1] + camera.rows[row][2] * direction[2];
    }
    return { view[0], view[1], view[2] };
}

// Position of the camera along the axes of the light, which RT64 can't work out without losing precision.
static interop::float3 position_along_light(const SceneCamera& camera) {
    const float (&l)[3] = scene_light_direction;
    const float (&r)[3] = scene_light_right;
    const float axes[3][3] = { { l[0], l[1], l[2] }, { r[0], r[1], r[2] }, { l[1] * r[2] - l[2] * r[1], l[2] * r[0] - l[0] * r[2], l[0] * r[1] - l[1] * r[0] } };
    float along[3];
    for (int i = 0; i < 3; i++) {
        along[i] = camera.position[0] * axes[i][0] + camera.position[1] * axes[i][1] + camera.position[2] * axes[i][2];
    }
    return { along[0], along[1], along[2] };
}

// Indoors the game draws no sky. The flags of a layer are bit 0 for active and bit 1 for drawn.
static bool is_outdoors(const uint8_t* rdram) {
    constexpr uint32_t sky_layers = 0x204430;
    constexpr uint32_t sky_layer_size = 0x38;
    constexpr uint32_t sky_layer_count = 11;
    constexpr uint32_t scene_address = 0x1BC438; // u8 scene and u8 area.

    // Places with a sky and a roof.
    switch ((rdram[scene_address ^ 3] << 8) | rdram[(scene_address + 1) ^ 3]) {
    case 0x0B00: case 0x0B04: // Cabins of the Bonnes' boats in the lake.
    case 0x1500: // Their cabin in the epilogue.
    case 0x1601: // Bridge of the Flutter.
    case 0x1701: case 0x1702: // Bridges of the Flutter and of the Gesellschaft in their battle.
    case 0x1901: // Hangar of the old city.
    case 0x1D00: case 0x1D01: case 0x1D02: // Underground city.
        return false;
    }

    for (uint32_t i = 0; i < sky_layer_count; i++) {
        if ((rdram[(sky_layers + i * sky_layer_size) ^ 3] & 3) == 3) {
            return true;
        }
    }

    return false;
}

// Hashes that RT64 gives to the textures of the water, or to their palettes where the game animates the texture itself.
static const std::unordered_set<uint64_t> water_textures = {
    0x9c671adb5247a995, // Sea around the tower of the tutorial.
    0x0052fbcc51590e9f, // Lake.
    0x899c527395e61c36, // Fountain of the City Hall.
    0x914808f7474f04b4, // Sewers of Downtown.
    0x329077214d929373, // Sea seen from Uptown, by its textures: the pavement has the same palette. This one goes to the horizon.
    0xe64838d86ac33afe,
    0x823305770f42200c,
};

static float player_shadow_strength = 1.0f;

void zelda64::renderer::set_player_shadow_strength(float strength) {
    player_shadow_strength = strength;
}

// The game only reports it while its gameplay camera runs, so it lasts a few frames.
static int32_t aim_distance = 0;
static int32_t aim_distance_frames = 0;

void zelda64::renderer::set_aim_distance(int32_t distance) {
    aim_distance = distance;
    aim_distance_frames = 4;
}

// What the effects need to know about a frame. The game is already working on the next one when the display list gets to RT64.
struct SceneFrame {
    uint32_t display_list = 0;
    SceneCamera camera = {};
    bool interpolated = true;
    bool outdoors = false;
    bool title = false;
    bool event = false;
    float aim = 0.0f;
    float player_shadow_strength = 1.0f;
};

static std::mutex scene_frames_mutex;
static std::array<SceneFrame, 4> scene_frames;
static size_t scene_frame_next = 0;

static SceneFrame read_scene_frame(const uint8_t* rdram, uint32_t display_list, bool interpolated, const int32_t* view_fraction) {
    constexpr uint32_t event_active = 0x1BC5B0; // u8, 1 while a cutscene plays.
    constexpr uint32_t main_task = 0x1BBAF0; // u32, the function that runs the current mode of the game.
    constexpr uint32_t title_task = 0x8005D240;
    SceneFrame frame;
    frame.display_list = display_list;
    frame.camera = read_scene_camera(rdram, view_fraction);
    frame.interpolated = interpolated;
    frame.outdoors = is_outdoors(rdram);
    frame.title = *reinterpret_cast<const uint32_t*>(rdram + main_task) == title_task;
    frame.event = rdram[event_active ^ 3] != 0;
    frame.aim = (aim_distance_frames > 0) ? float(aim_distance) : 0.0f;
    frame.player_shadow_strength = player_shadow_strength;
    aim_distance_frames = std::max(aim_distance_frames - 1, 0);
    return frame;
}

void zelda64::renderer::capture_scene(const uint8_t* rdram, uint32_t display_list, bool interpolated, const int32_t* view_fraction) {
    std::lock_guard lock(scene_frames_mutex);
    scene_frames[scene_frame_next] = read_scene_frame(rdram, display_list & 0x3FFFFFF, interpolated, view_fraction);
    scene_frame_next = (scene_frame_next + 1) % scene_frames.size();
}

static SceneFrame find_scene_frame(const uint8_t* rdram, uint32_t display_list) {
    std::lock_guard lock(scene_frames_mutex);
    for (size_t i = 1; i <= scene_frames.size(); i++) {
        const SceneFrame& frame = scene_frames[(scene_frame_next + scene_frames.size() - i) % scene_frames.size()];
        if (frame.display_list == display_list) {
            return frame;
        }
    }

    // Not a display list of the game's renderer.
    return read_scene_frame(rdram, display_list, true, nullptr);
}

// Cutscenes focus on their subject. While playing there is only a hint of blur very far away, and aiming focuses on what is
// under the crosshair. The title screen has none: its logo is behind the Servbots.
template <typename Extended>
static void set_depth_of_field(Extended& extended, const SceneFrame& frame) {
    constexpr uint32_t characters = (1 << 1) | (1 << 3) | (1 << 4); // Actors, bosses and Mega Man.
    constexpr float far_distance = 5000.0f;
    constexpr float far_strength = 0.2f;
    constexpr float aim_strength = 0.3f;
    constexpr float aim_distance_min = 1200.0f; // Around the player it is always sharp.
    constexpr float aim_margin = 1.3f; // Enemies are thicker than the point under the crosshair.
    const float aim = frame.aim;

    // Mega Man, characters and objects, drops, shots, effects and sprites.
    extended.depthOfFieldTags = shadow_caster_tags | (1 << 6) | (1 << 7) | (1 << 9) | (1 << 13) | (1 << 14);
    extended.depthOfFieldDistance = (aim > 0.0f) ? std::max(aim * aim_margin, aim_distance_min) : far_distance;
    extended.depthOfFieldStrength = (aim > 0.0f) ? aim_strength : far_strength;
    extended.depthOfFieldSubjectTags = characters;

    const zelda64::DepthOfFieldMode mode = zelda64::get_depth_of_field_mode();
    if ((mode == zelda64::DepthOfFieldMode::Off) || frame.title) {
        extended.depthOfFieldMode = 0;
    }
    else if (frame.event) {
        extended.depthOfFieldMode = 2;
        extended.depthOfFieldStrength = 1.0f;
    }
    else {
        extended.depthOfFieldMode = (mode == zelda64::DepthOfFieldMode::Always) ? 1 : 0;
    }
}

void zelda64::renderer::RT64Context::send_dl(const OSTask* task) {
    check_texture_pack_actions();
    const SceneFrame frame = find_scene_frame(app->core.RDRAM, task->t.data_ptr & 0x3FFFFFF);
    const SceneCamera& camera = frame.camera;
    // Live switch from the Graphics menu; RT64 reads this flag while building each frame.
    app->userConfig.threePointFiltering = zelda64::get_texture_filter_mode() == zelda64::TextureFilterMode::ThreePoint;
    app->state->extended.ambientOcclusionLevel = static_cast<uint8_t>(zelda64::get_ambient_occlusion_level());
    app->state->extended.contactShadowLevel = static_cast<uint8_t>(zelda64::get_contact_shadow_level());
    app->state->extended.cloudShadowLevel = frame.outdoors ? static_cast<uint8_t>(zelda64::get_cloud_shadow_level()) : 0;
    app->state->extended.waterLevel = static_cast<uint8_t>(zelda64::get_water_level());
    app->state->extended.waterTextures = &water_textures;
    app->state->extended.globalIlluminationLevel = static_cast<uint8_t>(zelda64::get_global_illumination_level());
    app->state->extended.bloomLevel = static_cast<uint8_t>(zelda64::get_bloom_level());
    set_depth_of_field(app->state->extended, frame);
    app->state->extended.viewCutCount = camera.cuts;
    app->state->extended.lightDirection = rotate_to_view(camera, scene_light_direction);
    app->state->extended.lightRight = rotate_to_view(camera, scene_light_right);
    app->state->extended.cameraPosition = position_along_light(camera);
    app->state->extended.viewInterpolated = frame.interpolated;
    app->state->extended.worldUp = rotate_to_view(camera, world_up);
    app->state->extended.shadowCasterTags = shadow_caster_tags | solid_tree_tag;
    app->state->extended.cloudlessTags = solid_tree_tag; // Each clump of leaves would get darker by its own slope. The flat ones don't get them either.
    app->state->extended.fadingCasterTags = 1 << 4; // Mega Man.
    app->state->extended.fadingCasterStrength = frame.player_shadow_strength;
    app->state->rsp->reset();
    app->interpreter->loadUCodeGBI(task->t.ucode & 0x3FFFFFF, task->t.ucode_data & 0x3FFFFFF, true);
    app->processDisplayLists(app->core.RDRAM, task->t.data_ptr & 0x3FFFFFF, 0, true);
}

void zelda64::renderer::RT64Context::update_screen() {
    app->updateScreen();
}

void zelda64::renderer::RT64Context::shutdown() {
    if (app != nullptr) {
        app->end();
    }
}

bool zelda64::renderer::RT64Context::update_config(const ultramodern::renderer::GraphicsConfig& old_config, const ultramodern::renderer::GraphicsConfig& new_config) {
    if (old_config == new_config) {
        return false;
    }

    if (new_config.wm_option != old_config.wm_option) {
        app->setFullScreen(new_config.wm_option == ultramodern::renderer::WindowMode::Fullscreen);
    }

    set_application_user_config(app.get(), new_config);

    app->updateUserConfig(true);

    if (new_config.msaa_option != old_config.msaa_option) {
        app->updateMultisampling();
    }
    return true;
}

void zelda64::renderer::RT64Context::enable_instant_present() {
    // Enable the present early presentation mode for minimal latency.
    app->enhancementConfig.presentation.mode = RT64::EnhancementConfiguration::Presentation::Mode::PresentEarly;

    app->updateEnhancementConfig();
}

uint32_t zelda64::renderer::RT64Context::get_display_framerate() const {
    return app->presentQueue->ext.sharedResources->swapChainRate;
}

float zelda64::renderer::RT64Context::get_resolution_scale() const {
    constexpr int ReferenceHeight = 240;
    switch (app->userConfig.resolution) {
        case RT64::UserConfiguration::Resolution::WindowIntegerScale:
            if (app->sharedQueueResources->swapChainHeight > 0) {
                return std::max(float((app->sharedQueueResources->swapChainHeight + ReferenceHeight - 1) / ReferenceHeight), 1.0f);
            }
            else {
                return 1.0f;
            }
        case RT64::UserConfiguration::Resolution::Manual:
            return float(app->userConfig.resolutionMultiplier);
        case RT64::UserConfiguration::Resolution::Original:
        default:
            return 1.0f;
    }
}

void zelda64::renderer::RT64Context::check_texture_pack_actions() {
    bool packs_changed = false;
    TexturePackAction cur_action;
    while (texture_pack_action_queue.try_dequeue(cur_action)) {
        std::visit(overloaded{
            [&](TexturePackDisableAction &to_disable) {
                enabled_texture_packs.erase(to_disable.mod_id);
                packs_changed = true;
            },
            [&](TexturePackEnableAction &to_enable) {
                enabled_texture_packs.insert(to_enable.mod_id);
                packs_changed = true;
            },
            [&](TexturePackSecondaryDisableAction &to_override_disable) {
                secondary_disabled_texture_packs.insert(to_override_disable.mod_id);
                packs_changed = true;
            },
            [&](TexturePackSecondaryEnableAction &to_override_enable) {
                secondary_disabled_texture_packs.erase(to_override_enable.mod_id);
                packs_changed = true;
            },
            [&](TexturePackUpdateAction &) {
                packs_changed = true;
            }
        }, cur_action);
    }

    // If any packs were disabled, unload all packs and load all the active ones.
    if (packs_changed) {
        // Sort the enabled texture packs in reverse order so that earlier ones override later ones.
        std::vector<std::string> sorted_texture_packs{};
        sorted_texture_packs.reserve(enabled_texture_packs.size());
        for (const std::string& mod : enabled_texture_packs) {
            if (!secondary_disabled_texture_packs.contains(mod)) {
                sorted_texture_packs.emplace_back(mod);
            }
        }

        std::sort(sorted_texture_packs.begin(), sorted_texture_packs.end(),
            [](const std::string& lhs, const std::string& rhs) {
                return recomp::mods::get_mod_order_index(lhs) > recomp::mods::get_mod_order_index(rhs);
            }
        );

        // Build the path list from the sorted mod list.
        std::vector<RT64::ReplacementDirectory> replacement_directories;
        replacement_directories.reserve(enabled_texture_packs.size());
        for (const std::string &mod_id : sorted_texture_packs) {
            replacement_directories.emplace_back(RT64::ReplacementDirectory(recomp::mods::get_mod_filename(mod_id)));
        }

        if (!replacement_directories.empty()) {
            app->textureCache->loadReplacementDirectories(replacement_directories);
        }
        else {
            app->textureCache->clearReplacementDirectories();
        }
    }
}

RT64::UserConfiguration::Antialiasing zelda64::renderer::RT64MaxMSAA() {
    return device_max_msaa;
}

std::unique_ptr<ultramodern::renderer::RendererContext> zelda64::renderer::create_render_context(uint8_t* rdram, ultramodern::renderer::WindowHandle window_handle, bool developer_mode) {
    return std::make_unique<zelda64::renderer::RT64Context>(rdram, window_handle, developer_mode);
}

bool zelda64::renderer::RT64SamplePositionsSupported() {
    return sample_positions_supported;
}

bool zelda64::renderer::RT64HighPrecisionFBEnabled() {
    return high_precision_fb_enabled;
}

void zelda64::renderer::trigger_texture_pack_update() {
    texture_pack_action_queue.enqueue(TexturePackUpdateAction{});
}

void zelda64::renderer::enable_texture_pack(const recomp::mods::ModContext& context, const recomp::mods::ModHandle& mod) {
    texture_pack_action_queue.enqueue(TexturePackEnableAction{mod.manifest.mod_id});

    // Check for the texture pack enabled config option.
    const recomp::mods::ConfigSchema& config_schema = context.get_mod_config_schema(mod.manifest.mod_id);
    auto find_it = config_schema.options_by_id.find(zelda64::renderer::special_option_texture_pack_enabled);
    if (find_it != config_schema.options_by_id.end()) {
        const recomp::mods::ConfigOption& config_option = config_schema.options[find_it->second];

        if (is_texture_pack_enable_config_option(config_option, false)) {
            recomp::mods::ConfigValueVariant value_variant = context.get_mod_config_value(mod.manifest.mod_id, config_option.id);
            uint32_t value;
            if (uint32_t* value_ptr = std::get_if<uint32_t>(&value_variant)) {
                value = *value_ptr;
            }
            else {
                value = 0;
            }

            if (value) {
                zelda64::renderer::secondary_enable_texture_pack(mod.manifest.mod_id);
            }
            else {
                zelda64::renderer::secondary_disable_texture_pack(mod.manifest.mod_id);
            }
        }
    }
}

void zelda64::renderer::disable_texture_pack(const recomp::mods::ModHandle& mod) {
    texture_pack_action_queue.enqueue(TexturePackDisableAction{mod.manifest.mod_id});
}

void zelda64::renderer::secondary_enable_texture_pack(const std::string& mod_id) {
    texture_pack_action_queue.enqueue(TexturePackSecondaryEnableAction{mod_id});
}

void zelda64::renderer::secondary_disable_texture_pack(const std::string& mod_id) {
    texture_pack_action_queue.enqueue(TexturePackSecondaryDisableAction{mod_id});
}


// HD texture enable option. Must be an enum with two options.
// The first option is treated as disabled and the second option is treated as enabled.
bool zelda64::renderer::is_texture_pack_enable_config_option(const recomp::mods::ConfigOption& option, bool show_errors) {
    if (option.id == zelda64::renderer::special_option_texture_pack_enabled) {
        if (option.type != recomp::mods::ConfigOptionType::Enum) {
            if (show_errors) {
                recompui::message_box(("Mod has the special config option id for enabling an HD texture pack (\"" + zelda64::renderer::special_option_texture_pack_enabled + "\"), but the config option is not an enum.").c_str());
            }
            return false;
        }

        const recomp::mods::ConfigOptionEnum &option_enum = std::get<recomp::mods::ConfigOptionEnum>(option.variant);
        if (option_enum.options.size() != 2) {
            if (show_errors) {
                recompui::message_box(("Mod has the special config option id for enabling an HD texture pack (\"" + zelda64::renderer::special_option_texture_pack_enabled + "\"), but the config option doesn't have exactly 2 values.").c_str());
            }
            return false;
        }

        return true;
    }
    return false;
}