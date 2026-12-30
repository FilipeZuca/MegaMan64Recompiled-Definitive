#include <atomic>
#include <chrono>
#include <cstring>
#include <mutex>
#include <utility>

#include "ultramodern/ultramodern.hpp"
#include "recomp.h"
#include "recomp_input.h"
#include "zelda_config.h"
#include "zelda_debug.h"
#include "recomp_ui.h"
#include "librecomp/mods.hpp"
#include "SDL.h"
#include "promptfont.h"
#include "GamepadMotion.hpp"

constexpr float axis_threshold = 0.5f;

struct ControllerState {
    SDL_GameController* controller;
    std::array<float, 3> latest_accelerometer;
    GamepadMotion motion;
    uint32_t prev_gyro_timestamp;
    ControllerState() : controller{}, latest_accelerometer{}, motion{}, prev_gyro_timestamp{} {
        motion.Reset();
        motion.SetCalibrationMode(GamepadMotionHelpers::CalibrationMode::Stillness | GamepadMotionHelpers::CalibrationMode::SensorFusion);
    };
};

static struct {
    const Uint8* keys = nullptr;
    SDL_Keymod keymod = SDL_Keymod::KMOD_NONE;
    int numkeys = 0;
    std::atomic_int32_t mouse_wheel_pos = 0;
    std::mutex cur_controllers_mutex;
    std::vector<SDL_GameController*> cur_controllers{};
    std::unordered_map<SDL_JoystickID, ControllerState> controller_states;
    
    std::array<float, 2> rotation_delta{};
    std::array<float, 2> mouse_delta{};
    std::mutex pending_input_mutex;
    std::array<float, 2> pending_rotation_delta{};
    std::array<float, 2> pending_mouse_delta{};
    // Motion for the mouse camera, which is consumed once per game frame instead of once per input poll.
    std::array<float, 2> mouse_camera_delta{};
    std::chrono::steady_clock::time_point mouse_camera_last_consume{};

    float cur_rumble;
    bool rumble_active;
} InputState;

static struct {
    std::list<std::filesystem::path> files_dropped;
} DropState;

std::atomic<recomp::InputDevice> scanning_device = recomp::InputDevice::COUNT;
std::atomic<recomp::InputField> scanned_input;

enum class InputType {
    None = 0, // Using zero for None ensures that default initialized InputFields are unbound.
    Keyboard,
    Mouse,
    ControllerDigital,
    ControllerAnalog // Axis input_id values are the SDL value + 1
};

void set_scanned_input(recomp::InputField value) {
    scanning_device.store(recomp::InputDevice::COUNT);
    scanned_input.store(value);
}

recomp::InputField recomp::get_scanned_input() {
    recomp::InputField ret = scanned_input.load();
    scanned_input.store({});
    return ret;
}

void recomp::start_scanning_input(recomp::InputDevice device) {
    scanned_input.store({});
    scanning_device.store(device);
}

void recomp::stop_scanning_input() {
    scanning_device.store(recomp::InputDevice::COUNT);
}

void queue_if_enabled(SDL_Event* event) {
    if (!recomp::all_input_disabled()) {
        recompui::queue_event(*event);
    }
}

static std::atomic_bool cursor_enabled = true;
// Sprint toggled with a controller, and when the left stick last went idle (sprint stops after a short pause in movement).
static std::atomic_bool sprint_toggled = false;
static std::chrono::steady_clock::time_point sprint_idle_since{};

// Lock-On presses for the target focus, consumed by the camera patch.
static std::atomic_int focus_presses = 0;

int recomp::consume_focus_presses() {
    return focus_presses.exchange(0);
}

// Whether a PlayStation pad is connected, so prompts use Sony glyphs. Updated on connect/disconnect because the per-frame
// controller list is only refreshed once the game is running, which left the launcher and menus on Xbox glyphs.
static std::atomic_bool sony_controller_connected = false;
static std::atomic_bool sony_dualsense_connected = true;

static void update_sony_controller_connected() {
    bool found = false;
    bool dualsense = false;
    for (const auto& [id, state] : InputState.controller_states) {
        (void)id;
        switch (state.controller ? SDL_GameControllerGetType(state.controller) : SDL_CONTROLLER_TYPE_UNKNOWN) {
        case SDL_CONTROLLER_TYPE_PS5:
            found = true;
            dualsense = true;
            break;
        case SDL_CONTROLLER_TYPE_PS3:
        case SDL_CONTROLLER_TYPE_PS4:
            found = true;
            break;
        default:
            break;
        }
    }
    sony_controller_connected = found;
    if (found) {
        sony_dualsense_connected = dualsense;
    }
}

// True while the cursor is captured for the mouse camera, which is the only time mouse buttons reach the game.
static std::atomic_bool mouse_camera_cursor_locked = false;
// Bitmask of held mouse buttons, indexed by SDL_BUTTON_* values.
static std::atomic_uint32_t mouse_buttons_held = 0;
// Wheel notches for the mouse camera's third person zoom.
static std::atomic_int mouse_camera_wheel = 0;
// Third person mouse camera: a quick right click uses the special weapon, holding it aims over the shoulder.
constexpr auto right_tap_threshold = std::chrono::milliseconds(200);
// How long the special weapon button stays pressed after a quick click, so the game sees it.
constexpr auto right_tap_pulse = std::chrono::milliseconds(100);
static std::atomic<std::chrono::steady_clock::time_point> right_press_time{};
static std::atomic<std::chrono::steady_clock::time_point> right_tap_time{};

void recompui::set_cursor_visible(bool visible) {
    cursor_enabled.store(visible);
}

bool should_override_keystate(SDL_Scancode key, SDL_Keymod mod) {
    // Override Enter when Alt is held.
    if (key == SDL_Scancode::SDL_SCANCODE_RETURN) {
        if (mod & SDL_Keymod::KMOD_ALT) {
            return true;
        }
    }

    return false;        
}

// Button prompts follow the device used last: keyboard/mouse, or a PlayStation or other (Xbox style) pad.
static std::atomic_int last_prompt_style = -1; // recomp::PromptStyle, -1 until something is used.
static std::atomic_int last_sony_dualsense = -1; // 1 = PS5 DualSense (monochrome), 0 = PS3/PS4 DualShock (colored), -1 = default

static void track_prompt_style(SDL_Event* event) {
    SDL_JoystickID which = -1;
    switch (event->type) {
    case SDL_EventType::SDL_KEYDOWN:
    case SDL_EventType::SDL_MOUSEBUTTONDOWN:
        last_prompt_style = (int)recomp::PromptStyle::Keyboard;
        return;
    case SDL_EventType::SDL_CONTROLLERBUTTONDOWN:
        which = event->cbutton.which;
        break;
    case SDL_EventType::SDL_CONTROLLERAXISMOTION:
        if (event->caxis.value > 16000 || event->caxis.value < -16000) {
            which = event->caxis.which;
        }
        break;
    default:
        break;
    }
    if (which >= 0) {
        SDL_GameController* pad = SDL_GameControllerFromInstanceID(which);
        switch (pad ? SDL_GameControllerGetType(pad) : SDL_CONTROLLER_TYPE_UNKNOWN) {
        case SDL_CONTROLLER_TYPE_PS5:
            last_prompt_style = (int)recomp::PromptStyle::PlayStation;
            last_sony_dualsense = 1;
            break;
        case SDL_CONTROLLER_TYPE_PS3:
        case SDL_CONTROLLER_TYPE_PS4:
            last_prompt_style = (int)recomp::PromptStyle::PlayStation;
            last_sony_dualsense = 0;
            break;
        default:
            last_prompt_style = (int)recomp::PromptStyle::Xbox;
            break;
        }
    }
}

// Name of a key in the letters the legends have (A-Z, 0-9), short enough for a key cap.
static std::string key_label(SDL_Scancode key) {
    switch (key) {
    case SDL_SCANCODE_RETURN:
    case SDL_SCANCODE_KP_ENTER: return "ENTER";
    case SDL_SCANCODE_ESCAPE: return "ESC";
    case SDL_SCANCODE_BACKSPACE: return "BKSP";
    case SDL_SCANCODE_CAPSLOCK: return "CAPS";
    case SDL_SCANCODE_DELETE: return "DEL";
    case SDL_SCANCODE_INSERT: return "INS";
    case SDL_SCANCODE_PAGEUP: return "PGUP";
    case SDL_SCANCODE_PAGEDOWN: return "PGDN";
    case SDL_SCANCODE_LCTRL:
    case SDL_SCANCODE_RCTRL: return "CTRL";
    case SDL_SCANCODE_LSHIFT:
    case SDL_SCANCODE_RSHIFT: return "SHIFT";
    case SDL_SCANCODE_LALT:
    case SDL_SCANCODE_RALT: return "ALT";
    default: break;
    }
    std::string name = SDL_GetScancodeName(key), label;
    if (name.starts_with("Keypad ")) {
        name.replace(0, 7, "NUM");
    }
    for (char c : name) {
        if (isalnum((unsigned char)c)) {
            label += (char)toupper((unsigned char)c);
        }
    }
    return label;
}

int recomp::get_prompt_binding(recomp::GameInput input, std::string& label, bool mouse_first) {
    label.clear();
    if (input == recomp::GameInput::COUNT) {
        return -1;
    }
    if (recomp::get_prompt_style() == PromptStyle::Keyboard) {
        // A key before a mouse button, and Tab before other keys: the icons in the game's text show the map as Tab.
        const recomp::InputField* best = nullptr;
        for (size_t binding = 0; binding < recomp::bindings_per_input; binding++) {
            const recomp::InputField& field = recomp::get_input_binding(input, binding, recomp::InputDevice::Keyboard);
            const bool key = field.input_type == (uint32_t)InputType::Keyboard;
            if (mouse_first && field.input_type == (uint32_t)InputType::Mouse) {
                best = &field;
                break;
            }
            if ((key && (best == nullptr || best->input_type != field.input_type || field.input_id == SDL_SCANCODE_TAB)) ||
                (field.input_type == (uint32_t)InputType::Mouse && best == nullptr)) {
                best = &field;
            }
        }
        if (best == nullptr) {
            return -1;
        }
        if (best->input_type == (uint32_t)InputType::Keyboard) {
            label = key_label((SDL_Scancode)best->input_id);
        } else {
            label = best->input_id == SDL_BUTTON_LEFT ? "LMB" : best->input_id == SDL_BUTTON_RIGHT ? "RMB" :
                best->input_id == SDL_BUTTON_MIDDLE ? "MMB" : "MOUSE" + std::to_string(best->input_id);
        }
        return 0;
    }
    for (size_t binding = 0; binding < recomp::bindings_per_input; binding++) {
        const recomp::InputField& field = recomp::get_input_binding(input, binding, recomp::InputDevice::Controller);
        if (field.input_type == (uint32_t)InputType::ControllerDigital) {
            return field.input_id;
        }
        if (field.input_type == (uint32_t)InputType::ControllerAnalog) {
            switch (abs(field.input_id) - 1) {
            case SDL_CONTROLLER_AXIS_TRIGGERLEFT: return 15;
            case SDL_CONTROLLER_AXIS_TRIGGERRIGHT: return 16;
            case SDL_CONTROLLER_AXIS_RIGHTX:
            case SDL_CONTROLLER_AXIS_RIGHTY: return SDL_CONTROLLER_BUTTON_RIGHTSTICK;
            default: return SDL_CONTROLLER_BUTTON_LEFTSTICK;
            }
        }
    }
    return -1;
}

recomp::PromptStyle recomp::get_prompt_style() {
    int style = last_prompt_style.load();
    if (style < 0) {
        return sony_controller_connected.load() ? PromptStyle::PlayStation : PromptStyle::Xbox;
    }
    return (PromptStyle)style;
}

bool recomp::is_dualsense_controller() {
    int ds = last_sony_dualsense.load();
    if (ds >= 0) {
        return ds != 0;
    }
    return sony_dualsense_connected.load();
}

// The game's own text draws N64 button icons (font textures). One small texture pack per device redraws them with
// that device's buttons (texturas/prompt_glyphs.py); keep the one for the device in use on, the others off.
// The Classic layout disables all prompt packs so the original N64 button icons show.
static void sync_prompt_pack() {
    static int applied = -2;
    static const char* const packs[] = { "mm64_prompts_ps", "mm64_prompts_xbox", "mm64_prompts_kb", "mm64_prompts_ps4" };
    int target = -1;
    if (zelda64::get_button_layout() == zelda64::ButtonLayout::Modern) {
        int style = (int)recomp::get_prompt_style();
        if (style == 0) {
            target = recomp::is_dualsense_controller() ? 0 : 3;
        } else if (style >= 1 && style <= 2) {
            target = style;
        }
    }
    if (target == applied) {
        return;
    }
    applied = target;
    for (int i = 0; i < 4; i++) {
        recomp::mods::enable_mod(packs[i], i == target); // no-op when the pack is not installed
    }
}

bool sdl_event_filter(void* userdata, SDL_Event* event) {
    track_prompt_style(event);
    sync_prompt_pack();
    switch (event->type) {
    case SDL_EventType::SDL_KEYDOWN:
        {
            SDL_KeyboardEvent* keyevent = &event->key;

            // Skip repeated events when not in the menu
            if (!recompui::is_context_capturing_input() &&
                event->key.repeat) {
                break;
            }

            if ((keyevent->keysym.scancode == SDL_Scancode::SDL_SCANCODE_RETURN && (keyevent->keysym.mod & SDL_Keymod::KMOD_ALT)) ||
                keyevent->keysym.scancode == SDL_Scancode::SDL_SCANCODE_F11
            ) {
                recompui::toggle_fullscreen();
            }
            if (scanning_device != recomp::InputDevice::COUNT) {
                if (keyevent->keysym.scancode == SDL_Scancode::SDL_SCANCODE_ESCAPE) {
                    recomp::cancel_scanning_input();
                } else if (scanning_device == recomp::InputDevice::Keyboard) {
                    set_scanned_input({(uint32_t)InputType::Keyboard, keyevent->keysym.scancode});
                }
            } else {
                // F5 starts the current stage of the Debug tab again.
                if (keyevent->keysym.scancode == SDL_Scancode::SDL_SCANCODE_F5 && zelda64::get_debug_mode_enabled() &&
                    !recompui::is_context_capturing_input()) {
                    zelda64::repeat_stage();
                }
                if (!should_override_keystate(keyevent->keysym.scancode, static_cast<SDL_Keymod>(keyevent->keysym.mod))) {
                    queue_if_enabled(event);
                }
            }
        }
        break;
    case SDL_EventType::SDL_CONTROLLERDEVICEADDED:
        {
            SDL_ControllerDeviceEvent* controller_event = &event->cdevice;
            SDL_GameController* controller = SDL_GameControllerOpen(controller_event->which);
            printf("Controller added: %d\n", controller_event->which);
            if (controller != nullptr) {
                printf("  Instance ID: %d\n", SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(controller)));
                ControllerState& state = InputState.controller_states[SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(controller))];
                state.controller = controller;
                update_sony_controller_connected();

                if (SDL_GameControllerHasSensor(controller, SDL_SensorType::SDL_SENSOR_GYRO) && SDL_GameControllerHasSensor(controller, SDL_SensorType::SDL_SENSOR_ACCEL)) {
                    SDL_GameControllerSetSensorEnabled(controller, SDL_SensorType::SDL_SENSOR_GYRO, SDL_TRUE);
                    SDL_GameControllerSetSensorEnabled(controller, SDL_SensorType::SDL_SENSOR_ACCEL, SDL_TRUE);
                }
            }
        }
        break;
    case SDL_EventType::SDL_CONTROLLERDEVICEREMOVED:
        {
            SDL_ControllerDeviceEvent* controller_event = &event->cdevice;
            printf("Controller removed: %d\n", controller_event->which);
            InputState.controller_states.erase(controller_event->which);
            update_sony_controller_connected();
        }
        break;
    case SDL_EventType::SDL_QUIT: {
        if (!ultramodern::is_game_started()) {
            ultramodern::quit();
            return true;
        }

        zelda64::open_quit_game_prompt();
        recompui::activate_mouse();
        break;
    }
    case SDL_EventType::SDL_MOUSEBUTTONDOWN:
        {
            SDL_MouseButtonEvent* button_event = &event->button;
            mouse_buttons_held.fetch_or(SDL_BUTTON(button_event->button));
            if (scanning_device == recomp::InputDevice::Keyboard) {
                set_scanned_input({(uint32_t)InputType::Mouse, button_event->button});
                break;
            }
            if (button_event->button == SDL_BUTTON_RIGHT) {
                right_press_time = std::chrono::steady_clock::now();
            }
        }
        queue_if_enabled(event);
        break;
    case SDL_EventType::SDL_MOUSEBUTTONUP:
        mouse_buttons_held.fetch_and(~SDL_BUTTON(event->button.button));
        if (event->button.button == SDL_BUTTON_RIGHT && mouse_camera_cursor_locked) {
            auto now = std::chrono::steady_clock::now();
            if (now - right_press_time.load() < right_tap_threshold) {
                right_tap_time = now;
            }
        }
        queue_if_enabled(event);
        break;
    case SDL_EventType::SDL_MOUSEWHEEL:
        {
            SDL_MouseWheelEvent* wheel_event = &event->wheel;    
            InputState.mouse_wheel_pos.fetch_add(wheel_event->y * (wheel_event->direction == SDL_MOUSEWHEEL_FLIPPED ? -1 : 1));
            if (mouse_camera_cursor_locked) {
                mouse_camera_wheel.fetch_add(wheel_event->y * (wheel_event->direction == SDL_MOUSEWHEEL_FLIPPED ? -1 : 1));
            }
        }
        queue_if_enabled(event);
        break;
    case SDL_EventType::SDL_CONTROLLERBUTTONDOWN:
        if (scanning_device != recomp::InputDevice::COUNT) {
            auto menuToggleBinding0 = recomp::get_input_binding(recomp::GameInput::TOGGLE_MENU, 0, recomp::InputDevice::Controller);
            auto menuToggleBinding1 = recomp::get_input_binding(recomp::GameInput::TOGGLE_MENU, 1, recomp::InputDevice::Controller);
            // note - magic number: 0 is InputType::None
            if ((menuToggleBinding0.input_type != 0 && event->cbutton.button == menuToggleBinding0.input_id) ||
                (menuToggleBinding1.input_type != 0 && event->cbutton.button == menuToggleBinding1.input_id)) {
                recomp::cancel_scanning_input();
            } else if (scanning_device == recomp::InputDevice::Controller) {
                SDL_ControllerButtonEvent* button_event = &event->cbutton;
                auto scanned_input_index = recomp::get_scanned_input_index();
                if ((scanned_input_index == static_cast<int>(recomp::GameInput::TOGGLE_MENU) ||
                     scanned_input_index == static_cast<int>(recomp::GameInput::ACCEPT_MENU) ||
                     scanned_input_index == static_cast<int>(recomp::GameInput::APPLY_MENU)) && (
                     button_event->button == SDL_GameControllerButton::SDL_CONTROLLER_BUTTON_DPAD_UP ||
                     button_event->button == SDL_GameControllerButton::SDL_CONTROLLER_BUTTON_DPAD_DOWN ||
                     button_event->button == SDL_GameControllerButton::SDL_CONTROLLER_BUTTON_DPAD_LEFT ||
                     button_event->button == SDL_GameControllerButton::SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) {
                    break;
                }

                set_scanned_input({(uint32_t)InputType::ControllerDigital, button_event->button});
            }
        } else {
            queue_if_enabled(event);
        }
        break;
    case SDL_EventType::SDL_CONTROLLERAXISMOTION:
        if (scanning_device == recomp::InputDevice::Controller) {
            auto scanned_input_index = recomp::get_scanned_input_index();
            if (scanned_input_index == static_cast<int>(recomp::GameInput::TOGGLE_MENU) ||
                scanned_input_index == static_cast<int>(recomp::GameInput::ACCEPT_MENU) ||
                scanned_input_index == static_cast<int>(recomp::GameInput::APPLY_MENU)) {
                break;
            }

            SDL_ControllerAxisEvent* axis_event = &event->caxis;
            float axis_value = axis_event->value * (1/32768.0f);
            if (axis_value > axis_threshold) {
                SDL_Event set_stick_return_event;
                set_stick_return_event.type = SDL_USEREVENT;
                set_stick_return_event.user.code = axis_event->axis;
                set_stick_return_event.user.data1 = nullptr;
                set_stick_return_event.user.data2 = nullptr;
                recompui::queue_event(set_stick_return_event);
                
                set_scanned_input({(uint32_t)InputType::ControllerAnalog, axis_event->axis + 1});
            }
            else if (axis_value < -axis_threshold) {
                SDL_Event set_stick_return_event;
                set_stick_return_event.type = SDL_USEREVENT;
                set_stick_return_event.user.code = axis_event->axis;
                set_stick_return_event.user.data1 = nullptr;
                set_stick_return_event.user.data2 = nullptr;
                recompui::queue_event(set_stick_return_event);

                set_scanned_input({(uint32_t)InputType::ControllerAnalog, -axis_event->axis - 1});
            }
        } else {
            queue_if_enabled(event);
        }
        break;
    case SDL_EventType::SDL_CONTROLLERSENSORUPDATE:
        if (event->csensor.sensor == SDL_SensorType::SDL_SENSOR_ACCEL) {
            // Convert acceleration to g's.
            float x = event->csensor.data[0] / SDL_STANDARD_GRAVITY;
            float y = event->csensor.data[1] / SDL_STANDARD_GRAVITY;
            float z = event->csensor.data[2] / SDL_STANDARD_GRAVITY;
            ControllerState& state = InputState.controller_states[event->csensor.which];
            state.latest_accelerometer[0] = x;
            state.latest_accelerometer[1] = y;
            state.latest_accelerometer[2] = z;
        }
        else if (event->csensor.sensor == SDL_SensorType::SDL_SENSOR_GYRO) {
            // constexpr float gyro_threshold = 0.05f;
            // Convert rotational velocity to degrees per second.
            constexpr float rad_to_deg = 180.0f / M_PI;
            float x = event->csensor.data[0] * rad_to_deg;
            float y = event->csensor.data[1] * rad_to_deg;
            float z = event->csensor.data[2] * rad_to_deg;
            ControllerState& state = InputState.controller_states[event->csensor.which];
            uint64_t cur_timestamp = event->csensor.timestamp;
            uint32_t delta_ms = cur_timestamp - state.prev_gyro_timestamp;
            state.motion.ProcessMotion(x, y, z, state.latest_accelerometer[0], state.latest_accelerometer[1], state.latest_accelerometer[2], delta_ms * 0.001f);
            state.prev_gyro_timestamp = cur_timestamp;

            float rot_x = 0.0f;
            float rot_y = 0.0f;
            state.motion.GetPlayerSpaceGyro(rot_x, rot_y);

            {
                std::lock_guard lock{ InputState.pending_input_mutex };
                InputState.pending_rotation_delta[0] += rot_x;
                InputState.pending_rotation_delta[1] += rot_y;
            }
        }
        break;
    case SDL_EventType::SDL_MOUSEMOTION:
        if (!recomp::game_input_disabled()) {
            SDL_MouseMotionEvent* motion_event = &event->motion;
            std::lock_guard lock{ InputState.pending_input_mutex };
            InputState.pending_mouse_delta[0] += motion_event->xrel;
            InputState.pending_mouse_delta[1] += motion_event->yrel;
            InputState.mouse_camera_delta[0] += motion_event->xrel;
            InputState.mouse_camera_delta[1] += motion_event->yrel;
        }
        queue_if_enabled(event);
        break;
    case SDL_EventType::SDL_DROPBEGIN:
        DropState.files_dropped.clear();
        break;
    case SDL_EventType::SDL_DROPFILE:
        DropState.files_dropped.emplace_back(std::filesystem::path(std::u8string_view((const char8_t *)(event->drop.file))));
        SDL_free(event->drop.file);
        break;
    case SDL_EventType::SDL_DROPCOMPLETE:
        recompui::drop_files(DropState.files_dropped);
        break;
    case SDL_EventType::SDL_CONTROLLERBUTTONUP:
        // Always queue button up events to avoid missing them during binding.
        recompui::queue_event(*event);
        break;
    default:
        queue_if_enabled(event);
        break;
    }
    return false;
}

// Whether one of the gameplay switches with a button of its own is on: the Classic layout has no button for them.
static bool action_enabled(zelda64::GameplayFeature feature) {
    const uint32_t needed = feature | zelda64::FeatureModernLayout;
    return (zelda64::get_gameplay_features() & needed) == needed;
}

static bool input_down(recomp::GameInput input, recomp::InputDevice device) {
    for (size_t i = 0; i < recomp::bindings_per_input; i++) {
        if (recomp::get_input_digital(recomp::get_input_binding(input, i, device))) {
            return true;
        }
    }
    return false;
}

// Sprint, Lock-On, Swap View and HD Textures have no N64 button: acted on here, on the press.
static void update_action_inputs() {
    using recomp::GameInput;
    using recomp::InputDevice;
    static std::array<std::array<bool, (size_t)InputDevice::COUNT>, (size_t)GameInput::COUNT> was_down{};
    auto pressed = [](GameInput input, InputDevice device) {
        bool down = input_down(input, device);
        bool was = std::exchange(was_down[(size_t)input][(size_t)device], down);
        return down && !was;
    };
    // Read before the check below, so a button still held when a menu closes is not taken for a new press.
    const bool sprint = pressed(GameInput::SPRINT, InputDevice::Controller);
    const bool pad_lock_on = pressed(GameInput::LOCK_ON, InputDevice::Controller);
    const bool key_lock_on = pressed(GameInput::LOCK_ON, InputDevice::Keyboard);
    const bool pad_swap = pressed(GameInput::SWAP_VIEW, InputDevice::Controller);
    const bool key_swap = pressed(GameInput::SWAP_VIEW, InputDevice::Keyboard);
    const bool pad_textures = pressed(GameInput::HD_TEXTURES, InputDevice::Controller);
    const bool key_textures = pressed(GameInput::HD_TEXTURES, InputDevice::Keyboard);
    // Turns the HD texture pack on/off live, to compare (same as the switch in the mods menu). In both layouts.
    if ((pad_textures || key_textures) && !recomp::game_input_disabled()) {
        const std::string pack = "mm64_hd_textures";
        const bool on = !recomp::mods::is_mod_enabled(pack);
        recomp::mods::enable_mod(pack, on);
        printf("[HD Textures] %s\n", on ? "on" : "off");
        fflush(stdout);
    }
    if (zelda64::get_button_layout() != zelda64::ButtonLayout::Modern || recomp::game_input_disabled() ||
        !ultramodern::is_game_started()) {
        return;
    }

    // Sprint and Lock-On clicked together on a controller (L3 + R3) swap the view as well. Only a real chord: a button
    // that has been held (or reads as held) for a while doesn't count, otherwise clicking L3 to sprint through a door
    // could swap the view.
    static std::chrono::steady_clock::time_point sprint_time, lock_on_time;
    constexpr auto chord_window = std::chrono::milliseconds(250);
    const auto now = std::chrono::steady_clock::now();
    if (sprint) {
        sprint_time = now;
    }
    if (pad_lock_on) {
        lock_on_time = now;
    }
    const bool chord = (sprint || pad_lock_on) && now - sprint_time < chord_window && now - lock_on_time < chord_window &&
        input_down(GameInput::SPRINT, InputDevice::Controller) && input_down(GameInput::LOCK_ON, InputDevice::Controller);
    if (chord) {
        sprint_time = lock_on_time = {};
        // The sprint half of the chord may have started a sprint already, cancel it.
        sprint_toggled = false;
    } else if (sprint) {
        // It stops when Mega Man stops (stick released, or the game reports he is no longer walking), and the button
        // has to be pressed again.
        sprint_toggled = true;
        sprint_idle_since = {};
    }
    if ((key_lock_on || (pad_lock_on && !chord)) && action_enabled(zelda64::FeatureAim)) {
        // Target focus (Souls-like lock-on camera), handled by the camera patch.
        focus_presses++;
    }
    if (chord || pad_swap || key_swap) {
        zelda64::toggle_mouse_camera_perspective();
    }
}

void recomp::handle_events() {
    SDL_Event cur_event;
    static bool started = false;
    static bool exited = false;
    while (SDL_PollEvent(&cur_event) && !exited) {
        exited = sdl_event_filter(nullptr, &cur_event);

        // Lock the cursor if all three conditions are true: the mouse camera is enabled, game input is not disabled, and the game has been started. 
        bool cursor_locked = (zelda64::get_mouse_camera_mode() != zelda64::MouseCameraMode::Off) && !recomp::game_input_disabled() && ultramodern::is_game_started();
        mouse_camera_cursor_locked = cursor_locked;

        // Hide the cursor based on its enable state, but override visibility to false if the cursor is locked.
        bool cursor_visible = cursor_enabled;
        if (cursor_locked) {
            cursor_visible = false;
        }

        SDL_ShowCursor(cursor_visible ? SDL_ENABLE : SDL_DISABLE);
        SDL_SetRelativeMouseMode(cursor_locked ? SDL_TRUE : SDL_FALSE);
    }
    update_action_inputs();

    if (!started && ultramodern::is_game_started()) {
        started = true;
        recompui::process_game_started();
    }
}

constexpr SDL_GameControllerButton SDL_CONTROLLER_BUTTON_SOUTH = SDL_CONTROLLER_BUTTON_A;
constexpr SDL_GameControllerButton SDL_CONTROLLER_BUTTON_EAST = SDL_CONTROLLER_BUTTON_B;
constexpr SDL_GameControllerButton SDL_CONTROLLER_BUTTON_WEST = SDL_CONTROLLER_BUTTON_X;
constexpr SDL_GameControllerButton SDL_CONTROLLER_BUTTON_NORTH = SDL_CONTROLLER_BUTTON_Y;

const recomp::DefaultN64Mappings recomp::default_n64_keyboard_mappings = {
    // Space: jump
    .a = {
        {.input_type = (uint32_t)InputType::Keyboard, .input_id = SDL_SCANCODE_SPACE}
    },
    // Left click: buster (Backspace: also back in menus)
    .b = {
        {.input_type = (uint32_t)InputType::Mouse, .input_id = SDL_BUTTON_LEFT},
        {.input_type = (uint32_t)InputType::Keyboard, .input_id = SDL_SCANCODE_BACKSPACE}
    },
    .l = {
    },
    .r = {
    },
    // Q: side hop (modern_pad); back in menus
    .z = {
        {.input_type = (uint32_t)InputType::Keyboard, .input_id = SDL_SCANCODE_Q}
    },
    // Enter / I: pause and inventory
    .start = {
        {.input_type = (uint32_t)InputType::Keyboard, .input_id = SDL_SCANCODE_RETURN},
        {.input_type = (uint32_t)InputType::Keyboard, .input_id = SDL_SCANCODE_I}
    },
    // Middle click / R: special weapon; next page in menus
    .c_left = {
        {.input_type = (uint32_t)InputType::Mouse, .input_id = SDL_BUTTON_MIDDLE},
        {.input_type = (uint32_t)InputType::Keyboard, .input_id = SDL_SCANCODE_R}
    },
    .c_right = {
    },
    // M / Tab: map
    .c_up = {
        {.input_type = (uint32_t)InputType::Keyboard, .input_id = SDL_SCANCODE_M},
        {.input_type = (uint32_t)InputType::Keyboard, .input_id = SDL_SCANCODE_TAB}
    },
    // E: interact; Ctrl: the same button, which walks slowly when there is nothing to interact with
    .c_down = {
        {.input_type = (uint32_t)InputType::Keyboard, .input_id = SDL_SCANCODE_E},
        {.input_type = (uint32_t)InputType::Keyboard, .input_id = SDL_SCANCODE_LCTRL}
    },
    // Arrows: the game's d-pad (menus, Yes/No)
    .dpad_left = {
        {.input_type = (uint32_t)InputType::Keyboard, .input_id = SDL_SCANCODE_LEFT}
    },
    .dpad_right = {
        {.input_type = (uint32_t)InputType::Keyboard, .input_id = SDL_SCANCODE_RIGHT}
    },
    .dpad_up = {
        {.input_type = (uint32_t)InputType::Keyboard, .input_id = SDL_SCANCODE_UP}
    },
    .dpad_down = {
        {.input_type = (uint32_t)InputType::Keyboard, .input_id = SDL_SCANCODE_DOWN}
    },
    .analog_left = {
        {.input_type = (uint32_t)InputType::Keyboard, .input_id = SDL_SCANCODE_A}
    },
    .analog_right = {
        {.input_type = (uint32_t)InputType::Keyboard, .input_id = SDL_SCANCODE_D}
    },
    .analog_up = {
        {.input_type = (uint32_t)InputType::Keyboard, .input_id = SDL_SCANCODE_W}
    },
    .analog_down = {
        {.input_type = (uint32_t)InputType::Keyboard, .input_id = SDL_SCANCODE_S}
    },
    .toggle_menu = {
        {.input_type = (uint32_t)InputType::Keyboard, .input_id = SDL_SCANCODE_ESCAPE}
    },
    .accept_menu = {
        {.input_type = (uint32_t)InputType::Keyboard, .input_id = SDL_SCANCODE_RETURN}
    },
    .apply_menu = {
        {.input_type = (uint32_t)InputType::Keyboard, .input_id = SDL_SCANCODE_F}
    },
    .camera_distance = {
        {.input_type = (uint32_t)InputType::Keyboard, .input_id = SDL_SCANCODE_V}
    },
    // Held, unlike on a controller
    .sprint = {
        {.input_type = (uint32_t)InputType::Keyboard, .input_id = SDL_SCANCODE_LSHIFT}
    },
    .aim = {
        {.input_type = (uint32_t)InputType::Mouse, .input_id = SDL_BUTTON_RIGHT}
    },
    .lock_on = {
        {.input_type = (uint32_t)InputType::Keyboard, .input_id = SDL_SCANCODE_F}
    },
    .swap_view = {
        {.input_type = (uint32_t)InputType::Keyboard, .input_id = SDL_SCANCODE_C}
    },
    .hd_textures = {
        {.input_type = (uint32_t)InputType::Keyboard, .input_id = SDL_SCANCODE_F8}
    }
};

// DualSense layout (Circle confirms / Cross goes back in menus: modern_pad in patches/mouse_camera.c). The right stick
// (camera) is read directly in consume_mouse_camera_deltas, so it is not bound here.
const recomp::DefaultN64Mappings recomp::default_n64_controller_mappings = {
    // Cross: jump
    .a = {
        {.input_type = (uint32_t)InputType::ControllerDigital, .input_id = SDL_CONTROLLER_BUTTON_SOUTH},
    },
    // R2: buster
    .b = {
        {.input_type = (uint32_t)InputType::ControllerAnalog, .input_id = SDL_CONTROLLER_AXIS_TRIGGERRIGHT + 1},
    },
    // L1: strafe while held (patches/mouse_camera.c modern_pad turns the stick into L/R); previous page in menus
    .l = {
        {.input_type = (uint32_t)InputType::ControllerDigital, .input_id = SDL_CONTROLLER_BUTTON_LEFTSHOULDER},
    },
    // Strafe right comes from L1 + stick, next page from R1 (C-Left in menus), see modern_pad
    .r = {
    },
    // Square: side hop (modern_pad)
    .z = {
        {.input_type = (uint32_t)InputType::ControllerDigital, .input_id = SDL_CONTROLLER_BUTTON_WEST},
    },
    // Options: pause
    .start = {
        {.input_type = (uint32_t)InputType::ControllerDigital, .input_id = SDL_CONTROLLER_BUTTON_START},
    },
    // R1: special weapon
    .c_left = {
        {.input_type = (uint32_t)InputType::ControllerDigital, .input_id = SDL_CONTROLLER_BUTTON_RIGHTSHOULDER},
    },
    // The game's own lock-on/look stops Mega Man and blocks jumping; Lock-On below replaces it
    .c_right = {
    },
    // Triangle: select
    .c_up = {
        {.input_type = (uint32_t)InputType::ControllerDigital, .input_id = SDL_CONTROLLER_BUTTON_NORTH},
    },
    // Circle: action
    .c_down = {
        {.input_type = (uint32_t)InputType::ControllerDigital, .input_id = SDL_CONTROLLER_BUTTON_EAST},
    },
    .dpad_left = {
        {.input_type = (uint32_t)InputType::ControllerDigital, .input_id = SDL_CONTROLLER_BUTTON_DPAD_LEFT},
    },
    .dpad_right = {
        {.input_type = (uint32_t)InputType::ControllerDigital, .input_id = SDL_CONTROLLER_BUTTON_DPAD_RIGHT},
    },
    .dpad_up = {
        {.input_type = (uint32_t)InputType::ControllerDigital, .input_id = SDL_CONTROLLER_BUTTON_DPAD_UP},
    },
    .dpad_down = {
        {.input_type = (uint32_t)InputType::ControllerDigital, .input_id = SDL_CONTROLLER_BUTTON_DPAD_DOWN},
    },
    .analog_left = {
        {.input_type = (uint32_t)InputType::ControllerAnalog, .input_id = -(SDL_CONTROLLER_AXIS_LEFTX + 1)},
    },
    .analog_right = {
        {.input_type = (uint32_t)InputType::ControllerAnalog, .input_id = SDL_CONTROLLER_AXIS_LEFTX + 1},
    },
    .analog_up = {
        {.input_type = (uint32_t)InputType::ControllerAnalog, .input_id = -(SDL_CONTROLLER_AXIS_LEFTY + 1)},
    },
    .analog_down = {
        {.input_type = (uint32_t)InputType::ControllerAnalog, .input_id = SDL_CONTROLLER_AXIS_LEFTY + 1},
    },
    // Touchpad click: Create is used for the camera distance below.
    .toggle_menu = {
        {.input_type = (uint32_t)InputType::ControllerDigital, .input_id = SDL_CONTROLLER_BUTTON_TOUCHPAD},
    },
    .accept_menu = {
        {.input_type = (uint32_t)InputType::ControllerDigital, .input_id = SDL_CONTROLLER_BUTTON_SOUTH},
    },
    .apply_menu = {
        {.input_type = (uint32_t)InputType::ControllerDigital, .input_id = SDL_CONTROLLER_BUTTON_WEST},
        {.input_type = (uint32_t)InputType::ControllerDigital, .input_id = SDL_CONTROLLER_BUTTON_START}
    },
    // Create (Share): cycle the third person camera distance.
    .camera_distance = {
        {.input_type = (uint32_t)InputType::ControllerDigital, .input_id = SDL_CONTROLLER_BUTTON_BACK},
    },
    // L3, pressed once
    .sprint = {
        {.input_type = (uint32_t)InputType::ControllerDigital, .input_id = SDL_CONTROLLER_BUTTON_LEFTSTICK},
    },
    // L2
    .aim = {
        {.input_type = (uint32_t)InputType::ControllerAnalog, .input_id = SDL_CONTROLLER_AXIS_TRIGGERLEFT + 1},
    },
    // R3
    .lock_on = {
        {.input_type = (uint32_t)InputType::ControllerDigital, .input_id = SDL_CONTROLLER_BUTTON_RIGHTSTICK},
    },
    // Sprint and Lock-On together (L3 + R3) do it, see update_action_inputs.
    .swap_view = {
    },
    .hd_textures = {
    }
};

static void update_sprint_idle();
static void update_camera_distance_input();

void recomp::poll_inputs() {
    InputState.keys = SDL_GetKeyboardState(&InputState.numkeys);
    InputState.keymod = SDL_GetModState();

    {
        std::lock_guard lock{ InputState.cur_controllers_mutex };
        InputState.cur_controllers.clear();

        for (const auto& [id, state] : InputState.controller_states) {
            (void)id; // Avoid unused variable warning.
            SDL_GameController* controller = state.controller;
            if (controller != nullptr) {
                InputState.cur_controllers.push_back(controller);
            }
        }
    }

    update_sprint_idle();
    update_camera_distance_input();
    sync_prompt_pack();

    // Read the deltas while resetting them to zero.
    {
        std::lock_guard lock{ InputState.pending_input_mutex };
        
        InputState.rotation_delta = InputState.pending_rotation_delta;
        InputState.pending_rotation_delta = { 0.0f, 0.0f };

        InputState.mouse_delta = InputState.pending_mouse_delta;
        InputState.pending_mouse_delta = { 0.0f, 0.0f };
    }
    
    // Quicksaving is disabled for now and will likely have more limited functionality
    // when restored, rather than allowing saving and loading at any point in time.
    #if 0
    if (InputState.keys) {
        static bool save_was_held = false;
        static bool load_was_held = false;
        bool save_is_held = InputState.keys[SDL_SCANCODE_F5] != 0;
        bool load_is_held = InputState.keys[SDL_SCANCODE_F7] != 0;
        if (save_is_held && !save_was_held) {
            zelda64::quicksave_save();
        }
        else if (load_is_held && !load_was_held) {
            zelda64::quicksave_load();
        }
        save_was_held = save_is_held;
    }
    #endif
}

void recomp::set_rumble(int controller_num, bool on) {
    if (controller_num == 0) {
        InputState.rumble_active = on;
    }
}

ultramodern::input::connected_device_info_t recomp::get_connected_device_info(int controller_num) {
    switch (controller_num) {
        case 0:
            return ultramodern::input::connected_device_info_t {
                .connected_device = ultramodern::input::Device::Controller,
                .connected_pak = ultramodern::input::Pak::RumblePak,
            };
    }

    return ultramodern::input::connected_device_info_t {
        .connected_device = ultramodern::input::Device::None,
        .connected_pak = ultramodern::input::Pak::None,
    };
}

static float smoothstep(float from, float to, float amount) {
    amount = (amount * amount) * (3.0f - 2.0f * amount);
    return std::lerp(from, to, amount);
}

// Update rumble to attempt to mimic the way n64 rumble ramps up and falls off
void recomp::update_rumble() {
    // Note: values are not accurate! just approximations based on feel
    if (InputState.rumble_active) {
        InputState.cur_rumble += 0.17f;
        if (InputState.cur_rumble > 1) InputState.cur_rumble = 1;
    } else {
        InputState.cur_rumble *= 0.92f;
        InputState.cur_rumble -= 0.01f;
        if (InputState.cur_rumble < 0) InputState.cur_rumble = 0;
    }
    float smooth_rumble = smoothstep(0, 1, InputState.cur_rumble);

    uint16_t rumble_strength = smooth_rumble * (recomp::get_rumble_strength() * 0xFFFF / 100);
    uint32_t duration = 1000000; // Dummy duration value that lasts long enough to matter as the game will reset rumble on its own.
    {
        std::lock_guard lock{ InputState.cur_controllers_mutex };
        for (const auto& controller : InputState.cur_controllers) {
            SDL_GameControllerRumble(controller, 0, rumble_strength, duration);
        }
    }
}

// By the name in recompcontrollerdb.txt, or the one SDL gives the Switch's N64 controller. Adapters that also take other
// consoles' controllers ("GC and N64", "PS/SS/N64") are mapped as one of those, so they are left out.
static bool is_n64_controller(SDL_GameController* controller) {
    const char* name = SDL_GameControllerName(controller);
    return name != nullptr && strstr(name, "N64") != nullptr && strstr(name, "/N64") == nullptr && strstr(name, "GC") == nullptr;
}

uint16_t recomp::get_n64_controller_buttons() {
    uint16_t held = 0;
    std::lock_guard lock{ InputState.cur_controllers_mutex };
    for (SDL_GameController* pad : InputState.cur_controllers) {
        if (!is_n64_controller(pad)) {
            continue;
        }
        auto button = [&](SDL_GameControllerButton id, uint16_t bit) {
            held |= SDL_GameControllerGetButton(pad, id) ? bit : 0;
        };
        auto axis = [&](SDL_GameControllerAxis id, float sign, uint16_t bit) {
            held |= SDL_GameControllerGetAxis(pad, id) * (sign / 32768.0f) >= axis_threshold ? bit : 0;
        };
        button(SDL_CONTROLLER_BUTTON_A, 0x8000);
        button(SDL_CONTROLLER_BUTTON_B, 0x4000);
        axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT, 1.0f, 0x2000); // Z
        button(SDL_CONTROLLER_BUTTON_START, 0x1000);
        button(SDL_CONTROLLER_BUTTON_DPAD_UP, 0x0800);
        button(SDL_CONTROLLER_BUTTON_DPAD_DOWN, 0x0400);
        button(SDL_CONTROLLER_BUTTON_DPAD_LEFT, 0x0200);
        button(SDL_CONTROLLER_BUTTON_DPAD_RIGHT, 0x0100);
        button(SDL_CONTROLLER_BUTTON_LEFTSHOULDER, 0x0020);
        button(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, 0x0010);
        // The database has the C buttons as a right stick, and R as the right trigger on some adapters. SDL's own
        // mapping of the Switch's controller has no right stick: there they are the buttons that controller sends.
        if (SDL_GameControllerHasAxis(pad, SDL_CONTROLLER_AXIS_RIGHTX)) {
            axis(SDL_CONTROLLER_AXIS_RIGHTY, -1.0f, 0x0008);
            axis(SDL_CONTROLLER_AXIS_RIGHTY, 1.0f, 0x0004);
            axis(SDL_CONTROLLER_AXIS_RIGHTX, -1.0f, 0x0002);
            axis(SDL_CONTROLLER_AXIS_RIGHTX, 1.0f, 0x0001);
            axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT, 1.0f, 0x0010);
        } else {
            button(SDL_CONTROLLER_BUTTON_Y, 0x0008);
            axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT, 1.0f, 0x0004);
            button(SDL_CONTROLLER_BUTTON_X, 0x0002);
            button(SDL_CONTROLLER_BUTTON_BACK, 0x0001);
        }
    }
    return held;
}

bool controller_button_state(int32_t input_id, bool skip_n64 = false) {
    if (input_id >= 0 && input_id < SDL_GameControllerButton::SDL_CONTROLLER_BUTTON_MAX) {
        SDL_GameControllerButton button = (SDL_GameControllerButton)input_id;
        bool ret = false;
        {
            std::lock_guard lock{ InputState.cur_controllers_mutex };
            for (const auto& controller : InputState.cur_controllers) {
                if (skip_n64 && is_n64_controller(controller)) {
                    continue;
                }
                ret |= SDL_GameControllerGetButton(controller, button);
            }
        }

        return ret;
    }
    return false;
}

bool mouse_button_state(int32_t input_id) {
    if (!mouse_camera_cursor_locked || input_id < SDL_BUTTON_LEFT || input_id > SDL_BUTTON_X2) {
        return false;
    }
    return (mouse_buttons_held.load() & SDL_BUTTON(input_id)) != 0;
}

bool recomp::keyboard_bindings_use_mouse() {
    for (size_t input = 0; input < (size_t)recomp::GameInput::TOGGLE_MENU; input++) {
        for (size_t binding = 0; binding < recomp::bindings_per_input; binding++) {
            if (recomp::get_input_binding((recomp::GameInput)input, binding, recomp::InputDevice::Keyboard).input_type == (uint32_t)InputType::Mouse) {
                return true;
            }
        }
    }
    return false;
}

// Strongest value of a controller axis across all connected controllers, in [-1, 1].
// shortcut: reads the camera stick directly instead of through a rebindable input, add GameInputs if users ask to remap it.
static float controller_axis(SDL_GameControllerAxis axis) {
    float ret = 0.0f;
    // In the Classic layout the C buttons of an N64 controller are the game's own, not a camera stick.
    const bool skip_n64 = zelda64::get_button_layout() == zelda64::ButtonLayout::Classic;
    std::lock_guard lock{ InputState.cur_controllers_mutex };
    for (const auto& controller : InputState.cur_controllers) {
        if (skip_n64 && is_n64_controller(controller)) {
            continue;
        }
        float cur_val = SDL_GameControllerGetAxis(controller, axis) * (1 / 32768.0f);
        if (fabsf(cur_val) > fabsf(ret)) {
            ret = cur_val;
        }
    }
    return std::clamp(ret, -1.0f, 1.0f);
}

// Called once per game frame from poll_inputs: stops sprinting once the movement stick has rested for a moment.
static void update_sprint_idle() {
    constexpr auto idle_timeout = std::chrono::milliseconds(150);
    if (!sprint_toggled) {
        return;
    }
    auto axis = [](recomp::GameInput positive, recomp::GameInput negative) {
        float ret = 0.0f;
        for (size_t i = 0; i < recomp::bindings_per_input; i++) {
            ret += recomp::get_input_analog(recomp::get_input_binding(positive, i, recomp::InputDevice::Controller)) -
                recomp::get_input_analog(recomp::get_input_binding(negative, i, recomp::InputDevice::Controller));
        }
        return ret;
    };
    float lx = axis(recomp::GameInput::X_AXIS_POS, recomp::GameInput::X_AXIS_NEG);
    float ly = axis(recomp::GameInput::Y_AXIS_POS, recomp::GameInput::Y_AXIS_NEG);
    auto now = std::chrono::steady_clock::now();
    if (lx * lx + ly * ly > 0.2f * 0.2f) {
        sprint_idle_since = {};
    } else if (sprint_idle_since == std::chrono::steady_clock::time_point{}) {
        sprint_idle_since = now;
    } else if (now - sprint_idle_since > idle_timeout) {
        sprint_toggled = false;
    }
}

// Camera Distance input: counted on its rising edge once per game frame, consumed by the camera patch.
static std::atomic_int camera_distance_presses = 0;
static bool camera_distance_was_down = false;

static void update_camera_distance_input() {
    bool down = input_down(recomp::GameInput::CAMERA_DISTANCE, recomp::InputDevice::Controller) ||
        input_down(recomp::GameInput::CAMERA_DISTANCE, recomp::InputDevice::Keyboard);
    if (down && !camera_distance_was_down && !recomp::game_input_disabled()) {
        camera_distance_presses++;
    }
    camera_distance_was_down = down;
}

int recomp::consume_camera_distance_presses() {
    return camera_distance_presses.exchange(0);
}

void recomp::stop_sprint() {
    sprint_toggled = false;
}

bool recomp::get_sprint_held() {
    return (sprint_toggled || input_down(recomp::GameInput::SPRINT, recomp::InputDevice::Keyboard)) &&
        action_enabled(zelda64::FeatureSprint) && !recomp::game_input_disabled();
}

bool recomp::get_mouse_camera_aim_held() {
    zelda64::MouseCameraMode mode = zelda64::get_mouse_camera_mode();
    if (mode == zelda64::MouseCameraMode::Off || !action_enabled(zelda64::FeatureAim) || recomp::game_input_disabled()) {
        return false;
    }
    // Over the shoulder in third person, zoomed in first person.
    return input_down(recomp::GameInput::AIM, recomp::InputDevice::Controller) ||
        input_down(recomp::GameInput::AIM, recomp::InputDevice::Keyboard);
}

bool recomp::get_mouse_camera_special_tap() {
    auto tap_time = right_tap_time.load();
    return zelda64::get_mouse_camera_mode() == zelda64::MouseCameraMode::ThirdPerson &&
        tap_time != std::chrono::steady_clock::time_point{} && std::chrono::steady_clock::now() - tap_time < right_tap_pulse;
}

int recomp::consume_mouse_camera_wheel() {
    return mouse_camera_wheel.exchange(0);
}

bool recomp::get_mouse_button_held(int button) {
    return mouse_button_state(button);
}

static std::atomic_bool right_analog_suppressed = false;

float controller_axis_state(int32_t input_id, bool allow_suppression, bool skip_n64 = false) {
    if (abs(input_id) - 1 < SDL_GameControllerAxis::SDL_CONTROLLER_AXIS_MAX) {
        SDL_GameControllerAxis axis = (SDL_GameControllerAxis)(abs(input_id) - 1);
        bool negative_range = input_id < 0;
        float ret = 0.0f;

        {
            std::lock_guard lock{ InputState.cur_controllers_mutex };
            for (const auto& controller : InputState.cur_controllers) {
                if (skip_n64 && is_n64_controller(controller)) {
                    continue;
                }
                float cur_val = SDL_GameControllerGetAxis(controller, axis) * (1/32768.0f);
                if (negative_range) {
                    cur_val = -cur_val;
                }

                // Check if this input is a right analog axis and suppress it accordingly.
                if (allow_suppression && right_analog_suppressed.load() &&
                    (axis == SDL_GameControllerAxis::SDL_CONTROLLER_AXIS_RIGHTX || axis == SDL_GameControllerAxis::SDL_CONTROLLER_AXIS_RIGHTY)) {
                    cur_val = 0;
                }
                ret += std::clamp(cur_val, 0.0f, 1.0f);
            }
        }

        return std::clamp(ret, 0.0f, 1.0f);
    }
    return false;
}

float recomp::get_input_analog(const recomp::InputField& field) {
    switch ((InputType)field.input_type) {
    case InputType::Keyboard:
        if (InputState.keys && field.input_id >= 0 && field.input_id < InputState.numkeys) {
            if (should_override_keystate(static_cast<SDL_Scancode>(field.input_id), InputState.keymod)) {
                return 0.0f;
            }
            return InputState.keys[field.input_id] ? 1.0f : 0.0f;
        }
        return 0.0f;
    case InputType::ControllerDigital:
        return controller_button_state(field.input_id) ? 1.0f : 0.0f;
    case InputType::ControllerAnalog:
        return controller_axis_state(field.input_id, true);
    case InputType::Mouse:
        return mouse_button_state(field.input_id) ? 1.0f : 0.0f;
    case InputType::None:
        return false;
    }
}

float recomp::get_input_analog(const std::span<const recomp::InputField> fields) {
    float ret = 0.0f;
    for (const auto& field : fields) {
        ret += get_input_analog(field);
    }
    return std::clamp(ret, 0.0f, 1.0f);
}

bool recomp::get_input_digital(const recomp::InputField& field) {
    switch ((InputType)field.input_type) {
    case InputType::Keyboard:
        if (InputState.keys && field.input_id >= 0 && field.input_id < InputState.numkeys) {
            if (should_override_keystate(static_cast<SDL_Scancode>(field.input_id), InputState.keymod)) {
                return false;
            }
            return InputState.keys[field.input_id] != 0;
        }
        return false;
    case InputType::ControllerDigital:
        return controller_button_state(field.input_id);
    case InputType::ControllerAnalog:
        // TODO adjustable threshold
        return controller_axis_state(field.input_id, true) >= axis_threshold;
    case InputType::Mouse:
        return mouse_button_state(field.input_id);
    case InputType::None:
        return false;
    }
}

bool recomp::get_input_digital(const std::span<const recomp::InputField> fields) {
    bool ret = 0;
    for (const auto& field : fields) {
        ret |= get_input_digital(field);
    }
    return ret;
}

bool recomp::get_classic_pad_input(const recomp::InputField& field) {
    if ((InputType)field.input_type == InputType::ControllerAnalog) {
        return controller_axis_state(field.input_id, true, true) >= axis_threshold;
    }
    return controller_button_state(field.input_id, true);
}

void recomp::get_gyro_deltas(float* x, float* y) {
    std::array<float, 2> cur_rotation_delta = InputState.rotation_delta;
    float sensitivity = (float)recomp::get_gyro_sensitivity() / 100.0f;
    *x = cur_rotation_delta[0] * sensitivity;
    *y = cur_rotation_delta[1] * sensitivity;
}

// Squared, so slow speeds have most of the slider. 50% turns the camera as much as 15% did up to v0.3 (config.cpp converts it).
static float mouse_speed() {
    const float sensitivity = (float)recomp::get_mouse_sensitivity() / 100.0f;
    return sensitivity * sensitivity * 0.6f;
}

void recomp::get_mouse_deltas(float* x, float* y) {
    std::array<float, 2> cur_mouse_delta = InputState.mouse_delta;
    float sensitivity = mouse_speed();
    *x = cur_mouse_delta[0] * sensitivity;
    *y = cur_mouse_delta[1] * sensitivity;
}

void recomp::consume_mouse_camera_deltas(float* x, float* y) {
    // Motion that piled up while the game wasn't reading it (cutscenes, loading) would snap the camera, so drop it.
    constexpr auto stale_threshold = std::chrono::milliseconds(200);

    std::array<float, 2> cur_delta;
    std::chrono::steady_clock::time_point prev_consume;
    bool stale;
    {
        std::lock_guard lock{ InputState.pending_input_mutex };
        auto now = std::chrono::steady_clock::now();
        prev_consume = InputState.mouse_camera_last_consume;
        stale = now - prev_consume > stale_threshold;
        cur_delta = stale ? std::array<float, 2>{ 0.0f, 0.0f } : InputState.mouse_camera_delta;
        InputState.mouse_camera_delta = { 0.0f, 0.0f };
        InputState.mouse_camera_last_consume = now;
    }

    float sensitivity = mouse_speed();
    *x = cur_delta[0] * sensitivity;
    *y = cur_delta[1] * sensitivity;

    // Right stick, in the same units as mouse counts. The patch turns one count into 12 (yaw) or 8 (pitch) angle
    // units out of 4096, so 170 counts per second at full tilt (sensitivity 50) is about 180 degrees per second of yaw.
    const float stick_counts_per_second = 170.0f * (float)recomp::get_stick_sensitivity() / 50.0f;
    constexpr float stick_deadzone = 0.12f;
    if (stale || recomp::game_input_disabled()) {
        return;
    }
    float dt = std::chrono::duration<float>(std::chrono::steady_clock::now() - prev_consume).count();
    float sx = controller_axis(SDL_CONTROLLER_AXIS_RIGHTX);
    float sy = controller_axis(SDL_CONTROLLER_AXIS_RIGHTY);
    float mag = sqrtf(sx * sx + sy * sy);
    // Turn acceleration as in modern shooters: holding the stick at the edge ramps yaw up to 1.7x after a short delay,
    // so precise aim keeps the slow curve but big turns don't take forever.
    constexpr float ramp_start = 0.9f, ramp_delay = 0.15f, ramp_time = 0.35f, ramp_max = 0.7f;
    static float edge_time = 0.0f;
    if (mag > stick_deadzone) {
        // Radial deadzone, then a squared curve for fine aim near the center and fast turns at full tilt.
        float scaled = std::min((mag - stick_deadzone) / (1.0f - stick_deadzone), 1.0f);
        float gain = scaled * scaled / mag;
        edge_time = scaled > ramp_start ? edge_time + dt : 0.0f;
        float ramp = 1.0f + ramp_max * std::clamp((edge_time - ramp_delay) / ramp_time, 0.0f, 1.0f);
        *x += sx * gain * ramp * stick_counts_per_second * dt;
        *y += sy * gain * stick_counts_per_second * dt;
    } else {
        edge_time = 0.0f;
    }
}

void recomp::apply_joystick_deadzone(float x_in, float y_in, float* x_out, float* y_out) {
    float joystick_deadzone = (float)recomp::get_joystick_deadzone() / 100.0f;

    if(fabsf(x_in) < joystick_deadzone) {
        x_in = 0.0f;
    }
    else {
        if(x_in > 0.0f) {
            x_in -= joystick_deadzone;
        } 
        else {
            x_in += joystick_deadzone;
        }

        x_in /= (1.0f - joystick_deadzone);
    }

    if(fabsf(y_in) < joystick_deadzone) {
        y_in = 0.0f;
    }
    else {
        if(y_in > 0.0f) {
            y_in -= joystick_deadzone;
        } 
        else {
            y_in += joystick_deadzone;
        }

        y_in /= (1.0f - joystick_deadzone);
    }

    *x_out = x_in;
    *y_out = y_in;
}

void recomp::get_right_analog(float* x, float* y) {
    float x_val =
        controller_axis_state((SDL_GameControllerAxis::SDL_CONTROLLER_AXIS_RIGHTX + 1), false) -
        controller_axis_state(-(SDL_GameControllerAxis::SDL_CONTROLLER_AXIS_RIGHTX + 1), false);
    float y_val =
        controller_axis_state((SDL_GameControllerAxis::SDL_CONTROLLER_AXIS_RIGHTY + 1), false) -
        controller_axis_state(-(SDL_GameControllerAxis::SDL_CONTROLLER_AXIS_RIGHTY + 1), false);
    recomp::apply_joystick_deadzone(x_val, y_val, x, y);
}

void recomp::set_right_analog_suppressed(bool suppressed) {
    right_analog_suppressed.store(suppressed);
}

bool recomp::game_input_disabled() {
    // Disable input if any menu that blocks input is open.
    return recompui::is_context_capturing_input();
}

bool recomp::all_input_disabled() {
    // Disable all input if an input is being polled.
    return scanning_device != recomp::InputDevice::COUNT;
}

// shortcut: one style for all pads and no Nintendo glyphs, split per controller if mixed setups need it.
static bool sony_prompts() {
    // Controller glyphs: Sony ones when the last pad used was a PlayStation pad (or, before any input, one is connected).
    recomp::PromptStyle style = recomp::get_prompt_style();
    return style == recomp::PromptStyle::PlayStation ||
        (style == recomp::PromptStyle::Keyboard && sony_controller_connected.load());
}

std::string controller_button_to_string(SDL_GameControllerButton button) {
    if (sony_prompts()) {
        switch (button) {
        case SDL_GameControllerButton::SDL_CONTROLLER_BUTTON_A:
            return PF_SONY_A; // Cross
        case SDL_GameControllerButton::SDL_CONTROLLER_BUTTON_B:
            return PF_SONY_B; // Circle
        case SDL_GameControllerButton::SDL_CONTROLLER_BUTTON_X:
            return PF_SONY_X; // Square
        case SDL_GameControllerButton::SDL_CONTROLLER_BUTTON_Y:
            return PF_SONY_Y; // Triangle
        case SDL_GameControllerButton::SDL_CONTROLLER_BUTTON_BACK:
            return PF_SONY_DUALSENSE_SHARE;
        case SDL_GameControllerButton::SDL_CONTROLLER_BUTTON_START:
            return PF_SONY_DUALSENSE_OPTIONS;
        case SDL_GameControllerButton::SDL_CONTROLLER_BUTTON_LEFTSHOULDER:
            return PF_SONY_LEFT_SHOULDER;
        case SDL_GameControllerButton::SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:
            return PF_SONY_RIGHT_SHOULDER;
        case SDL_GameControllerButton::SDL_CONTROLLER_BUTTON_TOUCHPAD:
            return PF_SONY_DUALSENSE_TOUCHPAD;
        default:
            break; // Sticks, d-pad and home share glyphs with other pads.
        }
    }
    switch (button) {
    case SDL_GameControllerButton::SDL_CONTROLLER_BUTTON_A:
        return PF_GAMEPAD_A;
    case SDL_GameControllerButton::SDL_CONTROLLER_BUTTON_B:
        return PF_GAMEPAD_B;
    case SDL_GameControllerButton::SDL_CONTROLLER_BUTTON_X:
        return PF_GAMEPAD_X;
    case SDL_GameControllerButton::SDL_CONTROLLER_BUTTON_Y:
        return PF_GAMEPAD_Y;
    case SDL_GameControllerButton::SDL_CONTROLLER_BUTTON_BACK:
        return PF_XBOX_VIEW;
    case SDL_GameControllerButton::SDL_CONTROLLER_BUTTON_GUIDE:
        return PF_GAMEPAD_HOME;
    case SDL_GameControllerButton::SDL_CONTROLLER_BUTTON_START:
        return PF_XBOX_MENU;
    case SDL_GameControllerButton::SDL_CONTROLLER_BUTTON_LEFTSTICK:
        return PF_ANALOG_L_CLICK;
    case SDL_GameControllerButton::SDL_CONTROLLER_BUTTON_RIGHTSTICK:
        return PF_ANALOG_R_CLICK;
    case SDL_GameControllerButton::SDL_CONTROLLER_BUTTON_LEFTSHOULDER:
        return PF_XBOX_LEFT_SHOULDER;
    case SDL_GameControllerButton::SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:
        return PF_XBOX_RIGHT_SHOULDER;
    case SDL_GameControllerButton::SDL_CONTROLLER_BUTTON_DPAD_UP:
        return PF_DPAD_UP;
    case SDL_GameControllerButton::SDL_CONTROLLER_BUTTON_DPAD_DOWN:
        return PF_DPAD_DOWN;
    case SDL_GameControllerButton::SDL_CONTROLLER_BUTTON_DPAD_LEFT:
        return PF_DPAD_LEFT;
    case SDL_GameControllerButton::SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
        return PF_DPAD_RIGHT;
    // case SDL_GameControllerButton::SDL_CONTROLLER_BUTTON_MISC1:
    //     return "";
    // case SDL_GameControllerButton::SDL_CONTROLLER_BUTTON_PADDLE1:
    //     return "";
    // case SDL_GameControllerButton::SDL_CONTROLLER_BUTTON_PADDLE2:
    //     return "";
    // case SDL_GameControllerButton::SDL_CONTROLLER_BUTTON_PADDLE3:
    //     return "";
    // case SDL_GameControllerButton::SDL_CONTROLLER_BUTTON_PADDLE4:
    //     return "";
    case SDL_GameControllerButton::SDL_CONTROLLER_BUTTON_TOUCHPAD:
        return PF_SONY_TOUCHPAD;
    default:
        return "Button " + std::to_string(button);
    }
}

std::unordered_map<SDL_Scancode, std::string> scancode_codepoints {
    {SDL_SCANCODE_LEFT, PF_KEYBOARD_LEFT},
    // NOTE: UP and RIGHT are swapped with promptfont.
    {SDL_SCANCODE_UP, PF_KEYBOARD_RIGHT},
    {SDL_SCANCODE_RIGHT, PF_KEYBOARD_UP},
    {SDL_SCANCODE_DOWN, PF_KEYBOARD_DOWN},
    {SDL_SCANCODE_A, PF_KEYBOARD_A},
    {SDL_SCANCODE_B, PF_KEYBOARD_B},
    {SDL_SCANCODE_C, PF_KEYBOARD_C},
    {SDL_SCANCODE_D, PF_KEYBOARD_D},
    {SDL_SCANCODE_E, PF_KEYBOARD_E},
    {SDL_SCANCODE_F, PF_KEYBOARD_F},
    {SDL_SCANCODE_G, PF_KEYBOARD_G},
    {SDL_SCANCODE_H, PF_KEYBOARD_H},
    {SDL_SCANCODE_I, PF_KEYBOARD_I},
    {SDL_SCANCODE_J, PF_KEYBOARD_J},
    {SDL_SCANCODE_K, PF_KEYBOARD_K},
    {SDL_SCANCODE_L, PF_KEYBOARD_L},
    {SDL_SCANCODE_M, PF_KEYBOARD_M},
    {SDL_SCANCODE_N, PF_KEYBOARD_N},
    {SDL_SCANCODE_O, PF_KEYBOARD_O},
    {SDL_SCANCODE_P, PF_KEYBOARD_P},
    {SDL_SCANCODE_Q, PF_KEYBOARD_Q},
    {SDL_SCANCODE_R, PF_KEYBOARD_R},
    {SDL_SCANCODE_S, PF_KEYBOARD_S},
    {SDL_SCANCODE_T, PF_KEYBOARD_T},
    {SDL_SCANCODE_U, PF_KEYBOARD_U},
    {SDL_SCANCODE_V, PF_KEYBOARD_V},
    {SDL_SCANCODE_W, PF_KEYBOARD_W},
    {SDL_SCANCODE_X, PF_KEYBOARD_X},
    {SDL_SCANCODE_Y, PF_KEYBOARD_Y},
    {SDL_SCANCODE_Z, PF_KEYBOARD_Z},
    {SDL_SCANCODE_0, PF_KEYBOARD_0},
    {SDL_SCANCODE_1, PF_KEYBOARD_1},
    {SDL_SCANCODE_2, PF_KEYBOARD_2},
    {SDL_SCANCODE_3, PF_KEYBOARD_3},
    {SDL_SCANCODE_4, PF_KEYBOARD_4},
    {SDL_SCANCODE_5, PF_KEYBOARD_5},
    {SDL_SCANCODE_6, PF_KEYBOARD_6},
    {SDL_SCANCODE_7, PF_KEYBOARD_7},
    {SDL_SCANCODE_8, PF_KEYBOARD_8},
    {SDL_SCANCODE_9, PF_KEYBOARD_9},
    {SDL_SCANCODE_ESCAPE, PF_KEYBOARD_ESCAPE},
    {SDL_SCANCODE_F1, PF_KEYBOARD_F1},
    {SDL_SCANCODE_F2, PF_KEYBOARD_F2},
    {SDL_SCANCODE_F3, PF_KEYBOARD_F3},
    {SDL_SCANCODE_F4, PF_KEYBOARD_F4},
    {SDL_SCANCODE_F5, PF_KEYBOARD_F5},
    {SDL_SCANCODE_F6, PF_KEYBOARD_F6},
    {SDL_SCANCODE_F7, PF_KEYBOARD_F7},
    {SDL_SCANCODE_F8, PF_KEYBOARD_F8},
    {SDL_SCANCODE_F9, PF_KEYBOARD_F9},
    {SDL_SCANCODE_F10, PF_KEYBOARD_F10},
    {SDL_SCANCODE_F11, PF_KEYBOARD_F11},
    {SDL_SCANCODE_F12, PF_KEYBOARD_F12},
    {SDL_SCANCODE_PRINTSCREEN, PF_KEYBOARD_PRINT_SCREEN},
    {SDL_SCANCODE_SCROLLLOCK, PF_KEYBOARD_SCROLL_LOCK},
    {SDL_SCANCODE_PAUSE, PF_KEYBOARD_PAUSE},
    {SDL_SCANCODE_INSERT, PF_KEYBOARD_INSERT},
    {SDL_SCANCODE_HOME, PF_KEYBOARD_HOME},
    {SDL_SCANCODE_PAGEUP, PF_KEYBOARD_PAGE_UP},
    {SDL_SCANCODE_DELETE, PF_KEYBOARD_DELETE},
    {SDL_SCANCODE_END, PF_KEYBOARD_END},
    {SDL_SCANCODE_PAGEDOWN, PF_KEYBOARD_PAGE_DOWN},
    {SDL_SCANCODE_SPACE, PF_KEYBOARD_SPACE},
    {SDL_SCANCODE_BACKSPACE, PF_KEYBOARD_BACKSPACE},
    {SDL_SCANCODE_TAB, PF_KEYBOARD_TAB},
    {SDL_SCANCODE_RETURN, PF_KEYBOARD_ENTER},
    {SDL_SCANCODE_CAPSLOCK, PF_KEYBOARD_CAPS},
    {SDL_SCANCODE_NUMLOCKCLEAR, PF_KEYBOARD_NUM_LOCK},
    {SDL_SCANCODE_LSHIFT, "L" PF_KEYBOARD_SHIFT},
    {SDL_SCANCODE_RSHIFT, "R" PF_KEYBOARD_SHIFT},
};

std::string keyboard_input_to_string(SDL_Scancode key) {
    if (scancode_codepoints.find(key) != scancode_codepoints.end()) {
        return scancode_codepoints[key];
    }
    return std::to_string(key);
}

std::string controller_axis_to_string(int axis) {
    bool positive = axis > 0;
    SDL_GameControllerAxis actual_axis = SDL_GameControllerAxis(abs(axis) - 1);
    switch (actual_axis) {
    case SDL_GameControllerAxis::SDL_CONTROLLER_AXIS_LEFTX:
        return positive ? "\u21C0" : "\u21BC";
    case SDL_GameControllerAxis::SDL_CONTROLLER_AXIS_LEFTY:
        return positive ? "\u21C2" : "\u21BE";
    case SDL_GameControllerAxis::SDL_CONTROLLER_AXIS_RIGHTX:
        return positive ? "\u21C1" : "\u21BD";
    case SDL_GameControllerAxis::SDL_CONTROLLER_AXIS_RIGHTY:
        return positive ? "\u21C3" : "\u21BF";
    case SDL_GameControllerAxis::SDL_CONTROLLER_AXIS_TRIGGERLEFT:
        if (sony_prompts()) {
            return PF_SONY_LEFT_TRIGGER;
        }
        return positive ? "\u2196" : "\u21DC";
    case SDL_GameControllerAxis::SDL_CONTROLLER_AXIS_TRIGGERRIGHT:
        if (sony_prompts()) {
            return PF_SONY_RIGHT_TRIGGER;
        }
        return positive ? "\u2197" : "\u21DD";
    default:
        return "Axis " + std::to_string(actual_axis) + (positive ? '+' : '-');
    }
}

std::string mouse_button_to_string(int32_t button) {
    switch (button) {
    case SDL_BUTTON_LEFT:
        return PF_MOUSE_LEFT;
    case SDL_BUTTON_RIGHT:
        return PF_MOUSE_RIGHT;
    case SDL_BUTTON_MIDDLE:
        return PF_MOUSE_MIDDLE;
    case SDL_BUTTON_X1:
        return PF_MOUSE_4;
    case SDL_BUTTON_X2:
        return PF_MOUSE_5;
    default:
        return "Mouse " + std::to_string(button);
    }
}

std::string recomp::InputField::to_string() const {
    switch ((InputType)input_type) {
        case InputType::None:
            return "";
        case InputType::ControllerDigital:
            return controller_button_to_string((SDL_GameControllerButton)input_id);
        case InputType::ControllerAnalog:
            return controller_axis_to_string(input_id);
        case InputType::Keyboard:
            return keyboard_input_to_string((SDL_Scancode)input_id);
        case InputType::Mouse:
            return mouse_button_to_string(input_id);
        default:
            return std::to_string(input_type) + "," + std::to_string(input_id);
    }
}
