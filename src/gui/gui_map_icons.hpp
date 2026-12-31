#pragma once

#include "dcon_generated.hpp"
#include "gui_element_types.hpp"
#include "gui_graphics.hpp"
#include "province.hpp"
#include "text.hpp"
#include "unit_tooltip.hpp"
#include "gui_land_combat.hpp"
#include "gui_naval_combat.hpp"

namespace ui {

inline constexpr float big_counter_cutoff = 15.0f;
inline constexpr float prov_details_cutoff = 18.0f;

struct toggle_unit_grid {
	bool with_shift;
};

// asks for the province of the counter that something belongs to, if it belongs to one
struct unit_counter_province {
	dcon::province_id id;
};

// the part of the counter of some units that reacts to the mouse
struct unit_counter_button {
	element_base* button = nullptr;
};

template<bool IsNear>
class port_ex_bg : public button_element_base {
	bool visible = false;

	void on_update(sys::state& state) noexcept override {
		visible = retrieve<int32_t>(state, parent) > 0;
		frame = int32_t(retrieve<outline_color>(state, parent));
	}

	void render(sys::state& state, int32_t x, int32_t y) noexcept override {
		if(visible && (state.map_state.get_zoom() >= big_counter_cutoff) == IsNear)
			button_element_base::render(state, x, y);
	}
	mouse_probe impl_probe_mouse(sys::state& state, int32_t x, int32_t y, mouse_probe_type type) noexcept override {
		if(visible && (state.map_state.get_zoom() >= big_counter_cutoff) == IsNear)
			return button_element_base::impl_probe_mouse(state, x, y, type);
		else
			return mouse_probe{ nullptr, ui::xy_pair{} };
	}
	void button_shift_action(sys::state& state) noexcept override {
		if(visible && (state.map_state.get_zoom() >= big_counter_cutoff) == IsNear)
			send(state, parent, toggle_unit_grid{ true });
	}
	void button_action(sys::state& state) noexcept override {
		if(visible && (state.map_state.get_zoom() >= big_counter_cutoff) == IsNear)
			send(state, parent, toggle_unit_grid{ false });
	}
};

template<bool IsNear>
class port_sm_bg : public image_element_base {
	bool visible = false;

	void on_update(sys::state& state) noexcept override {
		visible = retrieve<int32_t>(state, parent) == 0;
		frame = int32_t(retrieve<outline_color>(state, parent));
	}

	void render(sys::state& state, int32_t x, int32_t y) noexcept override {
		if(visible && (state.map_state.get_zoom() >= big_counter_cutoff) == IsNear)
			image_element_base::render(state, x, y);
	}
};

class port_level_bar : public image_element_base {
public:
	bool visible = false;
	int32_t level = 1;

	void on_update(sys::state& state) noexcept override {
		auto prov = retrieve<dcon::province_id>(state, parent);
		auto port_level = state.world.province_get_building_level(prov, uint8_t(economy::province_building_type::naval_base));
		visible = port_level >= level;
		frame = int32_t(retrieve<outline_color>(state, parent));
	}
	void render(sys::state& state, int32_t x, int32_t y) noexcept override {
		if(visible && state.map_state.get_zoom() >= big_counter_cutoff)
			image_element_base::render(state, x, y);
	}
};

template<bool IsNear>
class port_ship_count : public color_text_element {
public:
	void on_update(sys::state& state) noexcept override {
		int32_t count = retrieve<int32_t>(state, parent);
		color = text::text_color::white;
		if(count <= 0) {
			set_text(state, "");
		} else {
			set_text(state, std::to_string(count));
		}
	}
	void render(sys::state& state, int32_t x, int32_t y) noexcept override {
		if((state.map_state.get_zoom() >= big_counter_cutoff) == IsNear)
			color_text_element::render(state, x, y);
	}
};

class port_window : public window_element_base {
public:
	bool visible = true;
	bool populated = false;
	float map_x = 0;
	float map_y = 0;
	dcon::province_id port_for;
	outline_color color = outline_color::gray;
	int32_t displayed_count = 0;

	std::unique_ptr<element_base> make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept override {
		if(name == "level1") {
			auto ptr = make_element_by_type<port_level_bar>(state, id);
			ptr->level = 1;
			return ptr;
		} else if(name == "level2") {
			auto ptr = make_element_by_type<port_level_bar>(state, id);
			ptr->level = 2;
			return ptr;
		} else if(name == "level3") {
			auto ptr = make_element_by_type<port_level_bar>(state, id);
			ptr->level = 3;
			return ptr;
		} else if(name == "level4") {
			auto ptr = make_element_by_type<port_level_bar>(state, id);
			ptr->level = 4;
			return ptr;
		} else if(name == "level5") {
			auto ptr = make_element_by_type<port_level_bar>(state, id);
			ptr->level = 5;
			return ptr;
		} else if(name == "level6") {
			auto ptr = make_element_by_type<port_level_bar>(state, id);
			ptr->level = 6;
			return ptr;
		} else if(name == "ship_count") {
			return make_element_by_type<port_ship_count<true>>(state, id);
		} else if(name == "port_minimized") {
			return make_element_by_type<port_sm_bg<true>>(state, id);
		} else if(name == "port_expanded") {
			return make_element_by_type<port_ex_bg<true>>(state, id);
		} else if(name == "port_collapsed_small") {
			return make_element_by_type<port_ex_bg<false>>(state, id);
		} else if(name == "port_collapsed_small_icon") {
			return make_element_by_type<port_sm_bg<false>>(state, id);
		} else if(name == "collapsed_ship_count") {
			return make_element_by_type<port_ship_count<false>>(state, id);
		} else {
			return nullptr;
		}
	}

	void set_province(sys::state& state, dcon::province_id p) {
		port_for = p;

		auto adj = state.world.get_province_adjacency_by_province_pair(p, state.world.province_get_port_to(p));
		assert(adj);
		auto id = adj.index();
		auto& border = state.map_state.map_data.borders[id];
		auto& vertex = state.map_state.map_data.border_vertices[border.start_index + border.count / 4];

		map_x = vertex.position.x;
		map_y = vertex.position.y;
	}

	void on_update(sys::state& state) noexcept override {

		auto navies = state.world.province_get_navy_location(port_for);
		if(state.world.province_get_building_level(port_for, uint8_t(economy::province_building_type::naval_base)) == 0 && navies.begin() == navies.end()) {
			populated = false;
			return;
		}

		populated = true;
		displayed_count = 0;

		if(navies.begin() == navies.end()) {
			auto controller = state.world.province_get_nation_from_province_control(port_for);
			if(controller == state.local_player_nation) {
				color = outline_color::blue;
			} else if(!controller || military::are_at_war(state, controller, state.local_player_nation)) {
				color = outline_color::red;
			} else if(military::are_allied_in_war(state, controller, state.local_player_nation)) {
				color = outline_color::cyan;
			} else {
				color = outline_color::gray;
			}
		} else {
			bool player_navy = false;
			bool allied_navy = false;
			bool enemy_navy = false;
			bool selected_navy = false;
			for(auto n : navies) {
				auto controller = n.get_navy().get_controller_from_navy_control();
				if(state.is_selected(n.get_navy())) {
					selected_navy = true;
				} else if(controller == state.local_player_nation) {
					player_navy = true;
				} else if(!controller || military::are_at_war(state, controller, state.local_player_nation)) {
					enemy_navy = true;
				} else if(military::are_allied_in_war(state, controller, state.local_player_nation)) {
					allied_navy = true;;
				}

				auto srange = n.get_navy().get_navy_membership();
				int32_t num_ships = int32_t(srange.end() - srange.begin());
				displayed_count += num_ships;
			}

			if(selected_navy) {
				color = outline_color::gold;
			} else if(player_navy) {
				color = outline_color::blue;
			} else if(enemy_navy) {
				color = outline_color::red;
			} else if(allied_navy) {
				color = outline_color::cyan;
			} else {
				color = outline_color::gray;
			}
		}

	}

	void impl_render(sys::state& state, int32_t x, int32_t y) noexcept override {
		if(populated) {
			glm::vec2 map_pos(map_x, 1.0f - map_y);
			auto screen_size =
				glm::vec2{ float(state.x_size / state.user_settings.ui_scale), float(state.y_size / state.user_settings.ui_scale) };
			glm::vec2 screen_pos;
			if(!state.map_state.map_to_screen(state, map_pos, screen_size, screen_pos, { 200.f, 200.f })) {
				visible = false;
				return;
			}
			if(!state.map_state.visible_provinces[province::to_map_id(port_for)]) {
				visible = false;
				return;
			}
			visible = true;

			auto new_position = xy_pair{ int16_t(screen_pos.x), int16_t(screen_pos.y) };
			window_element_base::base_data.position = new_position;
			window_element_base::impl_render(state, new_position.x, new_position.y);
		}
	}

	message_result get(sys::state& state, Cyto::Any& payload) noexcept override {
		if(payload.holds_type<dcon::province_id>()) {
			payload.emplace<dcon::province_id>(port_for);
			return message_result::consumed;
		} else if(payload.holds_type<outline_color>()) {
			payload.emplace<outline_color>(color);
			return message_result::consumed;
		} else if(payload.holds_type<int32_t>()) {
			payload.emplace<int32_t>(displayed_count);
			return message_result::consumed;
		} else if(payload.holds_type< toggle_unit_grid>()) {
			auto with_shift = any_cast<toggle_unit_grid>(payload).with_shift;

			if(state.ui_state.unit_details_box->for_province == port_for && state.ui_state.unit_details_box->is_visible() == true) {
				state.ui_state.unit_details_box->set_visible(state, false);
				if(!with_shift) {
					state.selected_armies.clear();
					state.selected_navies.clear();
				} else {
					for(auto n : state.world.province_get_navy_location(port_for)) {
						state.deselect(n.get_navy().id);
					}
				}
			} else {
				if(!with_shift) {
					state.selected_armies.clear();
					state.selected_navies.clear();
				}

				for(auto n : state.world.province_get_navy_location(port_for)) {
					//if(n.get_navy().get_controller_from_navy_control() == state.local_player_nation) {
						state.select(n.get_navy().id);
						// Hide province window when navy is clicked.
						if(state.ui_state.province_window) {
							state.ui_state.province_window->set_visible(state, false);
							state.set_selected_province(dcon::province_id{});
						}
					//}
				}

				auto location = get_absolute_non_mirror_location(state, *this);
				location.x -= 18;
				location.y -= 18;
				state.ui_state.unit_details_box->open(state, location, ui::xy_pair{int16_t(63), int16_t(36)}, port_for, true);
			}

			return message_result::consumed;
		}
		return message_result::unseen;
	}

	mouse_probe impl_probe_mouse(sys::state& state, int32_t x, int32_t y, mouse_probe_type type) noexcept override {
		if(visible && populated)
			return window_element_base::impl_probe_mouse(state, x, y, type);
		else
			return mouse_probe{ nullptr, ui::xy_pair{} };
	}
};

// The counters are the ones of the original game: a plate with a flag, the size and the organisation of the units, another one for battles and another
// one for sieges. Their layout comes from the files of the original game too (interface/mapicons.gui).

enum class unit_group : uint8_t { selected, own, enemy, ally, other }; // the counter shows the first of these that is there

struct plate_units {
	dcon::nation_id nation;
	dcon::rebel_faction_id rebels;
	float largest = -1.0f; // of the units: its flag is shown
	float strength = 0.0f;
	float organisation = 0.0f;
	int32_t count = 0; // of regiments or ships
};

struct plate_contents {
	plate_units left; // the only ones when there is no battle
	plate_units right;
	unit_group group = unit_group::other;
	bool at_sea = false;
	bool exiled = false;
};

// The parts of a plate that react to the mouse do all the same
template<class part_type>
class plate_button : public part_type {
public:
	void button_action(sys::state& state) noexcept override {
		send(state, this->parent, toggle_unit_grid{ false });
	}
	void button_shift_action(sys::state& state) noexcept override {
		send(state, this->parent, toggle_unit_grid{ true });
	}
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		populate_unit_tooltip(state, contents, retrieve<dcon::province_id>(state, this->parent));
	}
};

class plate_unit_background : public plate_button<button_element_base> {
public:
	void on_update(sys::state& state) noexcept override {
		auto const contents = retrieve<plate_contents*>(state, parent);
		frame = contents->at_sea ? 1 : contents->exiled ? 2 : 0;
	}
};

class plate_color : public image_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		switch(retrieve<plate_contents*>(state, parent)->group) {
		case unit_group::enemy:
			frame = 1;
			break;
		case unit_group::other:
			frame = 2;
			break;
		case unit_group::ally:
			frame = 3;
			break;
		default:
			frame = 0;
			break;
		}
	}
};

template<bool on_the_right>
class plate_strength : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto const contents = retrieve<plate_contents*>(state, parent);
		auto const& units = on_the_right ? contents->right : contents->left;
		// ships, or thousands of soldiers
		auto const soldiers = int32_t(std::round(units.strength * state.defines.pop_size_per_regiment / 1000.0f));
		set_text(state, text::prettify(contents->at_sea ? units.count : std::max(soldiers, 1)));
	}
};

template<bool on_the_right>
class plate_organisation : public vertical_progress_bar {
public:
	void on_update(sys::state& state) noexcept override {
		auto const contents = retrieve<plate_contents*>(state, parent);
		progress = on_the_right ? contents->right.organisation : contents->left.organisation;
	}
};

template<bool on_the_right>
class plate_flag : public plate_button<flag_button> {
public:
	dcon::national_identity_id get_current_nation(sys::state& state) noexcept override {
		auto const contents = retrieve<plate_contents*>(state, parent);
		if(!contents)
			return dcon::national_identity_id{};
		return state.world.nation_get_identity_from_identity_holder(on_the_right ? contents->right.nation : contents->left.nation);
	}
	void on_update(sys::state& state) noexcept override {
		set_current_nation(state, get_current_nation(state));
		auto const contents = retrieve<plate_contents*>(state, parent);
		auto const rebels = on_the_right ? contents->right.rebels : contents->left.rebels;
		if(rebels)
			flag_texture_handle = ogl::get_rebel_flag_handle(state, rebels);
	}
};

// When some of the units of the player are losing soldiers or ships because of where they are
class plate_attrition : public image_element_base {
public:
	bool visible = false;

	void on_update(sys::state& state) noexcept override {
		visible = false;
		auto const prov = retrieve<dcon::province_id>(state, parent);
		if(prov.index() >= state.province_definitions.first_sea_province.index()) {
			for(auto navy : state.world.province_get_navy_location(prov)) {
				if(navy.get_navy().get_controller_from_navy_control() == state.local_player_nation && military::will_recieve_attrition(state, navy.get_navy()))
					visible = true;
			}
		} else {
			for(auto army : state.world.province_get_army_location(prov)) {
				if(army.get_army().get_controller_from_army_control() == state.local_player_nation && military::will_recieve_attrition(state, army.get_army()))
					visible = true;
			}
		}
	}
	void render(sys::state& state, int32_t x, int32_t y) noexcept override {
		if(visible)
			image_element_base::render(state, x, y);
	}
};

class plate_siege_progress : public progress_bar {
public:
	void on_update(sys::state& state) noexcept override {
		progress = state.world.province_get_siege_progress(retrieve<dcon::province_id>(state, parent));
	}
};

class map_plate : public window_element_base {
public:
	element_base* button = nullptr;

	void on_create(sys::state& state) noexcept override {
		window_element_base::on_create(state);
		base_data.flags &= ~uint8_t(element_data::orientation_mask); // the counter says where it goes
		set_visible(state, false);
	}

	std::unique_ptr<element_base> make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept override {
		if(name == "unit_panel_bg") {
			auto ptr = make_element_by_type<plate_unit_background>(state, id);
			button = ptr.get();
			return ptr;
		} else if(name == "combat_panel_bg") {
			auto ptr = make_element_by_type<plate_button<button_element_base>>(state, id);
			button = ptr.get();
			return ptr;
		} else if(name == "unit_panel_color") {
			return make_element_by_type<plate_color>(state, id);
		} else if(name == "unit_strength" || name == "unit_strengthl") {
			return make_element_by_type<plate_strength<false>>(state, id);
		} else if(name == "unit_strengthr") {
			return make_element_by_type<plate_strength<true>>(state, id);
		} else if(name == "unit_panel_org_bar" || name == "unit_panel_org_barl") {
			return make_element_by_type<plate_organisation<false>>(state, id);
		} else if(name == "unit_panel_org_barr") {
			return make_element_by_type<plate_organisation<true>>(state, id);
		} else if(name == "unit_panel_country_flag" || name == "combat_country_flagl") {
			return make_element_by_type<plate_flag<false>>(state, id);
		} else if(name == "combat_country_flagr") {
			return make_element_by_type<plate_flag<true>>(state, id);
		} else if(name == "unit_panel_attr") {
			return make_element_by_type<plate_attrition>(state, id);
		} else if(name == "siege_progress_bar") {
			return make_element_by_type<plate_siege_progress>(state, id);
		} else {
			return nullptr;
		}
	}
};

// Opens the window of the battle, or selects the units with shift
class battle_plate : public map_plate {
public:
	message_result get(sys::state& state, Cyto::Any& payload) noexcept override {
		if(!payload.holds_type<toggle_unit_grid>() || any_cast<toggle_unit_grid>(payload).with_shift)
			return message_result::unseen;

		auto const prov = retrieve<dcon::province_id>(state, parent);
		for(auto b : state.world.province_get_land_battle_location(prov)) {
			land_combat_window* win = static_cast<land_combat_window*>(state.ui_state.army_combat_window);
			win->battle = b.get_battle();
			show(state, win, state.ui_state.naval_combat_window);
			return message_result::consumed;
		}
		for(auto b : state.world.province_get_naval_battle_location(prov)) {
			naval_combat_window* win = static_cast<naval_combat_window*>(state.ui_state.naval_combat_window);
			win->battle = b.get_battle();
			show(state, win, state.ui_state.army_combat_window);
			return message_result::consumed;
		}
		return message_result::consumed;
	}

private:
	static void show(sys::state& state, element_base* battle_window, element_base* other_window) {
		if(battle_window->is_visible()) {
			battle_window->impl_on_update(state);
			return;
		}
		battle_window->set_visible(state, true);
		if(state.ui_state.province_window) {
			state.ui_state.province_window->set_visible(state, false);
			state.set_selected_province(dcon::province_id{});
		}
		if(other_window)
			other_window->set_visible(state, false);
	}
};

/*
class select_army_group_button : public button_element_base {
	void button_action(sys::state& state) noexcept override {
		auto info = retrieve<dcon::automated_army_group_id>(state, parent);
		state.select_army_group(info);
	}

	void on_update(sys::state& state) noexcept override {
		auto info = retrieve<dcon::automated_army_group_id>(state, parent);

		if(state.selected_army_group != nullptr) {
			if(info != nullptr) {
				if(info->hq == state.selected_army_group->hq) {
					frame = 1;
					return;
				}
			}
		}
		frame = 0;
	}
};
*/

class army_group_icon : public window_element_base {
	std::unique_ptr<element_base> make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept override {
		if(name == "frame_bg") {
			return make_element_by_type<select_army_group_button>(state, id);
		} else {
			return nullptr;
		}
	}

	//mouse_probe impl_probe_mouse(sys::state& state, int32_t x, int32_t y, mouse_probe_type type) noexcept override {
	//	return window_element_base::impl_probe_mouse(state, x, y, type);
	//}
	//void impl_render(sys::state& state, int32_t x, int32_t y) noexcept override {
	//	window_element_base::impl_render(state, x, y);
	//}

	message_result get(sys::state& state, Cyto::Any& payload) noexcept override {
		if(payload.holds_type<dcon::automated_army_group_id>()) {
			payload.emplace<dcon::automated_army_group_id>(retrieve<dcon::automated_army_group_id>(state, parent));
			return message_result::consumed;
		}
		return message_result::unseen;
	}
};

class army_group_counter_window : public window_element_base {
public:
	bool populated = false;
	bool visible = true;

	dcon::automated_army_group_id info {};
	
	element_base* main_icon = nullptr;
	dcon::province_id prov;
	outline_color color;

	xy_pair base_size;

	void on_create(sys::state& state) noexcept override {
		window_element_base::on_create(state);
		base_size = window_element_base::base_data.size;
	}

	std::unique_ptr<element_base> make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept override {
		if(name == "main_army_group_icon") {
			auto ptr = make_element_by_type<army_group_icon>(state, id);
			main_icon = ptr.get();
			return ptr;
		} else {
			return nullptr;
		}
	}

	void impl_on_update(sys::state& state) noexcept override {
		on_update(state);

		for(auto& c : children) {
			if(c->is_visible()) {
				c->impl_on_update(state);
			}
		}
	}

	void on_update(sys::state& state) noexcept override {
		populated = false;

		state.world.for_each_automated_army_group([&](dcon::automated_army_group_id item) {
			auto hq = state.world.automated_army_group_get_hq(item);
			if(hq == prov) {
				info = item;
				populated = true;
			}
		});
	}

	void impl_render(sys::state& state, int32_t x, int32_t y) noexcept override {
		if(populated) {
			auto mid_point = state.world.province_get_mid_point(prov);
			auto map_pos = state.map_state.normalize_map_coord(mid_point);
			auto screen_size = glm::vec2{ float(state.x_size / state.user_settings.ui_scale), float(state.y_size / state.user_settings.ui_scale) };
			glm::vec2 screen_pos;
			if(!state.map_state.map_to_screen(state, map_pos, screen_size, screen_pos, { 200.f, 200.f })) {
				visible = false;
				return;
			}
			if(!state.map_state.visible_provinces[province::to_map_id(prov)]) {
				visible = false;
				return;
			}
			visible = true;

			auto new_position = xy_pair{ int16_t(screen_pos.x), int16_t(screen_pos.y) };
			window_element_base::base_data.position = new_position;
			window_element_base::impl_render(state, new_position.x, new_position.y);
		}
	}

	message_result get(sys::state& state, Cyto::Any& payload) noexcept override {
		if(payload.holds_type<dcon::automated_army_group_id>()) {
			if(populated) payload.emplace<dcon::automated_army_group_id>(info);
			return message_result::consumed;
		}
		return message_result::unseen;
	}
};

class unit_counter_window : public window_element_base {
public:
	bool visible = true;
	bool populated = false;

	dcon::province_id prov;
	map_plate* units = nullptr;
	map_plate* battle = nullptr;
	map_plate* siege = nullptr;

	plate_contents contents;

	void on_create(sys::state& state) noexcept override {
		auto const add = [&](std::unique_ptr<map_plate> plate) {
			auto const result = plate.get();
			if(plate)
				add_child_to_front(std::move(plate));
			return result;
		};
		siege = add(make_element_by_type<map_plate>(state, "siege_mapicon"));
		units = add(make_element_by_type<map_plate>(state, "unit_mapicon"));
		battle = add(make_element_by_type<battle_plate>(state, "combat_mapicon"));
	}

	void impl_on_update(sys::state& state) noexcept override {
		on_update(state);
		if(!populated)
			return;

		for(auto& c : children) {
			if(c->is_visible()) {
				c->impl_on_update(state);
			}
		}
	}

	void on_update(sys::state& state) noexcept override {
		contents = plate_contents{};
		contents.at_sea = prov.index() >= state.province_definitions.first_sea_province.index();

		bool const in_battle = find_battle(state);
		if(!in_battle)
			find_units(state);

		populated = contents.left.count > 0 || contents.right.count > 0;
		if(!populated)
			return;
		for(auto side : { &contents.left, &contents.right }) {
			if(side->count > 0)
				side->organisation /= float(side->count);
		}

		// each of them is updated when it appears
		show(state, battle, in_battle);
		show(state, units, !in_battle);
		show(state, siege, !in_battle && state.world.province_get_siege_progress(prov) > 0.0f);
	}

	void impl_render(sys::state& state, int32_t x, int32_t y) noexcept override {
		if(populated) {
			auto mid_point = state.world.province_get_mid_point(prov);
			auto map_pos = state.map_state.normalize_map_coord(mid_point);
			auto screen_size = glm::vec2{ float(state.x_size / state.user_settings.ui_scale), float(state.y_size / state.user_settings.ui_scale) };
			glm::vec2 screen_pos;
			if(!state.map_state.map_to_screen(state, map_pos, screen_size, screen_pos, { 200.f, 200.f })) {
				visible = false;
				return;
			}
			if(!state.map_state.visible_provinces[province::to_map_id(prov)]) {
				visible = false;
				return;
			}
			visible = true;

			// below the feet of the soldiers when they are there
			auto const higher = int16_t(map::are_unit_models_shown(state) ? 0 : 26);
			place(units, -26, int16_t(-10 - higher));
			place(battle, -59, int16_t(-10 - higher));
			place(siege, -34, int16_t(11 - higher));

			auto new_position = xy_pair{ int16_t(screen_pos.x), int16_t(screen_pos.y) };
			window_element_base::base_data.position = new_position;
			window_element_base::impl_render(state, new_position.x, new_position.y);
		}
	}

	message_result get(sys::state& state, Cyto::Any& payload) noexcept override {
		if(payload.holds_type<dcon::province_id>()) {
			payload.emplace<dcon::province_id>(prov);
			return message_result::consumed;
		} else if(payload.holds_type<unit_counter_province>()) {
			payload.emplace<unit_counter_province>(unit_counter_province{ prov });
			return message_result::consumed;
		} else if(payload.holds_type<unit_counter_button>()) {
			auto const plate = battle && battle->is_visible() ? battle : units;
			payload.emplace<unit_counter_button>(unit_counter_button{ visible && populated && plate ? plate->button : nullptr });
			return message_result::consumed;
		} else if(payload.holds_type<plate_contents*>()) {
			payload.emplace<plate_contents*>(&contents);
			return message_result::consumed;
		} else if(payload.holds_type< toggle_unit_grid>()) {
			auto with_shift = any_cast<toggle_unit_grid>(payload).with_shift;

			if(state.ui_state.unit_details_box->for_province == prov && state.ui_state.unit_details_box->is_visible() == true) {
				state.ui_state.unit_details_box->set_visible(state, false);
				if(!with_shift) {
					state.selected_armies.clear();
					state.selected_navies.clear();
				} else {
					if(prov.index() >= state.province_definitions.first_sea_province.index()) {
						for(auto n : state.world.province_get_navy_location(prov)) {
							state.deselect(n.get_navy().id);
						}
					} else {
						for(auto n : state.world.province_get_army_location(prov)) {
							state.deselect(n.get_army().id);
						}
					}
				}
			} else {
				if(!with_shift) {
					state.selected_armies.clear();
					state.selected_navies.clear();
				}

				if(prov.index() >= state.province_definitions.first_sea_province.index()) {
					for(auto n : state.world.province_get_navy_location(prov)) {
						// if(state.world.navy_get_controller_from_navy_control(n.get_navy()) == state.local_player_nation) {
							state.select(n.get_navy().id);
						//  }
					}
				} else {
					for(auto n : state.world.province_get_army_location(prov)) {
						if(!(n.get_army().get_navy_from_army_transport()) /* && n.get_army().get_controller_from_army_control() == state.local_player_nation */) {
							state.select(n.get_army().id);
						}
					}
				}

				// next to what can be seen of the plates
				auto location = get_absolute_non_mirror_location(state, *this);
				if(battle && battle->is_visible()) {
					location.x += int16_t(battle->base_data.position.x - 19);
					location.y += int16_t(battle->base_data.position.y + 18);
					state.ui_state.unit_details_box->open(state, location, ui::xy_pair{ int16_t(157), int16_t(31) }, prov, false);
				} else if(units) {
					bool const with_siege = siege && siege->is_visible();
					location.x += int16_t(units->base_data.position.x - 13);
					location.y += int16_t(units->base_data.position.y + 24);
					state.ui_state.unit_details_box->open(state, location, ui::xy_pair{ int16_t(80), int16_t(with_siege ? 47 : 24) }, prov, false);
				}
			}

			return message_result::consumed;
		}
		return message_result::unseen;
	}

	mouse_probe impl_probe_mouse(sys::state& state, int32_t x, int32_t y, mouse_probe_type type) noexcept override {
		if(visible && populated)
			return window_element_base::impl_probe_mouse(state, x, y, type);
		else
			return mouse_probe{ nullptr, ui::xy_pair{} };
	}

private:
	static void show(sys::state& state, element_base* plate, bool is_visible) {
		if(plate)
			plate->set_visible(state, is_visible);
	}
	static void place(element_base* plate, int16_t x, int16_t y) {
		if(plate)
			plate->base_data.position = xy_pair{ x, y };
	}

	static void add_to_side(sys::state& state, plate_units& side, dcon::army_id army) {
		float strength = 0.0f;
		for(auto m : state.world.army_get_army_membership(army)) {
			strength += m.get_regiment().get_strength();
			side.organisation += m.get_regiment().get_org();
			++side.count;
		}
		side.strength += strength;
		if(strength > side.largest) {
			side.largest = strength;
			side.nation = state.world.army_get_controller_from_army_control(army);
			side.rebels = state.world.army_get_controller_from_army_rebel_control(army);
		}
	}
	static void add_to_side(sys::state& state, plate_units& side, dcon::navy_id navy) {
		float strength = 0.0f;
		for(auto m : state.world.navy_get_navy_membership(navy)) {
			strength += m.get_ship().get_strength();
			side.organisation += m.get_ship().get_org();
			++side.count;
		}
		side.strength += strength;
		if(strength > side.largest) {
			side.largest = strength;
			side.nation = state.world.navy_get_controller_from_navy_control(navy);
		}
	}

	// the side of the player is on the left; when it is somebody else's war, the side that is defending itself
	static bool is_on_the_right(sys::state& state, dcon::war_id war, dcon::nation_id controller) {
		if(!controller)
			return true; // rebels
		return war && military::is_attacker(state, war, controller) != military::is_attacker(state, war, state.local_player_nation);
	}

	// false when there is no battle
	bool find_battle(sys::state& state) {
		for(auto b : state.world.province_get_land_battle_location(prov)) {
			dcon::war_id const war = b.get_battle().get_war_from_land_battle_in_war();
			for(auto p : state.world.land_battle_get_army_battle_participation(b.get_battle())) {
				dcon::army_id const army = p.get_army();
				bool const right = is_on_the_right(state, war, state.world.army_get_controller_from_army_control(army));
				add_to_side(state, right ? contents.right : contents.left, army);
			}
			return true;
		}
		for(auto b : state.world.province_get_naval_battle_location(prov)) {
			dcon::war_id const war = b.get_battle().get_war_from_naval_battle_in_war();
			for(auto p : state.world.naval_battle_get_navy_battle_participation(b.get_battle())) {
				dcon::navy_id const navy = p.get_navy();
				bool const right = is_on_the_right(state, war, state.world.navy_get_controller_from_navy_control(navy));
				add_to_side(state, right ? contents.right : contents.left, navy);
			}
			return true;
		}
		return false;
	}

	template<typename unit_type>
	static unit_group find_group(sys::state& state, unit_type unit) {
		auto const commander = military::get_effective_unit_commander(state, unit);
		if(commander && commander == state.local_player_nation)
			return state.is_selected(unit) ? unit_group::selected : unit_group::own;
		if(!commander || military::are_at_war(state, commander, state.local_player_nation))
			return unit_group::enemy;
		if(military::are_allied_in_war(state, commander, state.local_player_nation))
			return unit_group::ally;
		return unit_group::other;
	}

	void find_units(sys::state& state) {
		if(contents.at_sea) {
			for(auto location : state.world.province_get_navy_location(prov))
				contents.group = std::min(contents.group, find_group(state, location.get_navy().id));
			for(auto location : state.world.province_get_navy_location(prov)) {
				if(find_group(state, location.get_navy().id) == contents.group)
					add_to_side(state, contents.left, location.get_navy().id);
			}
			return;
		}

		contents.exiled = true;
		for(auto location : state.world.province_get_army_location(prov)) {
			if(!location.get_army().get_navy_from_army_transport())
				contents.group = std::min(contents.group, find_group(state, location.get_army().id));
		}
		for(auto location : state.world.province_get_army_location(prov)) {
			if(!location.get_army().get_navy_from_army_transport() && find_group(state, location.get_army().id) == contents.group) {
				add_to_side(state, contents.left, location.get_army().id);
				contents.exiled = contents.exiled && location.get_army().get_black_flag();
			}
		}
	}
};

class map_pv_rail_dots : public image_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto p = retrieve<dcon::province_id>(state, parent);
		frame = 6 - state.world.province_get_building_level(p, uint8_t(economy::province_building_type::railroad));
	}
};
class map_pv_fort_dots : public image_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto p = retrieve<dcon::province_id>(state, parent);
		frame = 6 - state.world.province_get_building_level(p, uint8_t(economy::province_building_type::fort));
	}
};

class map_pv_bank : public image_element_base {
public:
	sys::date last_update;
	char cached_level = 0;

	void render(sys::state& state, int32_t x, int32_t y) noexcept override {
		if(last_update != state.ui_date) {
			cached_level = '0' + state.world.province_get_building_level(retrieve<dcon::province_id>(state, parent), uint8_t(economy::province_building_type::bank));
			last_update = state.ui_date;
		}
		image_element_base::render(state, x, y);
		ogl::color3f color{ 0.f, 0.f, 0.f };
		//ogl::render_text(state, &cached_level, 1, ogl::color_modification::none, float(x + 16 + 1.0f), float(y + 1.0f), color, 1);
	}
};

class map_pv_university : public image_element_base {
public:
	sys::date last_update;
	char cached_level = 0;

	void render(sys::state& state, int32_t x, int32_t y) noexcept override {
		if(last_update != state.ui_date) {
			cached_level = '0' + state.world.province_get_building_level(retrieve<dcon::province_id>(state, parent), uint8_t(economy::province_building_type::university));
			last_update = state.ui_date;
		}
		image_element_base::render(state, x, y);
		ogl::color3f color{ 0.f, 0.f, 0.f };
		//ogl::render_text(state, &cached_level, 1, ogl::color_modification::none, float(x + 16 + 1.0f), float(y + 1.0f), color, 1);
	}
};

class province_details_container : public window_element_base {
public:
	
	dcon::province_id prov;
	sys::date last_update;
	bool visible = false;
	
	element_base* capital_icon = nullptr;
	element_base* rails_icon = nullptr;
	element_base* rails_dots = nullptr;
	element_base* fort_icon = nullptr;
	element_base* fort_dots = nullptr;
	element_base* bank_icon = nullptr;
	element_base* unv_icon = nullptr;

	std::unique_ptr<element_base> make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept override {
		if(name == "capital_icon") {
			auto ptr = make_element_by_type<image_element_base>(state, id);
			capital_icon = ptr.get();
			return ptr;
		} else if(name == "rail_icon") {
			auto ptr = make_element_by_type<image_element_base>(state, id);
			rails_icon = ptr.get();
			return ptr;
		} else if(name == "rail_dots") {
			auto ptr = make_element_by_type<map_pv_rail_dots>(state, id);
			rails_dots = ptr.get();
			return ptr;
		} else if(name == "fort_icon") {
			auto ptr = make_element_by_type<image_element_base>(state, id);
			fort_icon = ptr.get();
			return ptr;
		} else if(name == "fort_dots") {
			auto ptr = make_element_by_type<map_pv_fort_dots>(state, id);
			fort_dots = ptr.get();
			return ptr;
		} else if(name == "bank_icon") {
			auto ptr = make_element_by_type<map_pv_bank>(state, id);
			bank_icon = ptr.get();
			return ptr;
		} else if(name == "university_icon") {
			auto ptr = make_element_by_type<map_pv_university>(state, id);
			unv_icon = ptr.get();
			return ptr;
		} else {
			return nullptr;
		}
	}

	void impl_on_update(sys::state& state) noexcept override {
		if(!visible)
			return;
		if(last_update && state.ui_date == last_update)
			return;

		last_update = state.ui_date;
		on_update(state);

		for(auto& c : children) {
			if(c->is_visible()) {
				c->impl_on_update(state);
			}
		}
	}

	void on_update(sys::state& state) noexcept override {
		int32_t rows = 0;
		if(state.world.nation_get_capital(state.world.province_get_nation_from_province_ownership(prov)) == prov) {
			capital_icon->set_visible(state, true);
			++rows;
		} else {
			capital_icon->set_visible(state, false);
		}
		if(state.world.province_get_building_level(prov, uint8_t(economy::province_building_type::railroad)) != 0) {
			++rows;
			rails_icon->set_visible(state, true);
			rails_dots->set_visible(state, true);
		} else {
			rails_icon->set_visible(state, false);
			rails_dots->set_visible(state, false);
		}
		if(state.world.province_get_building_level(prov, uint8_t(economy::province_building_type::fort)) != 0) {
			++rows;
			fort_icon->set_visible(state, true);
			fort_dots->set_visible(state, true);
		} else {
			fort_icon->set_visible(state, false);
			fort_dots->set_visible(state, false);
		}
		if((state.economy_definitions.building_definitions[uint32_t(economy::province_building_type::university)].defined && state.world.province_get_building_level(prov, uint8_t(economy::province_building_type::university)) != 0)
			|| (state.economy_definitions.building_definitions[uint32_t(economy::province_building_type::bank)].defined && state.world.province_get_building_level(prov, uint8_t(economy::province_building_type::bank)) != 0)) {
			++rows;
		} else {
			bank_icon->set_visible(state, false);
			unv_icon->set_visible(state, false);
		}

		auto top = (-16 * rows) / 2;
		if(state.world.nation_get_capital(state.world.province_get_nation_from_province_ownership(prov)) == prov) {
			capital_icon->base_data.position.y = int16_t(top - 2);
			capital_icon->base_data.position.x = int16_t(-10);
			top += 16;
		}
		if(state.world.province_get_building_level(prov, uint8_t(economy::province_building_type::railroad)) != 0) {
			rails_icon->base_data.position.y = int16_t(top );
			rails_dots->base_data.position.y = int16_t(top);
			int32_t total_width = 18 + 2 + 3 + 4 * state.world.province_get_building_level(prov, uint8_t(economy::province_building_type::railroad));
			rails_icon->base_data.position.x = int16_t(-total_width / 2);
			rails_dots->base_data.position.x = int16_t(20 -total_width / 2);
			top += 16;
		}
		if(state.world.province_get_building_level(prov, uint8_t(economy::province_building_type::fort)) != 0) {
			fort_icon->base_data.position.y = int16_t(top);
			fort_dots->base_data.position.y = int16_t(top);
			int32_t total_width = 18 + 2 + 3 + 4 * state.world.province_get_building_level(prov, uint8_t(economy::province_building_type::fort));
			fort_icon->base_data.position.x = int16_t(-total_width / 2);
			fort_dots->base_data.position.x = int16_t(20 - total_width / 2);
			top += 16;
		}
		if((state.economy_definitions.building_definitions[uint32_t(economy::province_building_type::university)].defined && state.world.province_get_building_level(prov, uint8_t(economy::province_building_type::university)) != 0)
			|| (state.economy_definitions.building_definitions[uint32_t(economy::province_building_type::bank)].defined && state.world.province_get_building_level(prov, uint8_t(economy::province_building_type::bank)) != 0)) {


			if((state.economy_definitions.building_definitions[uint32_t(economy::province_building_type::university)].defined && state.world.province_get_building_level(prov, uint8_t(economy::province_building_type::university)) != 0)
			&& (state.economy_definitions.building_definitions[uint32_t(economy::province_building_type::bank)].defined && state.world.province_get_building_level(prov, uint8_t(economy::province_building_type::bank)) != 0)) {

				unv_icon->base_data.position.y = int16_t(top);
				unv_icon->base_data.position.x = int16_t(0);
				bank_icon->base_data.position.y = int16_t(top);
				bank_icon->base_data.position.x = int16_t(-32);
				bank_icon->set_visible(state, true);
				unv_icon->set_visible(state, true);
			} else if(state.economy_definitions.building_definitions[uint32_t(economy::province_building_type::university)].defined && state.world.province_get_building_level(prov, uint8_t(economy::province_building_type::university)) != 0) {

				unv_icon->base_data.position.y = int16_t(top);
				unv_icon->base_data.position.x = int16_t(-16);
				bank_icon->set_visible(state, false);
				unv_icon->set_visible(state, true);
			} else if(state.economy_definitions.building_definitions[uint32_t(economy::province_building_type::bank)].defined && state.world.province_get_building_level(prov, uint8_t(economy::province_building_type::bank)) != 0) {

				bank_icon->base_data.position.y = int16_t(top);
				bank_icon->base_data.position.x = int16_t(-16);
				bank_icon->set_visible(state, true);
				unv_icon->set_visible(state, false);
			}
		}
	}

	void impl_render(sys::state& state, int32_t x, int32_t y) noexcept override {
		auto mid_point = state.world.province_get_mid_point(prov);
		auto map_pos = state.map_state.normalize_map_coord(mid_point);
		auto screen_size = glm::vec2{ float(state.x_size / state.user_settings.ui_scale), float(state.y_size / state.user_settings.ui_scale) };
		glm::vec2 screen_pos;

		if(!state.map_state.map_to_screen(state, map_pos, screen_size, screen_pos, { 200.f, 200.f })) {
			visible = false;
			return;
		}

		if(screen_pos.x < -32 || screen_pos.y < -32 || screen_pos.x > state.ui_state.root->base_data.size.x + 32 || screen_pos.y > state.ui_state.root->base_data.size.y + 32) {
			visible = false;
			return;
		}
		if(visible == false) {
			visible = true;
			impl_on_update(state);
		}
			

		auto new_position = xy_pair{ int16_t(screen_pos.x), int16_t(screen_pos.y) };
		window_element_base::base_data.position = new_position;

		window_element_base::impl_render(state, new_position.x, new_position.y);
	}

	message_result get(sys::state& state, Cyto::Any& payload) noexcept override {
		if(payload.holds_type<dcon::province_id>()) {
			payload.emplace<dcon::province_id>(prov);
			return message_result::consumed;
		}
		return message_result::unseen;
	}

	mouse_probe impl_probe_mouse(sys::state& state, int32_t x, int32_t y, mouse_probe_type type) noexcept override {
		return mouse_probe{ nullptr, ui::xy_pair{} };
	}
};

class rgo_icon : public image_element_base {
public:
	dcon::province_id content{};
	void impl_render(sys::state& state, int32_t x, int32_t y) noexcept override {
		auto mid_point = state.world.province_get_mid_point(content);
		auto map_pos = state.map_state.normalize_map_coord(mid_point);
		auto screen_size =
				glm::vec2{float(state.x_size / state.user_settings.ui_scale), float(state.y_size / state.user_settings.ui_scale)};
		glm::vec2 screen_pos;
		if(!state.map_state.map_to_screen(state, map_pos, screen_size, screen_pos, { 200.f, 200.f }))
			return;
		auto new_position = xy_pair{int16_t(screen_pos.x - base_data.size.x / 2), int16_t(screen_pos.y - base_data.size.y / 2)};
		image_element_base::base_data.position = new_position;
		image_element_base::impl_render(state, new_position.x, new_position.y);
	}
	void on_update(sys::state& state) noexcept override {
		auto cid = state.world.province_get_rgo(content).id;
		frame = int32_t(state.world.commodity_get_icon(cid));
	}
};
} // namespace ui
