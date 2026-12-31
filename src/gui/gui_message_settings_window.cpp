#include "gui_message_settings_window.hpp"

namespace ui {

namespace {

// Writes a whole message on one line: every paragraph goes on where the previous one ended, and the text is cut off at the end of the row.
struct message_line_layout : public text::layout_base {
	static constexpr float gap = 5.0f;

	message_line_layout(text::layout& dest, text::layout_parameters const& params, text::layout_base::rtl_status direction)
			: text::layout_base(dest, params, direction) { }

	void internal_close_box(text::layout_box& box) final {
		auto& chunks = base_layout.contents;
		if(box.first_chunk >= chunks.size())
			return;

		bool const rtl = native_rtl == text::layout_base::rtl_status::rtl;
		float const row_left = float(fixed_parameters.left);
		float const row_right = float(fixed_parameters.right);

		float edge = rtl ? row_right : row_left;
		float shift = 0.0f;
		auto line_y = chunks[box.first_chunk].y;
		size_t kept = box.first_chunk;

		for(; kept < chunks.size(); ++kept) {
			auto& chunk = chunks[kept];
			if(chunk.y != line_y) { // a line break within the text
				line_y = chunk.y;
				shift = rtl ? edge - gap - row_right : edge + gap - row_left;
			}
			float const x = chunk.x + shift;
			bool const outside = rtl ? x < row_left : x + float(chunk.width) > row_right;
			// text on the first line has already been cut to fit
			if(outside && (shift != 0.0f || chunk.unicodechars.glyph_info.empty()))
				break;
			chunk.x = x;
			chunk.y = 0;
			edge = rtl ? std::min(edge, x) : std::max(edge, x + float(chunk.width));
		}
		while(chunks.size() > kept)
			chunks.pop_back();

		if(rtl)
			fixed_parameters.right = int16_t(std::max(edge - gap, row_left));
		else
			fixed_parameters.left = int16_t(std::min(edge + gap, row_right));
		base_layout.number_of_lines = 1;
	}
};

message_settings_category get_message_category(sys::message_base_type type) {
	switch(type) {
	case sys::message_base_type::revolt:
	case sys::message_base_type::siegeover:
	case sys::message_base_type::land_combat_starts_by_nation:
	case sys::message_base_type::land_combat_starts_on_nation:
	case sys::message_base_type::naval_combat_starts_by_nation:
	case sys::message_base_type::naval_combat_starts_on_nation:
	case sys::message_base_type::land_battle_over:
	case sys::message_base_type::naval_battle_over:
		return message_settings_category::combat;
	case sys::message_base_type::mobilization_start:
	case sys::message_base_type::mobilization_end:
	case sys::message_base_type::leader_dies:
	case sys::message_base_type::movement_finishes:
	case sys::message_base_type::army_built:
	case sys::message_base_type::navy_built:
		return message_settings_category::units;
	case sys::message_base_type::colony_finished:
	case sys::message_base_type::factory_complete:
	case sys::message_base_type::rr_complete:
	case sys::message_base_type::fort_complete:
	case sys::message_base_type::naval_base_complete:
		return message_settings_category::provinces;
	case sys::message_base_type::province_event:
	case sys::message_base_type::national_event:
	case sys::message_base_type::major_event:
	case sys::message_base_type::decision:
	case sys::message_base_type::gw_unlocked:
	case sys::message_base_type::war_becomes_great:
		return message_settings_category::events;
	case sys::message_base_type::reform_gained:
	case sys::message_base_type::reform_lost:
	case sys::message_base_type::ruling_party_change:
	case sys::message_base_type::upperhouse:
	case sys::message_base_type::electionstart:
	case sys::message_base_type::electiondone:
	case sys::message_base_type::breakcountry:
	case sys::message_base_type::invention:
	case sys::message_base_type::tech:
	case sys::message_base_type::bankruptcy:
	case sys::message_base_type::chat_message:
		return message_settings_category::others;
	default:
		return message_settings_category::diplomacy;
	}
}

constexpr uint8_t shown_responses = sys::message_response::log | sys::message_response::popup | sys::message_response::pause;

// Text in the middle of its line, on as many lines as it needs.
class centered_text : public multiline_text_element_base {
public:
	void set_text(sys::state& state, std::string_view new_text) {
		auto contents = text::create_endless_layout(state, internal_layout,
			text::layout_parameters{ 0, 0, base_data.size.x, base_data.size.y, base_data.data.text.font_handle, 0, text::alignment::center,
				black_text ? text::text_color::black : text::text_color::white, true });
		auto box = text::open_layout_box(contents);
		text::add_to_layout_box(state, contents, box, new_text);
		text::close_layout_box(contents, box);
	}
};

template<uint8_t Response>
class message_type_checkbox : public checkbox_button {
public:
	bool is_active(sys::state& state) noexcept override;
	void button_action(sys::state& state) noexcept override;
};

class message_type_ok_button : public button_element_base {
public:
	void button_action(sys::state& state) noexcept override;
};

// The original window has one column for the nations that the player follows and another one for the rest, and choices that do not exist here.
// One column is enough: it is about the nations of the message that was clicked.
class message_type_window : public window_element_base {
	message_type_settings shown;
	uint8_t chosen = sys::message_response::ignore;
	centered_text* title = nullptr;
	centered_text* about = nullptr;

	uint8_t* get_settings(sys::state& state) {
		switch(shown.about) {
		case message_type_settings::nations::own:
			return state.user_settings.self_message_settings;
		case message_type_settings::nations::interesting:
			return state.user_settings.interesting_message_settings;
		default:
			return state.user_settings.other_message_settings;
		}
	}

	uint8_t get_present_choice(sys::state& state) {
		auto const settings = get_settings(state);
		uint8_t result = sys::message_response::ignore;
		for(auto type : shown.types) {
			if(type != sys::message_setting_type::count)
				result = uint8_t(result | (settings[int32_t(type)] & shown_responses));
		}
		return result;
	}

	static std::unique_ptr<element_base> moved(std::unique_ptr<element_base> element, int32_t x, int32_t y) {
		element->base_data.position.x = int16_t(element->base_data.position.x + x);
		element->base_data.position.y = int16_t(element->base_data.position.y + y);
		return element;
	}

	std::unique_ptr<centered_text> make_centered_text(sys::state& state, dcon::gui_def_id id, int16_t y) {
		constexpr int16_t margin = 40;
		auto ptr = make_element_by_type<centered_text>(state, id);
		ptr->base_data.position = xy_pair{ margin, y };
		ptr->base_data.size.x = int16_t(base_data.size.x - 2 * margin);
		return ptr;
	}

public:
	void on_create(sys::state& state) noexcept override {
		window_element_base::on_create(state);
		// the position is relative to the middle of the screen
		base_data.position = xy_pair{ int16_t(-base_data.size.x / 2), int16_t(-base_data.size.y / 2) };
	}

	std::unique_ptr<element_base> make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept override {
		constexpr int32_t to_middle = 85;

		if(name == "background") {
			auto ptr = make_element_by_type<draggable_target>(state, id);
			ptr->base_data.size = base_data.size;
			return ptr;
		} else if(name == "title_text") {
			auto ptr = make_centered_text(state, id, 28);
			title = ptr.get();
			return ptr;
		} else if(name == "header_other") {
			auto ptr = make_centered_text(state, id, 72);
			about = ptr.get();
			return ptr;
		} else if(name == "log_text") {
			return moved(make_element_by_type<simple_text_element_base>(state, id), to_middle, 24);
		} else if(name == "log_button") {
			return moved(make_element_by_type<message_type_checkbox<sys::message_response::log>>(state, id), to_middle, 24);
		} else if(name == "popup_text") {
			return moved(make_element_by_type<simple_text_element_base>(state, id), to_middle, -8);
		} else if(name == "popup_button") {
			return moved(make_element_by_type<message_type_checkbox<sys::message_response::popup>>(state, id), to_middle, -8);
		} else if(name == "pause_text") {
			return moved(make_element_by_type<simple_text_element_base>(state, id), to_middle, -8);
		} else if(name == "pause_button") {
			return moved(make_element_by_type<message_type_checkbox<sys::message_response::pause>>(state, id), to_middle, -8);
		} else if(name == "ok_button") {
			return make_element_by_type<message_type_ok_button>(state, id);
		} else if(name == "cancel_button") {
			return make_element_by_type<generic_close_button>(state, id);
		} else {
			return make_element_by_type<invisible_element>(state, id);
		}
	}

	void on_update(sys::state& state) noexcept override {
		if(title)
			title->set_text(state, text::produce_simple_string(state, get_setting_text_key(int32_t(shown.types[0]))));
		if(about) {
			about->set_text(state, text::produce_simple_string(state,
				shown.about == message_type_settings::nations::own ? "msg_for_us"
				: shown.about == message_type_settings::nations::interesting ? "msg_for_interesting" : "msg_for_other"));
		}
	}

	void ask(sys::state& state, message_type_settings const& settings) {
		shown = settings;
		chosen = get_present_choice(state);
		if(is_visible())
			impl_on_update(state);
		else
			set_visible(state, true);
		state.ui_state.root->move_child_to_front(this);
	}

	bool is_chosen(uint8_t response) const {
		if(response == sys::message_response::popup) // a popup that does not stop the game
			return (chosen & (sys::message_response::popup | sys::message_response::pause)) == sys::message_response::popup;
		return (chosen & response) != 0;
	}

	void toggle(uint8_t response) {
		if(response == sys::message_response::log) {
			chosen = uint8_t(chosen ^ sys::message_response::log);
		} else {
			bool const was_chosen = is_chosen(response);
			chosen = uint8_t(chosen & sys::message_response::log);
			if(!was_chosen)
				chosen = uint8_t(chosen | sys::message_response::popup | response);
		}
	}

	void accept(sys::state& state) {
		if(chosen != get_present_choice(state)) {
			auto const settings = get_settings(state);
			for(auto type : shown.types) {
				if(type == sys::message_setting_type::count)
					continue;
				auto& setting = settings[int32_t(type)];
				if(chosen == sys::message_response::ignore)
					setting = sys::message_response::ignore;
				else if((chosen & sys::message_response::popup) != 0)
					setting = uint8_t(chosen | sys::message_response::sound);
				else // a message that made no sound goes on without one
					setting = uint8_t(chosen | (setting & sys::message_response::sound));
			}
			state.save_user_settings();
			state.game_state_updated.store(true, std::memory_order::release);
		}
		set_visible(state, false);
	}
};

template<uint8_t Response>
bool message_type_checkbox<Response>::is_active(sys::state& state) noexcept {
	return static_cast<message_type_window*>(parent)->is_chosen(Response);
}
template<uint8_t Response>
void message_type_checkbox<Response>::button_action(sys::state& state) noexcept {
	static_cast<message_type_window*>(parent)->toggle(Response);
}
void message_type_ok_button::button_action(sys::state& state) noexcept {
	static_cast<message_type_window*>(parent)->accept(state);
}

message_type_window* type_window = nullptr;

} // namespace

message_type_settings::message_type_settings(sys::state& state, notification::message const& m) {
	auto const& entry = sys::message_setting_map[int32_t(m.type)];
	struct {
		sys::message_setting_type type;
		dcon::nation_id nation;
	} const parts[] = { { entry.source, m.source }, { entry.target, m.target }, { entry.third, m.third } };

	auto const get_list = [&](dcon::nation_id n) {
		if(n == state.local_player_nation)
			return nations::own;
		return notification::nation_is_interesting(state, n) ? nations::interesting : nations::other;
	};

	// What the player wants to know about the own nation goes before what is asked for the other nations of the same message.
	for(auto list : { nations::own, nations::interesting, nations::other }) {
		size_t found = 0;
		for(auto const& part : parts) {
			if(part.type != sys::message_setting_type::count && get_list(part.nation) == list)
				types[found++] = part.type;
		}
		if(found > 0) {
			about = list;
			return;
		}
	}
}

void create_message_type_window(sys::state& state) {
	if(state.ui_state.defs_by_name.find(state.lookup_key("messagesettingwindow")) == state.ui_state.defs_by_name.end())
		return;
	auto ptr = make_element_by_type<message_type_window>(state, "messagesettingwindow");
	ptr->set_visible(state, false);
	type_window = ptr.get();
	state.ui_state.root->add_child_to_front(std::move(ptr));
}

void open_message_type_window(sys::state& state, message_type_settings const& settings) {
	if(type_window)
		type_window->ask(state, settings);
}

void message_log_text::on_update(sys::state& state) noexcept {
	int32_t index = retrieve<int32_t>(state, parent);
	auto const& messages = static_cast<ui::message_log_window*>(state.ui_state.msg_log_window)->messages;
	internal_layout.contents.clear();
	internal_layout.number_of_lines = 0;
	if(0 <= index && index < int32_t(messages.size())) {
		for(auto const& chunk : messages[index].line.contents)
			internal_layout.contents.push_back(chunk);
		internal_layout.number_of_lines = messages[index].line.number_of_lines;
	}
}

void message_log_text::button_action(sys::state& state) noexcept {
	int32_t index = retrieve<int32_t>(state, parent);
	auto const& messages = static_cast<ui::message_log_window*>(state.ui_state.msg_log_window)->messages;
	if(index < 0 || index >= int32_t(messages.size()))
		return;

	// show the place of the message or, when it has none, the capital of the other nation
	auto const& m = messages[index];
	auto place = m.province_source;
	if(!place) {
		auto other = (m.source && m.source != state.local_player_nation) ? m.source : m.target;
		if(other)
			place = state.world.nation_get_capital(other);
	}
	if(place)
		state.map_state.center_map_on_province(state, place);
}

void message_log_text::button_right_action(sys::state& state) noexcept {
	int32_t index = retrieve<int32_t>(state, parent);
	auto const& messages = static_cast<ui::message_log_window*>(state.ui_state.msg_log_window)->messages;
	if(0 <= index && index < int32_t(messages.size()))
		open_message_type_window(state, message_type_settings(state, messages[index]));
}

void message_log_text::update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept {
	int32_t index = retrieve<int32_t>(state, parent);
	auto const& messages = static_cast<ui::message_log_window*>(state.ui_state.msg_log_window)->messages;
	if(0 <= index && index < int32_t(messages.size())) {
		messages[index].body(state, contents);
	}
}

void message_log_window::on_create(sys::state& state) noexcept {
	window_element_base::on_create(state);
	cat_filters.resize(size_t(message_settings_category::count));
}

void message_log_window::write_line(sys::state& state, logged_message& m) {
	m.line.contents.clear();
	m.line.number_of_lines = 0;

	auto row = log_list ? log_list->get_row_text(state) : nullptr;
	if(!row)
		return;

	auto const direction = state.world.locale_get_native_rtl(state.font_collection.get_current_locale())
		? text::layout_base::rtl_status::rtl
		: text::layout_base::rtl_status::ltr;
	message_line_layout container(m.line,
		text::layout_parameters{ 0, 0, int16_t(log_list->base_data.size.x - row->base_data.position.x), row->base_data.size.y,
			row->base_data.data.button.font_handle, 0, text::alignment::left, text::text_color::white, true, true },
		direction);

	{
		auto box = text::open_layout_box(container);
		text::add_to_layout_box(state, container, box, text::embedded_flag{ state.world.nation_get_identity_from_identity_holder(m.source) });
		if(m.target && m.target != m.source) {
			text::add_space_to_layout_box(state, container, box);
			text::add_to_layout_box(state, container, box, text::embedded_flag{ state.world.nation_get_identity_from_identity_holder(m.target) });
		}
		text::close_layout_box(container, box);
	}

	auto const flags_only = m.line.contents.size();
	if(m.body)
		m.body(state, container);
	if(m.line.contents.size() == flags_only && m.title) {
		auto box = text::open_layout_box(container);
		text::localised_format_box(state, container, box, m.title);
		text::close_layout_box(container, box);
	}
}

void message_log_window::add_message(sys::state& state, notification::message const& m) {
	constexpr size_t max_messages = 100;
	if(messages.size() >= max_messages)
		messages.erase(messages.begin(), messages.begin() + ptrdiff_t(messages.size() - max_messages + 1));
	messages.emplace_back(m);
	write_line(state, messages.back());
}

void message_log_window::on_reset_text(sys::state& state) noexcept {
	for(auto& m : messages)
		write_line(state, m);
}

std::unique_ptr<element_base> message_log_window::make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept {
	if(name == "close" || name == "closebutton") {
		return make_element_by_type<message_log_close_button>(state, id);
	} else if(name == "messagelog") {
		auto ptr = make_element_by_type<message_log_listbox>(state, id);
		log_list = ptr.get();
		return ptr;
	} else if(name == "messagecat_combat") {
		return make_element_by_type<message_log_filter_checkbox<message_settings_category::combat>>(state, id);
	} else if(name == "messagecat_diplomacy") {
		return make_element_by_type<message_log_filter_checkbox<message_settings_category::diplomacy>>(state, id);
	} else if(name == "messagecat_units") {
		return make_element_by_type<message_log_filter_checkbox<message_settings_category::units>>(state, id);
	} else if(name == "messagecat_provinces") {
		return make_element_by_type<message_log_filter_checkbox<message_settings_category::provinces>>(state, id);
	} else if(name == "messagecat_events") {
		return make_element_by_type<message_log_filter_checkbox<message_settings_category::events>>(state, id);
	} else if(name == "messagecat_others") {
		return make_element_by_type<message_log_filter_checkbox<message_settings_category::others>>(state, id);
	} else {
		return nullptr;
	}
}

void message_log_window::on_update(sys::state& state) noexcept {
	bool at_bottom = log_list->list_scrollbar->raw_value() == log_list->list_scrollbar->settings.upper_limit;

	log_list->row_contents.clear();
	for(int32_t i = 0; i < int32_t(messages.size()); ++i) {
		if(!cat_filters[uint8_t(get_message_category(messages[i].type))])
			log_list->row_contents.push_back(i);
	}

	log_list->update(state);

	if(at_bottom)
		log_list->scroll_to_bottom(state);
}

message_result message_log_window::get(sys::state& state, Cyto::Any& payload) noexcept {
	if(payload.holds_type<message_settings_category>()) {
		auto cat = any_cast<message_settings_category>(payload);
		payload.emplace<bool>(cat_filters[uint8_t(cat)]);
		return message_result::consumed;
	} else if(payload.holds_type<element_selection_wrapper<message_settings_category>>()) {
		auto cat = any_cast<element_selection_wrapper<message_settings_category>>(payload).data;
		cat_filters[uint8_t(cat)] = !cat_filters[uint8_t(cat)];
		impl_on_update(state);
		return message_result::consumed;
	}
	return message_result::unseen;
}
} // namespace ui
