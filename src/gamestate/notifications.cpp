#include "notifications.hpp"
#include "system_state.hpp"

namespace notification {

// Whether the player has asked for the game to stop when this message comes. It has to give the same answer as
// the code that hands the messages over to the message window, in state::render.
static bool stops_the_game(sys::state& state, message const& m) {
	if(state.network_mode != sys::network_mode_type::single_player || !state.local_player_nation || !state.current_scene.accept_events)
		return false;
	if(m.source == state.local_player_nation && (m.type == sys::message_base_type::major_event
			|| m.type == sys::message_base_type::national_event || m.type == sys::message_base_type::province_event))
		return false; // the windows of the events take care of this themselves

	uint8_t settings_bits = 0;
	auto const add_settings = [&](dcon::nation_id n, sys::message_setting_type type) {
		if(type == sys::message_setting_type::count)
			return;
		if(n == state.local_player_nation)
			settings_bits |= state.user_settings.self_message_settings[int32_t(type)];
		else if(nation_is_interesting(state, n))
			settings_bits |= state.user_settings.interesting_message_settings[int32_t(type)];
		else
			settings_bits |= state.user_settings.other_message_settings[int32_t(type)];
	};
	auto const setting_types = sys::message_setting_map[int32_t(m.type)];
	add_settings(m.source, setting_types.source);
	add_settings(m.target, setting_types.target);
	add_settings(m.third, setting_types.third);
	return (settings_bits & sys::message_response::popup) != 0 && (settings_bits & sys::message_response::pause) != 0;
}

void post(sys::state& state, message&& m) {
	//
	// TODO: pre filter out any messages that the player is not interested in at all according to their message settings.
	// But, probably don't try to fiter out by "interesting" except for considering whether the player nation is itself involved
	// as that will probably be a more computationally expensive check
	//

	bool const stops = stops_the_game(state, m);
	bool v = state.new_messages.try_emplace(std::move(m));
	assert(v);
	if(v && stops)
		state.message_pause.store(true, std::memory_order::release);
}

bool nation_is_interesting(sys::state& state, dcon::nation_id n) {
	return state.world.nation_get_is_interesting(n);
}

} // namespace notification
