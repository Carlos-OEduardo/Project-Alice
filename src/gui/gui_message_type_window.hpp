#pragma once

#include <array>
#include <atomic>

#include "constants.hpp"
#include "gui_element_types.hpp"
#include "notifications.hpp"

namespace ui {

// The message settings that decide how a message is shown to the player.
struct message_type_settings {
	enum class nations : uint8_t { own, interesting, other };

	// the used places come first; the others hold "count"
	std::array<sys::message_setting_type, 3> types{ sys::message_setting_type::count, sys::message_setting_type::count, sys::message_setting_type::count };
	nations about = nations::own;

	message_type_settings() = default;
	explicit message_type_settings(sys::message_setting_type type) { // for something that happens to the nation of the player
		types[0] = type;
	}
	message_type_settings(sys::state& state, notification::message const& m);
};

// The window in which the player chooses what is done with one type of message, as in the original game.
void create_message_type_window(sys::state& state);
void open_message_type_window(sys::state& state, message_type_settings const& settings);

// For the parts of a window that shows a message: opens the settings of that message.
inline message_result open_settings_of_shown_message(sys::state& state, element_base* parent) {
	auto settings = retrieve<message_type_settings>(state, parent);
	if(settings.types[0] != sys::message_setting_type::count)
		open_message_type_window(state, settings);
	return message_result::consumed;
}

// The background of a window that shows a message. The window can be dragged by it, and the right mouse button opens the settings of the message.
class message_background : public draggable_target {
public:
	message_result on_rbutton_down(sys::state& state, int32_t x, int32_t y, sys::key_modifiers mods) noexcept override {
		return open_settings_of_shown_message(state, parent);
	}
};

// How many windows with the result of a battle are open. The game waits for them if the player wants it to.
inline std::atomic<int32_t> open_land_battle_results = 0;
inline std::atomic<int32_t> open_naval_battle_results = 0;

} // namespace ui
