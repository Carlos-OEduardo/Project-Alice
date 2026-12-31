#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace map {

// Where the figures get what they need from
class figure_files {
public:
	virtual ~figure_files() = default;
	// false when there is no such file
	virtual bool read(std::string_view path, std::string& contents) = 0;
	// the contents of every file of a folder with the given ending
	virtual std::vector<std::string> read_all(std::string_view folder, std::string_view ending) = 0;
	// a texture for the contents of a .dds file, or 0
	virtual uint32_t make_texture(std::string const& contents) = 0;
};

// The figures stand on the ground, that the camera sees from above. All lengths are in halves of the height of the screen, and places are measured
// to the right and up from the middle of the screen as if the camera looked straight down.
struct figure_camera {
	float aspect = 1.0f;	 // the width of the screen divided by its height
	float distance = 2.4f; // from the middle of the screen
	float angle = 0.0f;		 // how far it leans back from looking straight down, in radians
};

// The mark around a unit that has been selected
struct ground_ring {
	float x = 0.0f;
	float y = 0.0f;
	float radius = 0.1f;
};

enum class figure_action : uint8_t { idle, move, attack };

struct figure {
	int32_t costume = -1;
	figure_action action = figure_action::idle;
	// where the feet are
	float x = 0.0f;
	float y = 0.0f;
	float size = 0.01f; // of each unit of length of the model; a soldier is close to nine units tall
	float turn = 0.0f;	// 0 looks up the screen, and pi / 2 to the left
	float phase = 0.0f; // from 0 to 1, so that neighbors do not move as one
	uint32_t flag = 0;	// a texture
	std::array<float, 3> first_color{ 1.0f, 1.0f, 1.0f };
	std::array<float, 3> second_color{ 1.0f, 1.0f, 1.0f };
};

// Draws the 3D units of the original game. Knows nothing about the state of the game.
class figure_painter {
public:
	figure_painter();
	~figure_painter();
	figure_painter(figure_painter const&) = delete;
	figure_painter& operator=(figure_painter const&) = delete;

	// Reads the lists of what there is, which takes a moment the first time. Finding a costume does it too.
	void read_definitions(figure_files& files);

	// What a unit of a given type looks like in a country with a given graphical culture; -1 when there is nothing to show for it.
	int32_t find_costume(figure_files& files, std::string_view unit, std::string_view culture, bool late_uniform, bool at_sea);
	// the room that a costume needs between its feet and an enemy, in the units of the model
	float room_ahead(int32_t costume) const;

	// The files are read as they become necessary, a few at a time: a figure appears when all that it needs is there. The figures that come first
	// are behind the ones that come later, and the rings are under all of them. False when something is still missing.
	bool draw(figure_files& files, figure_camera const& camera, std::vector<ground_ring> const& rings, std::vector<figure> const& figures, float time,
			float gamma);

private:
	struct implementation;
	std::unique_ptr<implementation> impl;
};

} // namespace map
