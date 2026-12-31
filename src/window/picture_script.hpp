#pragma once

#include <chrono>
#include <cstdint>
#include <fstream>
#include <string>
#include <vector>

#include "dcon_generated.hpp"

namespace sys {
struct state;
}

namespace window {

// Plays the game by itself, without sound and in a window that never appears, to check what it draws:
//
//   Alice.exe <scenario> -pictures <script>
//
// The script has one order on each line. Positions are in pixels of the window.
//
//   size <width> <height>                the size of the window
//   wait <milliseconds>
//   frames <number>                      waits for some frames
//   move <x> <y>                         moves the mouse
//   left <x> <y> [shift|ctrl]            clicks
//   right <x> <y> [shift|ctrl]
//   press <left|right> [shift|ctrl]      the two halves of a click, where the mouse is
//   release <left|right> [shift|ctrl]
//   drag <x> <y>                         moves the mouse with the left button down
//   wheel <clicks>
//   key <code of the key>
//   look <province> <zoom>               the number of the province, or its name with _ in place of the spaces
//   point <province>                     moves the mouse to where the province is drawn
//   battle <number> <zoom>               looks at one of the land battles
//   probe                                reports whether the mouse finds the provinces where they are drawn
//   time <frames> <label>                reports how long a frame takes
//   picture <name>                       writes what is in the window, as <name>.ppm
//
// The pictures go to the folder of the script, and the reports to a file with its name and .log at the end.
class picture_script {
public:
	int32_t size_x = 1920;
	int32_t size_y = 1080;

	explicit picture_script(std::string const& file_name);

	// after each frame, before it is shown; false at the end of the script
	bool step(sys::state& state, float frame_milliseconds);

private:
	std::string folder;
	std::vector<std::vector<std::string>> orders;
	size_t next_order = 0;
	int32_t frames_to_wait = 0;
	std::chrono::steady_clock::time_point wait_until;

	std::string time_label;
	int32_t frames_to_time = 0;
	int32_t timed_frames = 0;
	float total_time = 0.0f;
	float longest_time = 0.0f;

	std::ofstream report;

	dcon::province_id find_province(sys::state& state, std::string name);
	void move_mouse(sys::state& state, int32_t x, int32_t y);
	void look_at(sys::state& state, dcon::province_id province, float zoom);
	void point_at(sys::state& state, dcon::province_id province);
	void probe(sys::state& state);
	void write_picture(sys::state& state, std::string const& name);
};

} // namespace window
