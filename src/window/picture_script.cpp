#include "picture_script.hpp"

#include <algorithm>
#include <cstdlib>
#include <sstream>

#include "map_state.hpp"
#include "opengl_wrapper.hpp"
#include "system_state.hpp"
#include "text.hpp"
#include "window.hpp"

namespace window {

picture_script::picture_script(std::string const& file_name)
	: folder(file_name.substr(0, file_name.find_last_of("/\\") + 1)), report(file_name + ".log") {
	std::ifstream file(file_name);
	for(std::string line; std::getline(file, line); ) {
		std::istringstream stream(line);
		std::vector<std::string> words;
		for(std::string word; stream >> word; )
			words.push_back(word);
		if(words.empty() || words[0][0] == '#')
			continue;

		if(words[0] == "size" && words.size() > 2) {
			size_x = std::max(std::atoi(words[1].c_str()), 1);
			size_y = std::max(std::atoi(words[2].c_str()), 1);
		} else if((words[0] == "left" || words[0] == "right") && words.size() > 2) {
			// the game looks for what is under the mouse once in a frame, so the parts of a click need some frames between them
			auto const modifier = words.size() > 3 ? words[3] : std::string{};
			orders.push_back({ std::string{ "move" }, words[1], words[2] });
			orders.push_back({ std::string{ "press" }, words[0], modifier });
			orders.push_back({ std::string{ "release" }, words[0], modifier });
		} else {
			orders.push_back(std::move(words));
		}
	}
}

bool picture_script::step(sys::state& state, float frame_milliseconds) {
	if(frames_to_time > 0) {
		total_time += frame_milliseconds;
		longest_time = std::max(longest_time, frame_milliseconds);
		if(--frames_to_time == 0)
			report << "time " << time_label << ": " << total_time / float(timed_frames) << " ms a frame, the longest " << longest_time << std::endl;
		return true;
	}
	if(frames_to_wait > 0) {
		--frames_to_wait;
		return true;
	}
	auto const now = std::chrono::steady_clock::now();
	if(now < wait_until)
		return true;
	if(next_order >= orders.size())
		return false;

	auto const& order = orders[next_order++];
	auto const word = [&](size_t i) { return i < order.size() ? order[i] : std::string{}; };
	auto const number = [&](size_t i) { return float(std::atof(word(i).c_str())); };

	auto const none = sys::key_modifiers::modifiers_none;
	auto const modifier = word(2) == "shift" ? sys::key_modifiers::modifiers_shift : word(2) == "ctrl" ? sys::key_modifiers::modifiers_ctrl : none;
	auto const x = state.mouse_x_position;
	auto const y = state.mouse_y_position;

	frames_to_wait = 3;

	if(order[0] == "wait") {
		wait_until = now + std::chrono::milliseconds(int64_t(number(1)));
	} else if(order[0] == "frames") {
		frames_to_wait = int32_t(number(1));
	} else if(order[0] == "move") {
		move_mouse(state, int32_t(number(1)), int32_t(number(2)));
	} else if(order[0] == "drag") {
		state.on_mouse_drag(int32_t(number(1)), int32_t(number(2)), none);
		move_mouse(state, int32_t(number(1)), int32_t(number(2)));
	} else if(order[0] == "press") {
		if(word(1) == "right") {
			state.on_rbutton_down(x, y, modifier);
		} else {
			state.on_lbutton_down(x, y, modifier);
			state.win_ptr->left_mouse_down = true;
		}
	} else if(order[0] == "release") {
		if(word(1) == "right") {
			state.on_rbutton_up(x, y, modifier);
		} else {
			state.on_lbutton_up(x, y, modifier);
			state.win_ptr->left_mouse_down = false;
			state.ui_state.selecting_edit_text = ui::edit_selection_mode::none;
		}
	} else if(order[0] == "wheel") {
		state.on_mouse_wheel(x, y, none, number(1));
	} else if(order[0] == "key") {
		auto const key = sys::virtual_key(int32_t(number(1)));
		state.on_key_down(key, none);
		state.on_key_up(key, none);
	} else if(order[0] == "look") {
		look_at(state, find_province(state, word(1)), number(2));
	} else if(order[0] == "point") {
		point_at(state, find_province(state, word(1)));
	} else if(order[0] == "battle") {
		auto before = int32_t(number(1));
		dcon::province_id found;
		state.world.for_each_land_battle([&](dcon::land_battle_id b) {
			auto const location = state.world.land_battle_get_location_from_land_battle_location(b);
			if(location && before-- == 0)
				found = location;
		});
		look_at(state, found, number(2));
	} else if(order[0] == "probe") {
		probe(state);
	} else if(order[0] == "time") {
		timed_frames = std::max(int32_t(number(1)), 1);
		frames_to_time = timed_frames;
		time_label = word(2);
		total_time = 0.0f;
		longest_time = 0.0f;
	} else if(order[0] == "picture") {
		write_picture(state, word(1));
	} else {
		report << "unknown order: " << order[0] << std::endl;
	}
	return true;
}

dcon::province_id picture_script::find_province(sys::state& state, std::string name) {
	auto const number = std::atoi(name.c_str());
	if(number > 0 && uint32_t(number) <= state.world.province_size())
		return dcon::province_id{ dcon::province_id::value_base_t(number - 1) };

	std::replace(name.begin(), name.end(), '_', ' ');
	dcon::province_id found;
	state.world.for_each_province([&](dcon::province_id p) {
		if(!found && text::produce_simple_string(state, state.world.province_get_name(p)) == name)
			found = p;
	});
	return found;
}

void picture_script::move_mouse(sys::state& state, int32_t x, int32_t y) {
	state.on_mouse_move(x, y, sys::key_modifiers::modifiers_none);
	state.mouse_x_position = x;
	state.mouse_y_position = y;
}

void picture_script::look_at(sys::state& state, dcon::province_id province, float zoom) {
	if(!province) {
		report << "look: no such place" << std::endl;
		return;
	}
	state.map_state.center_map_on_province(state, province);
	state.map_state.zoom_change = 0.0f;
	if(zoom > 0.0f)
		state.map_state.zoom = zoom;
	report << "look: " << text::produce_simple_string(state, state.world.province_get_name(province)) << ", province " << province.index() + 1 << std::endl;
}

void picture_script::point_at(sys::state& state, dcon::province_id province) {
	auto const screen_size = glm::vec2{ float(state.x_size), float(state.y_size) };
	glm::vec2 screen_pos;
	if(!province || !state.map_state.map_to_screen(state, state.map_state.normalize_map_coord(state.world.province_get_mid_point(province)), screen_size, screen_pos, { 0.0f, 0.0f })) {
		report << "point: the place is not on the screen" << std::endl;
		return;
	}
	move_mouse(state, int32_t(screen_pos.x), int32_t(screen_pos.y));
	report << "point: " << text::produce_simple_string(state, state.world.province_get_name(province)) << " at " << state.mouse_x_position << ' ' << state.mouse_y_position << std::endl;
}

void picture_script::probe(sys::state& state) {
	auto const screen_size = glm::vec2{ float(state.x_size), float(state.y_size) };
	int32_t seen = 0;
	int32_t found = 0;
	state.world.for_each_province([&](dcon::province_id p) {
		auto const map_pos = state.map_state.normalize_map_coord(state.world.province_get_mid_point(p));
		glm::vec2 screen_pos;
		if(!state.map_state.map_to_screen(state, map_pos, screen_size, screen_pos, { 0.0f, 0.0f }))
			return;
		++seen;
		if(state.map_state.get_province_under_mouse(state, int32_t(screen_pos.x), int32_t(screen_pos.y), state.x_size, state.y_size) == p)
			++found;
	});
	report << "probe: zoom " << state.map_state.get_zoom() << ", " << found << " of " << seen << " provinces are where they are drawn" << std::endl;
}

void picture_script::write_picture(sys::state& state, std::string const& name) {
	auto const row = size_t(state.x_size) * 3;
	std::vector<char> pixels(row * size_t(state.y_size));

	glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
	glReadBuffer(GL_BACK);
	glPixelStorei(GL_PACK_ALIGNMENT, 1);
	glReadPixels(0, 0, state.x_size, state.y_size, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
	glPixelStorei(GL_PACK_ALIGNMENT, 4);

	std::ofstream file(folder + name + ".ppm", std::ios::binary);
	file << "P6\n" << state.x_size << ' ' << state.y_size << "\n255\n";
	for(int32_t y = state.y_size; y-- > 0; )
		file.write(pixels.data() + size_t(y) * row, std::streamsize(row));

	auto const date = state.current_date.to_ymd(state.start_date);
	report << "picture: " << name << (file ? "" : " (not written)") << ", " << date.year << '.' << date.month << '.' << date.day
		<< ", zoom " << state.map_state.get_zoom() << ", OpenGL error " << glGetError() << std::endl;
}

} // namespace window
