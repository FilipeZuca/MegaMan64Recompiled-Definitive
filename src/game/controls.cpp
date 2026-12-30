#include <algorithm>
#include <array>
#include <atomic>

#include "librecomp/helpers.hpp"
#include "recomp_input.h"
#include "zelda_config.h"
#include "SDL.h"
#include "ultramodern/ultramodern.hpp"

// Arrays that hold the mappings for every input for keyboard and controller respectively.
using input_mapping = std::array<recomp::InputField, recomp::bindings_per_input>;
using input_mapping_array = std::array<input_mapping, static_cast<size_t>(recomp::GameInput::COUNT)>;
static input_mapping_array keyboard_input_mappings{};
static input_mapping_array controller_input_mappings{};

// Make the button value array, which maps a button index to its bit field.
#define DEFINE_INPUT(name, value, readable) uint16_t(value##u),
static const std::array n64_button_values = {
    DEFINE_N64_BUTTON_INPUTS()
};
#undef DEFINE_INPUT

// Set by the patches (modern_pad) while a menu or dialogue reads the pad: there the stick must stay a stick.
static std::atomic_bool pad_menu = false;

extern "C" void recomp_set_pad_menu(uint8_t* rdram, recomp_context* ctx) {
    pad_menu.store(_arg<0, int32_t>(rdram, ctx) != 0);
}

// Make the input name array.
#define DEFINE_INPUT(name, value, readable) readable,
static const std::vector<std::string> input_names = {
    DEFINE_ALL_INPUTS()
};
#undef DEFINE_INPUT

// Make the input enum name array.
#define DEFINE_INPUT(name, value, readable) #name,
static const std::vector<std::string> input_enum_names = {
    DEFINE_ALL_INPUTS()
};
#undef DEFINE_INPUT

size_t recomp::get_num_inputs() {
    return (size_t)GameInput::COUNT;
}

const std::string& recomp::get_input_name(GameInput input) {
    return input_names.at(static_cast<size_t>(input));
}

const std::string& recomp::get_input_enum_name(GameInput input) {
    return input_enum_names.at(static_cast<size_t>(input));
}

recomp::GameInput recomp::get_input_from_enum_name(const std::string_view enum_name) {
    auto find_it = std::find(input_enum_names.begin(), input_enum_names.end(), enum_name);
    if (find_it == input_enum_names.end()) {
        return recomp::GameInput::COUNT;
    }

    return static_cast<recomp::GameInput>(find_it - input_enum_names.begin());
}

recomp::GameInput recomp::get_input_from_n64_button(uint16_t button) {
    auto find_it = std::find(n64_button_values.begin(), n64_button_values.end(), button);
    return find_it == n64_button_values.end() ? recomp::GameInput::COUNT :
        static_cast<recomp::GameInput>((size_t)GameInput::N64_BUTTON_START + (find_it - n64_button_values.begin()));
}

// Due to an RmlUi limitation this can't be const. Ideally it would return a const reference or even just a straight up copy.
recomp::InputField& recomp::get_input_binding(GameInput input, size_t binding_index, recomp::InputDevice device) {
    input_mapping_array& device_mappings = (device == recomp::InputDevice::Controller) ?  controller_input_mappings : keyboard_input_mappings;
    input_mapping& cur_input_mapping = device_mappings.at(static_cast<size_t>(input));

    if (binding_index < cur_input_mapping.size()) {
        return cur_input_mapping[binding_index];
    }
    else {
        static recomp::InputField dummy_field = {};
        return dummy_field;
    }
}

void recomp::set_input_binding(recomp::GameInput input, size_t binding_index, recomp::InputDevice device, recomp::InputField value) {
    input_mapping_array& device_mappings = (device == recomp::InputDevice::Controller) ?  controller_input_mappings : keyboard_input_mappings;
    input_mapping& cur_input_mapping = device_mappings.at(static_cast<size_t>(input));

    if (binding_index < cur_input_mapping.size()) {
        cur_input_mapping[binding_index] = value;
    }
}

bool recomp::get_n64_input(int controller_num, uint16_t* buttons_out, float* x_out, float* y_out) {
    uint16_t cur_buttons = 0;
    float cur_x = 0.0f;
    float cur_y = 0.0f;
    
    if (controller_num != 0) {
        return false;
    }

    if (!recomp::game_input_disabled()) {
        if (zelda64::get_button_layout() == zelda64::ButtonLayout::Modern) {
            for (size_t i = 0; i < n64_button_values.size(); i++) {
                size_t input_index = (size_t)GameInput::N64_BUTTON_START + i;
                cur_buttons |= recomp::get_input_digital(keyboard_input_mappings[input_index]) ? n64_button_values[i] : 0;
                cur_buttons |= recomp::get_input_digital(controller_input_mappings[input_index]) ? n64_button_values[i] : 0;
            }
        } else {
            // Classic layout: map controller and keyboard directly to the original Mega Man 64 / Legends
            // button layout without overwriting the user's saved modern bindings in controls.json.
            auto kb_key = [](SDL_Scancode sc) {
                return recomp::get_input_digital(recomp::InputField{ 1u, (int32_t)sc });
            };
            auto pad_btn = [](SDL_GameControllerButton b) {
                return recomp::get_classic_pad_input(recomp::InputField{ 3u, (int32_t)b });
            };
            auto pad_axis = [](int32_t ax) {
                return recomp::get_classic_pad_input(recomp::InputField{ 4u, ax });
            };

            const uint16_t bit_a      = n64_button_values[(size_t)GameInput::A - (size_t)GameInput::N64_BUTTON_START];
            const uint16_t bit_b      = n64_button_values[(size_t)GameInput::B - (size_t)GameInput::N64_BUTTON_START];
            const uint16_t bit_z      = n64_button_values[(size_t)GameInput::Z - (size_t)GameInput::N64_BUTTON_START];
            const uint16_t bit_l      = n64_button_values[(size_t)GameInput::L - (size_t)GameInput::N64_BUTTON_START];
            const uint16_t bit_r      = n64_button_values[(size_t)GameInput::R - (size_t)GameInput::N64_BUTTON_START];
            const uint16_t bit_start  = n64_button_values[(size_t)GameInput::START - (size_t)GameInput::N64_BUTTON_START];
            const uint16_t bit_c_up   = n64_button_values[(size_t)GameInput::C_UP - (size_t)GameInput::N64_BUTTON_START];
            const uint16_t bit_c_left = n64_button_values[(size_t)GameInput::C_LEFT - (size_t)GameInput::N64_BUTTON_START];
            const uint16_t bit_c_down = n64_button_values[(size_t)GameInput::C_DOWN - (size_t)GameInput::N64_BUTTON_START];
            const uint16_t bit_c_right= n64_button_values[(size_t)GameInput::C_RIGHT - (size_t)GameInput::N64_BUTTON_START];
            const uint16_t bit_du     = n64_button_values[(size_t)GameInput::DPAD_UP - (size_t)GameInput::N64_BUTTON_START];
            const uint16_t bit_dd     = n64_button_values[(size_t)GameInput::DPAD_DOWN - (size_t)GameInput::N64_BUTTON_START];
            const uint16_t bit_dl     = n64_button_values[(size_t)GameInput::DPAD_LEFT - (size_t)GameInput::N64_BUTTON_START];
            const uint16_t bit_dr     = n64_button_values[(size_t)GameInput::DPAD_RIGHT - (size_t)GameInput::N64_BUTTON_START];

            // Controller classic bindings: Cross=A (Jump), Square/R2=B (Buster), Circle=C-Down (Interact), Triangle=C-Left (Special),
            // L1=L (Turn/Strafe L), R1=R (Turn/Strafe R), L2/L3=Z (Lock-on modifier with R1), R3=C-Right (Look/Lock), Share=C-Up (Map).
            // The right stick doubles as C-Right and C-Up, unless it moves the modern camera.
            const bool stick_buttons = zelda64::get_mouse_camera_mode() == zelda64::MouseCameraMode::Off;
            if (pad_btn(SDL_CONTROLLER_BUTTON_A) || kb_key(SDL_SCANCODE_SPACE)) cur_buttons |= bit_a;
            if (pad_btn(SDL_CONTROLLER_BUTTON_X) || pad_axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT + 1) ||
                kb_key(SDL_SCANCODE_LSHIFT) || kb_key(SDL_SCANCODE_J)) cur_buttons |= bit_b;
            if (pad_btn(SDL_CONTROLLER_BUTTON_B) || kb_key(SDL_SCANCODE_E) || kb_key(SDL_SCANCODE_K)) cur_buttons |= bit_c_down;
            if (pad_btn(SDL_CONTROLLER_BUTTON_Y) || kb_key(SDL_SCANCODE_R) || kb_key(SDL_SCANCODE_U)) cur_buttons |= bit_c_left;
            if (pad_btn(SDL_CONTROLLER_BUTTON_LEFTSHOULDER) || kb_key(SDL_SCANCODE_Q)) cur_buttons |= bit_l;
            if (pad_btn(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) || kb_key(SDL_SCANCODE_F)) cur_buttons |= bit_r;
            if (pad_axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT + 1) || pad_btn(SDL_CONTROLLER_BUTTON_LEFTSTICK) ||
                kb_key(SDL_SCANCODE_LCTRL)) cur_buttons |= bit_z;
            if (pad_btn(SDL_CONTROLLER_BUTTON_RIGHTSTICK) || (stick_buttons && pad_axis(SDL_CONTROLLER_AXIS_RIGHTX + 1)) ||
                kb_key(SDL_SCANCODE_L)) cur_buttons |= bit_c_right;
            if (pad_btn(SDL_CONTROLLER_BUTTON_BACK) || (stick_buttons && pad_axis(-(SDL_CONTROLLER_AXIS_RIGHTY + 1))) ||
                kb_key(SDL_SCANCODE_TAB) || kb_key(SDL_SCANCODE_M) || kb_key(SDL_SCANCODE_I)) cur_buttons |= bit_c_up;
            if (pad_btn(SDL_CONTROLLER_BUTTON_START) || kb_key(SDL_SCANCODE_RETURN)) cur_buttons |= bit_start;
            if (pad_btn(SDL_CONTROLLER_BUTTON_DPAD_UP) || kb_key(SDL_SCANCODE_UP)) cur_buttons |= bit_du;
            if (pad_btn(SDL_CONTROLLER_BUTTON_DPAD_DOWN) || kb_key(SDL_SCANCODE_DOWN)) cur_buttons |= bit_dd;
            if (pad_btn(SDL_CONTROLLER_BUTTON_DPAD_LEFT) || kb_key(SDL_SCANCODE_LEFT)) cur_buttons |= bit_dl;
            if (pad_btn(SDL_CONTROLLER_BUTTON_DPAD_RIGHT) || kb_key(SDL_SCANCODE_RIGHT)) cur_buttons |= bit_dr;
            // An N64 controller has the original buttons, so each one is itself.
            cur_buttons |= recomp::get_n64_controller_buttons();
        }

        float joystick_deadzone = recomp::get_joystick_deadzone() / 100.0f;

        float joystick_x = recomp::get_input_analog(controller_input_mappings[(size_t)GameInput::X_AXIS_POS])
                        - recomp::get_input_analog(controller_input_mappings[(size_t)GameInput::X_AXIS_NEG]);

        float joystick_y = recomp::get_input_analog(controller_input_mappings[(size_t)GameInput::Y_AXIS_POS])
                        - recomp::get_input_analog(controller_input_mappings[(size_t)GameInput::Y_AXIS_NEG]);

        recomp::apply_joystick_deadzone(joystick_x, joystick_y, &joystick_x, &joystick_y);

        cur_x = recomp::get_input_analog(keyboard_input_mappings[(size_t)GameInput::X_AXIS_POS])
                - recomp::get_input_analog(keyboard_input_mappings[(size_t)GameInput::X_AXIS_NEG]) + joystick_x;

        cur_y = recomp::get_input_analog(keyboard_input_mappings[(size_t)GameInput::Y_AXIS_POS])
                - recomp::get_input_analog(keyboard_input_mappings[(size_t)GameInput::Y_AXIS_NEG]) + joystick_y;

        // Configs made before mouse buttons could be bound have none, so give the mouse camera usable defaults.
        if (!recomp::keyboard_bindings_use_mouse()) {
            cur_buttons |= recomp::get_mouse_button_held(SDL_BUTTON_LEFT) ? n64_button_values[(size_t)GameInput::B - (size_t)GameInput::N64_BUTTON_START] : 0;
            // In third person holding the right button aims over the shoulder instead, and a quick click uses the
            // special weapon.
            if (zelda64::get_mouse_camera_mode() == zelda64::MouseCameraMode::FirstPerson) {
                cur_buttons |= recomp::get_mouse_button_held(SDL_BUTTON_RIGHT) ? n64_button_values[(size_t)GameInput::C_LEFT - (size_t)GameInput::N64_BUTTON_START] : 0;
            }
            else if (recomp::get_mouse_camera_special_tap()) {
                cur_buttons |= n64_button_values[(size_t)GameInput::C_LEFT - (size_t)GameInput::N64_BUTTON_START];
            }
        }

        // FPS style movement: sideways input strafes with the game's own L/R strafe instead of turning, since the
        // mouse already turns Mega Man.
        if (zelda64::get_mouse_camera_mode() == zelda64::MouseCameraMode::FirstPerson &&
            zelda64::get_first_person_strafe_mode() == zelda64::FirstPersonStrafeMode::On && !pad_menu.load()) {
            constexpr float strafe_threshold = 0.5f;
            // L here only means the stick's strafe left: L1 (strafe modifier in third person) does nothing here.
            cur_buttons &= ~n64_button_values[(size_t)GameInput::L - (size_t)GameInput::N64_BUTTON_START];
            if (cur_x <= -strafe_threshold) {
                cur_buttons |= n64_button_values[(size_t)GameInput::L - (size_t)GameInput::N64_BUTTON_START];
            }
            else if (cur_x >= strafe_threshold) {
                cur_buttons |= n64_button_values[(size_t)GameInput::R - (size_t)GameInput::N64_BUTTON_START];
            }
            cur_x = 0.0f;
        }
    }

    *buttons_out = cur_buttons;
    *x_out = std::clamp(cur_x, -1.0f, 1.0f);
    *y_out = std::clamp(cur_y, -1.0f, 1.0f);

    return true;
}
