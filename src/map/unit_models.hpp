#pragma once

#include <memory>
#include <glm/vec2.hpp>
#include "dcon_generated.hpp"

namespace sys {
struct state;
}

namespace map {

// Whether the soldiers and ships of the original game are shown, which depends on an option and on how close the camera is
bool are_unit_models_shown(sys::state& state);

// The soldiers and ships of the original game, and the marks on the ground around the armies and fleets that are selected
class unit_models {
public:
	unit_models();
	~unit_models();
	unit_models(unit_models const&) = delete;
	unit_models& operator=(unit_models const&) = delete;

	// To be called when the state of the game has changed, for the soldiers and ships. Everything that is needed to draw them is remembered.
	void update(sys::state& state);
	void render(sys::state& state, glm::vec2 screen_size, float zoom, float time);
	// The province of the soldiers or ships that were drawn at a place of the screen; of the ones in front when there are several. The place is
	// measured from the middle of the screen, to the right and up, in halves of its height.
	dcon::province_id find_units(glm::vec2 place) const;

private:
	struct implementation;
	std::unique_ptr<implementation> impl;
};

} // namespace map
