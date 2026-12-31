#pragma once

#include <memory>
#include <glm/vec2.hpp>

namespace sys {
struct state;
}

namespace map {

// The soldiers and ships of the original game, standing on top of the counters of the armies and fleets
class unit_models {
public:
	unit_models();
	~unit_models();
	unit_models(unit_models const&) = delete;
	unit_models& operator=(unit_models const&) = delete;

	// To be called when the state of the game has changed. Everything that is needed to draw is remembered.
	void update(sys::state& state);
	void render(sys::state& state, glm::vec2 screen_size, float zoom, float time);

private:
	struct implementation;
	std::unique_ptr<implementation> impl;
};

} // namespace map
