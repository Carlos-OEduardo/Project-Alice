#include "unit_models.hpp"

#include <algorithm>
#include <cmath>
#include <unordered_map>
#include <glm/geometric.hpp>

#include "system_state.hpp"
#include "culture.hpp"
#include "map.hpp"
#include "military.hpp"
#include "nations.hpp"
#include "province.hpp"
#include "simple_fs.hpp"
#include "texture.hpp"
#include "unit_figures.hpp"
#include "unit_model_files.hpp"

namespace map {

namespace {

// Measured in the original game: how many pixels of the map there are in each unit of length of a model. A soldier is close to seven pixels tall.
constexpr float map_pixels_per_unit = 0.75f;
// The camera of the original game does not come closer than this, so the units do not get larger than they are there
constexpr float closest_zoom = 52.0f;
constexpr int32_t late_uniform_year = 1870;
constexpr int32_t new_countries_per_frame = 2; // because the files of each of them have to be read

class game_files final : public figure_files {
public:
	explicit game_files(sys::state const& state) : root(simple_fs::get_root(state.common_fs)) { }

	bool read(std::string_view path, std::string& contents) override {
		auto const file = simple_fs::open_file(root, simple_fs::correct_slashes(simple_fs::win1250_to_native(path)));
		if(!file)
			return false;
		auto const view = simple_fs::view_contents(*file);
		contents.assign(view.data, view.file_size);
		return true;
	}

	std::vector<std::string> read_all(std::string_view folder, std::string_view ending) override {
		std::vector<std::string> result;
		auto const directory = simple_fs::open_directory(root, simple_fs::win1250_to_native(folder));
		auto const native_ending = simple_fs::win1250_to_native(ending);
		for(auto const& unopened : simple_fs::list_files(directory, native_ending.c_str())) {
			if(auto const file = simple_fs::open_file(unopened); file) {
				auto const view = simple_fs::view_contents(*file);
				result.emplace_back(view.data, view.file_size);
			}
		}
		return result;
	}

	uint32_t make_texture(std::string const& contents) override {
		uint32_t width = 0;
		uint32_t height = 0;
		return ogl::SOIL_direct_load_DDS_from_memory(reinterpret_cast<unsigned char const*>(contents.data()), uint32_t(contents.size()), width, height,
			ogl::SOIL_FLAG_TEXTURE_REPEATS);
	}

private:
	simple_fs::directory root;
};

enum class battle_side : uint8_t { none, attacker, defender };

struct shown_unit {
	dcon::province_id place;
	dcon::province_id next; // where it is going to
	dcon::national_identity_id country; // none for rebels
	dcon::government_flag_id flag_type;
	dcon::unit_type_id type;
	battle_side side = battle_side::none;
	uint32_t flag = 0;
	int32_t costume = -1;
	bool prepared = false; // the two values above have been found
};

struct candidate {
	shown_unit unit;
	float rank = -1.0f;
};

// what the mouse can find
struct drawn_unit {
	dcon::province_id place;
	// on the screen: what is closer than the radius to the line between the feet and the head belongs to it
	glm::vec2 feet{ 0.0f, 0.0f };
	glm::vec2 head{ 0.0f, 0.0f };
	float radius = 0.0f;
	float distance = 0.0f; // from the camera, squared
};

// how the soldiers of a country are dressed
struct country_look {
	std::string culture;
	std::array<float, 3> first_color{ 1.0f, 1.0f, 1.0f };
	std::array<float, 3> second_color{ 1.0f, 1.0f, 1.0f };
};

} // namespace

struct unit_models::implementation {
	figure_painter painter;
	std::vector<shown_unit> units;
	std::vector<figure> figures;
	std::vector<ground_ring> rings;
	std::vector<drawn_unit> drawn;
	std::vector<float> strengths; // of each type of unit in an army

	bool country_lists_read = false;
	std::vector<unit_files::country_file> country_files;
	std::vector<unit_files::country_uniform> uniforms;
	std::unordered_map<int32_t, country_look> looks;

	country_look const& find_look(sys::state& state, game_files& files, dcon::national_identity_id country) {
		auto const [place, is_new] = looks.try_emplace(country.index());
		auto& look = place->second;
		if(!is_new || !country)
			return look;

		if(!country_lists_read) {
			country_lists_read = true;
			std::string contents;
			if(files.read("common\\countries.txt", contents))
				unit_files::read_country_files(contents, country_files);
			if(files.read("common\\country_colors.txt", contents))
				unit_files::read_country_uniforms(contents, uniforms);
		}

		auto const tag = nations::int_to_tag(state.world.national_identity_get_identifying_int(country));
		for(auto const& file : country_files) {
			std::string contents;
			if(unit_files::same_text(file.tag, tag) && files.read("common\\" + file.path, contents)) {
				look.culture = unit_files::read_graphical_culture(contents);
				break;
			}
		}

		auto const uniform =
			std::find_if(uniforms.begin(), uniforms.end(), [&](unit_files::country_uniform const& u) { return unit_files::same_text(u.tag, tag); });
		if(uniform != uniforms.end()) {
			look.first_color = { uniform->colors[0].x, uniform->colors[0].y, uniform->colors[0].z };
			look.second_color = { uniform->colors[1].x, uniform->colors[1].y, uniform->colors[1].z };
		} else {
			auto const color = ogl::unpack_color(state.world.national_identity_get_color(country));
			look.first_color = { color.r, color.g, color.b };
		}
		return look;
	}

	void start_count(sys::state& state) {
		strengths.assign(state.military_definitions.unit_base_definitions.size(), 0.0f);
	}
	void count(sys::state& state, dcon::unit_type_id type, float strength) {
		if(!type)
			return;
		// warships hide the transports that go with them
		bool const is_transport = state.military_definitions.unit_base_definitions[type].type == military::unit_type::transport;
		strengths[type.index()] += (0.001f + std::max(strength, 0.0f)) * (is_transport ? 0.01f : 1.0f);
	}
	// shows the most common type
	void finish_count(sys::state& state, candidate& result, dcon::nation_id controller) {
		float total = 0.0f;
		size_t best = 0;
		for(size_t i = 0; i < strengths.size(); ++i) {
			total += strengths[i];
			if(strengths[i] > strengths[best])
				best = i;
		}
		if(total <= 0.0f)
			return;
		result.unit.type = dcon::unit_type_id{ dcon::unit_type_id::value_base_t(best) };
		result.rank = total + (controller && controller == state.local_player_nation ? 1000000.0f : 0.0f);
	}

	candidate look_at(sys::state& state, dcon::army_id army) {
		candidate result;
		start_count(state);
		for(auto const membership : state.world.army_get_army_membership(army))
			count(state, membership.get_regiment().get_type(), membership.get_regiment().get_strength());
		auto const controller = state.world.army_get_controller_from_army_control(army);
		finish_count(state, result, controller);
		if(controller) {
			result.unit.country = state.world.nation_get_identity_from_identity_holder(controller);
			result.unit.flag_type = culture::get_current_flag_type(state, controller);
		} else if(auto const faction = state.world.army_get_controller_from_army_rebel_control(army); faction && result.rank >= 0.0f) {
			result.unit.flag = ogl::get_rebel_flag_handle(state, faction);
		}
		if(auto const path = state.world.army_get_path(army); path.size() > 0 && state.world.army_get_arrival_time(army))
			result.unit.next = path[path.size() - 1];
		return result;
	}

	candidate look_at(sys::state& state, dcon::navy_id navy) {
		candidate result;
		start_count(state);
		for(auto const membership : state.world.navy_get_navy_membership(navy))
			count(state, membership.get_ship().get_type(), membership.get_ship().get_strength());
		auto const controller = state.world.navy_get_controller_from_navy_control(navy);
		finish_count(state, result, controller);
		if(controller) {
			result.unit.country = state.world.nation_get_identity_from_identity_holder(controller);
			result.unit.flag_type = culture::get_current_flag_type(state, controller);
		}
		if(auto const path = state.world.navy_get_path(navy); path.size() > 0 && state.world.navy_get_arrival_time(navy))
			result.unit.next = path[path.size() - 1];
		return result;
	}

	static void keep_best(candidate& best, candidate const& other) {
		if(other.rank > best.rank)
			best = other;
	}

	void add(candidate const& chosen, dcon::province_id place, battle_side side) {
		if(chosen.rank < 0.0f)
			return;
		units.push_back(chosen.unit);
		units.back().place = place;
		units.back().side = side;
	}

	// The two sides of a battle, or the most important of the units that are there
	void add_armies(sys::state& state, dcon::province_id place) {
		candidate attacker;
		candidate defender;
		candidate best;
		for(auto const location : state.world.province_get_army_location(place)) {
			auto const army = location.get_army().id;
			if(state.world.army_get_navy_from_army_transport(army))
				continue;
			auto const found = look_at(state, army);
			keep_best(best, found);
			if(state.world.army_get_battle_from_army_battle_participation(army))
				keep_best(military::is_attacker_in_battle(state, army) ? attacker : defender, found);
		}
		if(attacker.rank >= 0.0f && defender.rank >= 0.0f) {
			add(attacker, place, battle_side::attacker);
			add(defender, place, battle_side::defender);
		} else {
			add(best, place, battle_side::none);
		}
	}
	void add_navies(sys::state& state, dcon::province_id place) {
		candidate attacker;
		candidate defender;
		candidate best;
		for(auto const location : state.world.province_get_navy_location(place)) {
			auto const navy = location.get_navy().id;
			auto const found = look_at(state, navy);
			keep_best(best, found);
			if(state.world.navy_get_battle_from_navy_battle_participation(navy))
				keep_best(military::is_attacker_in_battle(state, navy) ? attacker : defender, found);
		}
		if(attacker.rank >= 0.0f && defender.rank >= 0.0f) {
			add(attacker, place, battle_side::attacker);
			add(defender, place, battle_side::defender);
		} else {
			add(best, place, battle_side::none);
		}
	}

	void prepare(sys::state& state, game_files& files, shown_unit& unit, bool at_sea) {
		unit.prepared = true;
		auto const& definition = state.military_definitions.unit_base_definitions[unit.type];
		auto const& look = find_look(state, files, unit.country);
		bool const late_uniform = state.current_date.to_ymd(state.start_date).year >= late_uniform_year;
		unit.costume = painter.find_costume(files, state.to_string_view(definition.name), look.culture, late_uniform, at_sea);
		if(!unit.flag)
			unit.flag = ogl::get_flag_handle(state, unit.country ? unit.country : state.national_definitions.rebel_id, unit.flag_type);
	}
};

bool are_unit_models_shown(sys::state& state) {
	return state.user_settings.render_models && state.map_state.get_zoom() > zoom_very_close;
}

unit_models::unit_models() : impl(std::make_unique<implementation>()) { }
unit_models::~unit_models() = default;

void unit_models::update(sys::state& state) {
	game_files files(state);
	impl->painter.read_definitions(files);

	impl->units.clear();
	auto const first_sea = state.province_definitions.first_sea_province.index();
	for(auto const p : state.world.in_province) {
		auto const place = p.id;
		auto const map_id = size_t(province::to_map_id(place));
		if(map_id >= state.map_state.visible_provinces.size() || !state.map_state.visible_provinces[map_id])
			continue;
		if(place.index() < first_sea)
			impl->add_armies(state, place);
		else
			impl->add_navies(state, place);
	}
}

void unit_models::render(sys::state& state, glm::vec2 screen_size, float zoom, float time) {
	impl->drawn.clear();

	// the counters are not there either in these cases
	auto const mode = state.map_state.active_map_mode;
	if(!state.current_scene.game_in_progress || state.ui_state.ctrl_held_down || mode == map_mode::mode::rgo_output || mode == map_mode::mode::infrastructure
			|| mode == map_mode::mode::naval)
		return;

	bool const with_figures = are_unit_models_shown(state);
	if((!with_figures || impl->units.empty()) && state.selected_armies.empty() && state.selected_navies.empty())
		return;

	figure_camera camera;
	camera.aspect = screen_size.x / screen_size.y;
	camera.distance = camera_distance;
	camera.angle = state.map_state.view_angle();

	auto const tilt = state.map_state.view_tilt();
	// false for what is not on the screen or close to it
	auto const find_place = [&](glm::vec2 on_map, glm::vec2& result) {
		glm::vec2 const area{ 2.0f * camera.aspect, 2.0f };
		if(!state.map_state.map_to_level_screen(state, state.map_state.normalize_map_coord(on_map), area, result))
			return false;
		result = glm::vec2{ result.x - camera.aspect, 1.0f - result.y };
		auto const depth = 1.0f + tilt.y * result.y;
		return depth > 0.2f && std::abs(result.x) < (camera.aspect + 0.4f) * depth && std::abs(tilt.x * result.y) < 1.4f * depth;
	};

	auto const first_sea = state.province_definitions.first_sea_province.index();
	auto const map_width = float(state.map_state.map_data.size_x);
	auto const interface_pixel = 2.0f * state.user_settings.ui_scale / screen_size.y;
	float const size = map_pixels_per_unit * 2.0f * std::min(zoom, closest_zoom) / float(state.map_state.map_data.size_y);

	// Where the camera sees something that is above a place of the ground
	auto const see = [&](glm::vec2 ground, float height) {
		auto const sine = std::sin(camera.angle);
		auto const cosine = std::cos(camera.angle);
		auto const depth = camera.distance + ground.y * sine - height * cosine;
		return glm::vec2{ ground.x, ground.y * cosine + height * sine } * (camera.distance / depth);
	};
	auto const find_distance = [&](float x, float y) {
		return x * x + y * y + 2.0f * camera.distance * std::sin(camera.angle) * y + camera.distance * camera.distance;
	};

	auto& rings = impl->rings;
	rings.clear();
	auto const add_ring = [&](glm::vec2 on_map, bool at_sea) {
		glm::vec2 place{ 0.0f, 0.0f };
		if(!find_place(on_map, place) || std::any_of(rings.begin(), rings.end(), [&](ground_ring const& r) { return r.x == place.x && r.y == place.y; }))
			return;
		// around the feet, and far enough from the counter to be seen
		rings.push_back(ground_ring{ place.x, place.y, std::max((at_sea ? 8.0f : 5.5f) * size, 56.0f * interface_pixel) });
	};
	for(auto const army : state.selected_armies) {
		auto const place = state.world.army_get_location_from_army_location(army);
		if(place && !state.world.army_get_navy_from_army_transport(army))
			add_ring(state.world.province_get_mid_point(place), false);
	}
	for(auto const navy : state.selected_navies) {
		if(auto const place = state.world.navy_get_location_from_navy_location(navy); place)
			add_ring(get_navy_location(state, place), place.index() >= first_sea);
	}

	game_files files(state);
	int32_t new_countries = 0;
	auto& figures = impl->figures;
	figures.clear();
	for(auto& unit : impl->units) {
		if(!with_figures)
			break;
		auto const here = state.world.province_get_mid_point(unit.place);
		glm::vec2 on_ground{ 0.0f, 0.0f };
		if(!find_place(here, on_ground))
			continue;
		bool const at_sea = unit.place.index() >= first_sea;
		if(!unit.prepared) {
			if(impl->looks.find(unit.country.index()) == impl->looks.end() && ++new_countries > new_countries_per_frame)
				continue;
			impl->prepare(state, files, unit, at_sea);
		}
		if(unit.costume < 0)
			continue;

		auto& f = figures.emplace_back();
		f.costume = unit.costume;
		f.flag = unit.flag;
		f.x = on_ground.x;
		f.y = on_ground.y;
		f.size = size;
		f.phase = float(unit.place.index() % 8) / 8.0f;
		auto const& look = impl->find_look(state, files, unit.country);
		f.first_color = look.first_color;
		f.second_color = look.second_color;

		// As in the original game, a man looks at the player, and what is longer also shows its side
		bool const is_man = impl->painter.room_ahead(unit.costume) < 4.0f;
		f.turn = is_man ? 3.14159265f : 2.35619449f;
		if(unit.side != battle_side::none) {
			// face to face
			float const distance = std::max(16.0f * interface_pixel, size * impl->painter.room_ahead(unit.costume));
			f.action = figure_action::attack;
			f.x += unit.side == battle_side::attacker ? -distance : distance;
			f.turn = unit.side == battle_side::attacker ? -1.9f : 1.9f;
		} else if(unit.next) {
			auto const there = put_in_local(state.world.province_get_mid_point(unit.next), here, map_width);
			auto const direction = there - here;
			auto const length = std::sqrt(direction.x * direction.x + direction.y * direction.y);
			glm::vec2 ahead = on_ground;
			if(length > 0.0f)
				find_place(here + direction / length, ahead);
			f.action = figure_action::move;
			if(ahead != on_ground)
				f.turn = std::atan2(on_ground.x - ahead.x, ahead.y - on_ground.y);
		}

		// a soldier, or a ship that can have any direction
		glm::vec2 const feet{ f.x, f.y };
		impl->drawn.push_back(drawn_unit{ unit.place, see(feet, 0.0f), see(feet, (at_sea ? 5.0f : 9.0f) * size),
			(at_sea ? 6.0f : 2.0f) * size / (1.0f + tilt.y * f.y), find_distance(f.x, f.y) });
	}

	// the ones that are closer to the camera are in front
	std::stable_sort(figures.begin(), figures.end(), [&](figure const& a, figure const& b) { return find_distance(a.x, a.y) > find_distance(b.x, b.y); });
	impl->painter.draw(files, camera, rings, figures, time, state.user_settings.gamma);
}

dcon::province_id unit_models::find_units(glm::vec2 place) const {
	drawn_unit const* found = nullptr;
	for(auto const& unit : impl->drawn) {
		auto const body = unit.head - unit.feet;
		auto const from_feet = place - unit.feet;
		auto const along = std::clamp(glm::dot(from_feet, body) / std::max(glm::dot(body, body), 1.0e-9f), 0.0f, 1.0f);
		if(glm::distance(from_feet, body * along) < unit.radius && (!found || unit.distance < found->distance))
			found = &unit;
	}
	return found ? found->place : dcon::province_id{};
}

} // namespace map
