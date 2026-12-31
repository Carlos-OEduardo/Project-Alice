#include "unit_figures.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <unordered_map>

#ifndef GLEW_STATIC
#define GLEW_STATIC
#endif
#include "glew.h"

#include "unit_model_files.hpp"

namespace map {

namespace {

constexpr size_t max_bones = 64;
constexpr float reach = 64.0f; // no part of a figure is farther than this from its feet
constexpr float quarter_turn = 1.57079633f;
constexpr float ring_speed = 0.1f; // radians in a second
constexpr auto reading_time = std::chrono::milliseconds(4);

constexpr char const* vertex_source = R"(#version 140
in vec3 vertex_position;
in vec3 vertex_normal;
in vec2 vertex_uv;
in vec2 vertex_bones;
in vec2 vertex_weights;

uniform vec4 bones[192]; // three rows for each of them
uniform vec3 feet;       // seen from the camera: right, up and towards it
uniform float size;      // of one unit of length
uniform vec2 lens;       // how much the camera enlarges to the right and up
uniform vec2 slice;      // the part of the depth buffer that belongs to the figure
uniform vec2 uv_shift;

out vec3 position; // from the feet: right, up and towards the camera
out vec3 normal;
out vec2 uv;

void main() {
	ivec2 first = ivec2(vertex_bones) * 3;
	vec4 row_x = bones[first.x] * vertex_weights.x + bones[first.y] * vertex_weights.y;
	vec4 row_y = bones[first.x + 1] * vertex_weights.x + bones[first.y + 1] * vertex_weights.y;
	vec4 row_z = bones[first.x + 2] * vertex_weights.x + bones[first.y + 2] * vertex_weights.y;

	vec4 p = vec4(vertex_position, 1.0);
	position = vec3(dot(row_x, p), dot(row_y, p), dot(row_z, p));
	normal = vec3(dot(row_x.xyz, vertex_normal), dot(row_y.xyz, vertex_normal), dot(row_z.xyz, vertex_normal));
	uv = vertex_uv + uv_shift;

	vec3 seen = feet + position * size;
	gl_Position = vec4(seen.xy * lens, (slice.x - position.z * slice.y) * -seen.z, -seen.z);
}
)";

constexpr char const* fragment_source = R"(#version 140
in vec3 position;
in vec3 normal;
in vec2 uv;

uniform sampler2D picture;
uniform sampler2D details; // red: how much it shines; green and blue: where the colors of the country go
uniform vec3 first_color;
uniform vec3 second_color;
uniform vec4 lowest; // what is below this height is not seen: the part of a ship that is under water
uniform int kind;    // 0: solid, 1: flag, 2: shadow or smoke
uniform float gamma;

out vec4 result;

void main() {
	if(dot(position, lowest.xyz) < lowest.w)
		discard;

	vec4 color = texture(picture, uv, -1.0);
	if(kind != 2) {
		if(color.a < 0.35)
			discard;

		vec3 n = normalize(normal);
		vec3 light = vec3(-0.5, 0.45, 0.74);
		if(kind == 1) {
			color.rgb *= 0.7 + 0.3 * abs(dot(n, light));
		} else {
			vec4 mask = texture(details, uv, -1.0);
			color.rgb = mix(color.rgb, color.rgb * first_color * mask.g, mask.g);
			color.rgb = mix(color.rgb, color.rgb * second_color * mask.b, mask.b);

			float strength = clamp((dot(n, light) + 0.7) / 1.7, 0.0, 1.0) * 1.75;
			float shine = pow(max(dot(n, normalize(light + vec3(0.0, 0.0, 1.0))), 0.0), 20.0) * mask.r * 1.25;
			color.rgb = color.rgb * strength + vec3(shine);
		}
		color.a = 1.0;
	}
	result = vec4(pow(clamp(color.rgb, 0.0, 1.0), vec3(1.0 / gamma)), color.a);
}
)";

constexpr char const* ring_vertex_source = R"(#version 140
in vec2 corner;

uniform vec3 ring;   // its place on the ground, and its radius
uniform vec2 turned; // the cosine and the sine of an angle
uniform vec4 camera; // the cosine and the sine of its angle, its distance and the shape of the screen

out vec2 uv;

void main() {
	vec2 ground = ring.xy + corner * ring.z;
	vec3 seen = vec3(ground.x, ground.y * camera.x, -camera.z - ground.y * camera.y);
	uv = vec2(0.5 + 0.5 * (corner.x * turned.x - corner.y * turned.y), 0.5 - 0.5 * (corner.x * turned.y + corner.y * turned.x));
	gl_Position = vec4(seen.x * camera.z / camera.w, seen.y * camera.z, 0.0, -seen.z);
}
)";

constexpr char const* ring_fragment_source = R"(#version 140
in vec2 uv;

uniform sampler2D picture; // on black
uniform float gamma;

out vec4 result;

void main() {
	vec3 color = texture(picture, uv, -0.7).rgb;
	float light = max(max(color.r, color.g), color.b);
	if(light < 0.02)
		discard;
	result = vec4(pow(color / light, vec3(1.0 / gamma)), min(light * 1.3, 1.0));
}
)";

enum class progress : uint8_t { waiting, ready, missing };
enum class part_kind : uint8_t { solid, track, flag, shadow, smoke };

struct loaded_picture {
	std::string name;
	bool is_details = false;
	progress state = progress::waiting;
	GLuint texture = 0;
};
struct loaded_animation {
	std::string path;
	progress state = progress::waiting;
	unit_files::animation data;
};
struct loaded_model {
	struct part {
		part_kind kind = part_kind::solid;
		uint32_t first_index = 0;
		uint32_t index_count = 0;
		int32_t picture = -1;
		int32_t details = -1;
	};
	std::string path;
	progress state = progress::waiting;
	unit_files::model data; // without the vertices, which the graphics card has
	std::vector<part> parts;
	GLuint vertex_array = 0;
	GLuint buffers[2] = { 0, 0 };
};

// A costume is made of several models: the body, what it wears and carries, the flag and the shadow
struct piece {
	int32_t model = -1;
	std::array<int32_t, 3> animations{ -1, -1, -1 };
	int32_t holder = -1; // the piece that it is fixed to, always an earlier one
	std::string node;		 // and the place in that piece
	float scale = 1.0f;
};
struct costume {
	std::vector<piece> pieces;
	int32_t body = -1;
	float room_ahead = 0.0f;
	bool at_sea = false;
	bool has_shadow = false;
	bool complete = false; // everything has been read
};

struct pose {
	uint32_t frame = 0;
	std::vector<int32_t> tracks;
	std::vector<unit_files::matrix> nodes;
};

std::string lower_case(std::string_view text) {
	std::string result(text);
	for(auto& c : result) {
		if('A' <= c && c <= 'Z')
			c = char(c - 'A' + 'a');
	}
	return result;
}

// Turns what is up towards the viewer
unit_files::matrix lean_forward(float angle) {
	unit_files::matrix result;
	result.m[1][1] = std::cos(angle);
	result.m[1][2] = -std::sin(angle);
	result.m[2][1] = std::sin(angle);
	result.m[2][2] = std::cos(angle);
	return result;
}
// Turns what is towards the viewer to the right
unit_files::matrix turn_right(float angle) {
	unit_files::matrix result;
	result.m[0][0] = std::cos(angle);
	result.m[0][2] = std::sin(angle);
	result.m[2][0] = -std::sin(angle);
	result.m[2][2] = std::cos(angle);
	return result;
}

GLuint compile(GLenum type, char const* source) {
	auto const shader = glCreateShader(type);
	if(!shader)
		return 0;
	glShaderSource(shader, 1, &source, nullptr);
	glCompileShader(shader);
	GLint result = GL_FALSE;
	glGetShaderiv(shader, GL_COMPILE_STATUS, &result);
	if(result != GL_FALSE)
		return shader;
	glDeleteShader(shader);
	return 0;
}

// 0 when it is not possible
GLuint make_program(char const* vertex_text, char const* fragment_text, std::vector<char const*> const& attributes) {
	auto const vertex_shader = compile(GL_VERTEX_SHADER, vertex_text);
	auto const fragment_shader = compile(GL_FRAGMENT_SHADER, fragment_text);
	auto program = glCreateProgram();
	GLint result = GL_FALSE;
	if(vertex_shader && fragment_shader && program) {
		glAttachShader(program, vertex_shader);
		glAttachShader(program, fragment_shader);
		for(size_t i = 0; i < attributes.size(); ++i)
			glBindAttribLocation(program, GLuint(i), attributes[i]);
		glLinkProgram(program);
		glGetProgramiv(program, GL_LINK_STATUS, &result);
	}
	if(vertex_shader)
		glDeleteShader(vertex_shader);
	if(fragment_shader)
		glDeleteShader(fragment_shader);
	if(result == GL_FALSE && program) {
		glDeleteProgram(program);
		program = 0;
	}
	return program;
}

} // namespace

struct figure_painter::implementation {
	bool definitions_read = false;
	std::vector<unit_files::actor> actors;
	std::unordered_map<std::string, size_t> actor_names;
	std::vector<unit_files::unit_sprite> units;

	std::vector<costume> costumes;
	std::unordered_map<std::string, int32_t> costume_names;

	std::vector<loaded_model> models;
	std::vector<loaded_animation> animations;
	std::vector<loaded_picture> pictures;
	std::unordered_map<std::string, int32_t> file_names; // of the three kinds of files above
	std::unordered_map<uint64_t, pose> poses;

	uint32_t frame = 0;
	float time = 0.0f;
	uint32_t files_read = 0;
	std::chrono::steady_clock::time_point frame_start;

	progress program_state = progress::waiting;
	GLuint program = 0;
	GLint bones_uniform = -1;
	GLint feet_uniform = -1;
	GLint size_uniform = -1;
	GLint lens_uniform = -1;
	GLint slice_uniform = -1;
	GLint uv_shift_uniform = -1;
	GLint first_color_uniform = -1;
	GLint second_color_uniform = -1;
	GLint lowest_uniform = -1;
	GLint kind_uniform = -1;
	GLint gamma_uniform = -1;

	progress ring_state = progress::waiting;
	GLuint ring_program = 0;
	GLuint ring_texture = 0;
	GLuint ring_vertex_array = 0;
	GLuint ring_buffer = 0;
	GLint ring_place_uniform = -1;
	GLint ring_turned_uniform = -1;
	GLint ring_camera_uniform = -1;
	GLint ring_gamma_uniform = -1;

	// for the figure that is being drawn
	std::vector<unit_files::matrix> bases;
	std::vector<std::vector<unit_files::matrix> const*> piece_nodes;
	std::array<float, max_bones * 12> bone_rows{};

	//
	// what the units look like
	//

	void read_definitions(figure_files& files) {
		if(definitions_read)
			return;
		definitions_read = true;
		for(auto const& contents : files.read_all("interface", ".gfx"))
			unit_files::read_actors(contents, actors);
		for(size_t i = 0; i < actors.size(); ++i)
			actor_names.insert_or_assign(lower_case(actors[i].name), i);
		for(auto const& contents : files.read_all("units", ".txt"))
			unit_files::read_unit_sprites(contents, units);
	}

	template<typename T>
	int32_t find_file(std::vector<T>& list, std::string const& key, T&& file) {
		auto const [place, is_new] = file_names.try_emplace(key, int32_t(list.size()));
		if(is_new)
			list.push_back(std::move(file));
		return place->second;
	}
	int32_t find_animation(std::string const& path) {
		if(path.empty())
			return -1;
		loaded_animation a;
		a.path = path;
		return find_file(animations, "animation|" + lower_case(path), std::move(a));
	}
	int32_t find_picture(std::string const& name, bool is_details) {
		if(name.empty())
			return -1;
		loaded_picture p;
		p.name = name;
		p.is_details = is_details;
		return find_file(pictures, (is_details ? "details|" : "picture|") + lower_case(name), std::move(p));
	}

	bool has_actor(std::string const& name) const {
		return actor_names.find(lower_case(name)) != actor_names.end();
	}
	std::string first_of(std::vector<std::string> const& names) const {
		for(auto const& name : names) {
			if(has_actor(name))
				return name;
		}
		return std::string{};
	}

	// the number of the new piece, or -1
	int32_t add_piece(costume& c, std::string const& name, int32_t holder, std::string const& node) {
		auto const found = actor_names.find(lower_case(name));
		if(found == actor_names.end() || c.pieces.size() >= 16)
			return -1;
		auto const& a = actors[found->second];

		piece p;
		loaded_model m;
		m.path = a.model;
		p.model = find_file(models, "model|" + lower_case(a.model), std::move(m));
		auto const& idle = !a.idle.empty() ? a.idle : a.move;
		p.animations[size_t(figure_action::idle)] = find_animation(idle);
		p.animations[size_t(figure_action::move)] = find_animation(!a.move.empty() ? a.move : idle);
		p.animations[size_t(figure_action::attack)] = find_animation(!a.attack.empty() ? a.attack : idle);
		p.holder = holder;
		p.node = node;
		p.scale = a.scale;
		if(lower_case(name).find("shadow") != std::string::npos)
			c.has_shadow = true;

		auto const index = int32_t(c.pieces.size());
		c.pieces.push_back(std::move(p));
		for(auto const& attachment : a.attachments)
			add_piece(c, attachment.actor, index, attachment.node);
		return index;
	}

	costume make_costume(std::string_view unit, std::string const& culture, bool late_uniform, bool at_sea) {
		costume result;
		result.at_sea = at_sea;

		auto const found = std::find_if(units.begin(), units.end(), [&](unit_files::unit_sprite const& u) { return unit_files::same_text(u.unit, unit); });
		std::string const sprite = found != units.end() ? found->sprite : at_sea ? "Frigate" : "Infantry";
		std::string const version = late_uniform ? "2" : "1";
		std::string const usual = at_sea ? "Frigate" : "Infantry"; // for units that nobody made a model for

		std::string body;
		std::string kind;
		for(auto const& other : { sprite, usual }) {
			if(!body.empty())
				break;
			kind = other;
			std::vector<std::string> names;
			for(auto const& country : { culture, std::string("Generic") }) {
				if(late_uniform)
					names.push_back(country + kind + "2");
				names.push_back(country + kind);
			}
			body = first_of(names);
		}
		if(body.empty())
			return result;
		bool const has_mount = found != units.end() && !found->mount.empty();
		// the longest ships, a horse, a man with his gun, a tank
		result.room_ahead = at_sea ? 11.0f : has_mount ? 6.5f : unit_files::same_text(kind, usual) ? 3.5f : 8.0f;

		if(has_mount)
			result.body = add_piece(result, found->mount, -1, std::string{});
		if(result.body >= 0)
			result.body = add_piece(result, body, result.body, found->mount_node);
		else
			result.body = add_piece(result, body, -1, std::string{});

		if(!at_sea) {
			// the names of the original game are not always written in the same way
			std::string const short_culture = culture.size() > 2 && culture.ends_with("GC") ? culture.substr(0, culture.size() - 2) : culture;
			auto const gun = first_of({ culture + "Gun" + version, culture + "Gun1", "GenericGun1" });
			auto const helmet = first_of({ culture + "Helmet" + version, short_culture + "Helmet" + version, culture + "Helmet" + version + "1",
				culture + "Helmet1", short_culture + "Helmet1" });
			add_piece(result, gun, result.body, "GunNode");
			add_piece(result, helmet, result.body, "HelmetNode");
		}
		add_piece(result, found != units.end() && found->floating_flag ? "FlagFloating" : "Flag", -1, std::string{});
		if(!at_sea && !result.has_shadow) {
			// the original game gives one only to those who walk
			if(auto const shadow = add_piece(result, "InfantryShadowblob", -1, std::string{}); shadow >= 0)
				result.pieces[shadow].scale *= 2.0f;
		}
		return result;
	}

	//
	// reading files
	//

	// The first file of each frame can always be read. After that there has to be time left.
	bool may_read() {
		if(files_read > 0 && std::chrono::steady_clock::now() - frame_start > reading_time)
			return false;
		++files_read;
		return true;
	}

	// The following functions give false when the file has to wait for another frame
	bool load(figure_files& files, loaded_animation& a) {
		if(a.state != progress::waiting)
			return true;
		if(!may_read())
			return false;
		std::string contents;
		a.state = files.read(a.path, contents) && unit_files::read_animation(contents, a.data) ? progress::ready : progress::missing;
		return true;
	}

	bool load(figure_files& files, loaded_picture& p) {
		if(p.state != progress::waiting)
			return true;
		if(!may_read())
			return false;
		p.state = progress::missing;
		auto const endings = p.is_details ? std::vector<std::string>{ "specular.dds", "_specular.dds", "spec.dds", ".dds" }
																			: std::vector<std::string>{ "diffuse.dds", "_diffuse.dds", ".dds" };
		for(auto const& ending : endings) {
			std::string contents;
			if(files.read("gfx\\anims\\" + p.name + ending, contents)) {
				p.texture = files.make_texture(contents);
				if(p.texture)
					p.state = progress::ready;
				break;
			}
		}
		return true;
	}

	bool load(figure_files& files, loaded_model& m) {
		if(m.state != progress::waiting)
			return true;
		if(!may_read())
			return false;
		m.state = progress::missing;
		std::string contents;
		if(!files.read(m.path, contents) || !unit_files::read_model(contents, m.data) || m.data.bones.size() > max_bones)
			return true;

		bool const has_skin = std::any_of(m.data.parts.begin(), m.data.parts.end(), [](unit_files::model_part const& part) { return part.node < 0; });
		for(auto const& part : m.data.parts) {
			auto const& material = m.data.materials[part.material];
			loaded_model::part p;
			p.first_index = part.first_index;
			p.index_count = part.index_count;
			if(unit_files::same_text(material.name, "Flag"))
				p.kind = part_kind::flag;
			else if(unit_files::same_text(material.name, "Shadow"))
				p.kind = part_kind::shadow;
			else if(unit_files::same_text(material.name, "Smoke"))
				p.kind = part_kind::smoke;
			else if(unit_files::same_text(material.name, "TexAnim"))
				p.kind = part_kind::track;
			// some soldiers come with a second helmet or gun that nothing holds, and that would stay behind when they move
			if(p.kind == part_kind::solid && has_skin && part.node >= 0 && m.data.nodes[part.node].parent < 0)
				continue;
			if(p.kind != part_kind::flag) // the flags come from the game
				p.picture = find_picture(material.diffuse, false);
			if(p.kind == part_kind::solid || p.kind == part_kind::track)
				p.details = find_picture(material.specular, true);
			m.parts.push_back(p);
		}

		using vertex = unit_files::model_vertex;
		static_assert(sizeof(vertex) == 12 * sizeof(float));
		glGenVertexArrays(1, &m.vertex_array);
		glGenBuffers(2, m.buffers);
		glBindVertexArray(m.vertex_array);
		glBindBuffer(GL_ARRAY_BUFFER, m.buffers[0]);
		glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(m.data.vertices.size() * sizeof(vertex)), m.data.vertices.data(), GL_STATIC_DRAW);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m.buffers[1]);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, GLsizeiptr(m.data.indices.size() * sizeof(uint32_t)), m.data.indices.data(), GL_STATIC_DRAW);
		struct {
			GLint size;
			size_t offset;
		} const attributes[] = { { 3, offsetof(vertex, position) }, { 3, offsetof(vertex, normal) }, { 2, offsetof(vertex, uv) },
			{ 2, offsetof(vertex, bones) }, { 2, offsetof(vertex, weights) } };
		for(GLuint i = 0; i < 5; ++i) {
			glEnableVertexAttribArray(i);
			glVertexAttribPointer(i, attributes[i].size, GL_FLOAT, GL_FALSE, GLsizei(sizeof(vertex)), reinterpret_cast<void const*>(attributes[i].offset));
		}
		glBindVertexArray(0);
		glBindBuffer(GL_ARRAY_BUFFER, 0);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

		m.data.vertices = std::vector<vertex>{};
		m.data.indices = std::vector<uint32_t>{};
		m.state = progress::ready;
		return true;
	}

	// false when a file of the costume has to wait for another frame
	bool prepare(figure_files& files, costume& c) {
		if(c.complete)
			return true;
		for(auto const& p : c.pieces) {
			if(!load(files, models[p.model]))
				return false;
			for(auto a : p.animations) {
				if(a >= 0 && !load(files, animations[a]))
					return false;
			}
			for(auto const& part : models[p.model].parts) {
				if(part.picture >= 0 && !load(files, pictures[part.picture]))
					return false;
				if(part.details >= 0 && !load(files, pictures[part.details]))
					return false;
			}
		}
		c.complete = true;
		return true;
	}

	bool prepare_program() {
		if(program_state != progress::waiting)
			return program_state == progress::ready;
		program_state = progress::missing;

		program = make_program(vertex_source, fragment_source, { "vertex_position", "vertex_normal", "vertex_uv", "vertex_bones", "vertex_weights" });
		if(!program)
			return false;
		program_state = progress::ready;

		bones_uniform = glGetUniformLocation(program, "bones");
		feet_uniform = glGetUniformLocation(program, "feet");
		size_uniform = glGetUniformLocation(program, "size");
		lens_uniform = glGetUniformLocation(program, "lens");
		slice_uniform = glGetUniformLocation(program, "slice");
		uv_shift_uniform = glGetUniformLocation(program, "uv_shift");
		first_color_uniform = glGetUniformLocation(program, "first_color");
		second_color_uniform = glGetUniformLocation(program, "second_color");
		lowest_uniform = glGetUniformLocation(program, "lowest");
		kind_uniform = glGetUniformLocation(program, "kind");
		gamma_uniform = glGetUniformLocation(program, "gamma");
		glUseProgram(program);
		glUniform1i(glGetUniformLocation(program, "picture"), 0);
		glUniform1i(glGetUniformLocation(program, "details"), 1);
		return true;
	}

	bool prepare_ring(figure_files& files) {
		if(ring_state != progress::waiting)
			return ring_state == progress::ready;
		ring_state = progress::missing;

		std::string contents;
		if(files.read("gfx\\test\\selection.dds", contents))
			ring_texture = files.make_texture(contents);
		if(!ring_texture)
			return false;
		ring_program = make_program(ring_vertex_source, ring_fragment_source, { "corner" });
		if(!ring_program)
			return false;
		ring_place_uniform = glGetUniformLocation(ring_program, "ring");
		ring_turned_uniform = glGetUniformLocation(ring_program, "turned");
		ring_camera_uniform = glGetUniformLocation(ring_program, "camera");
		ring_gamma_uniform = glGetUniformLocation(ring_program, "gamma");
		glUseProgram(ring_program);
		glUniform1i(glGetUniformLocation(ring_program, "picture"), 0);

		float const corners[] = { -1.0f, -1.0f, 1.0f, -1.0f, -1.0f, 1.0f, 1.0f, 1.0f };
		glGenVertexArrays(1, &ring_vertex_array);
		glGenBuffers(1, &ring_buffer);
		glBindVertexArray(ring_vertex_array);
		glBindBuffer(GL_ARRAY_BUFFER, ring_buffer);
		glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(sizeof(corners)), corners, GL_STATIC_DRAW);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, GLsizei(2 * sizeof(float)), nullptr);
		glBindVertexArray(0);
		glBindBuffer(GL_ARRAY_BUFFER, 0);
		ring_state = progress::ready;
		return true;
	}

	//
	// drawing
	//

	void draw_rings(figure_files& files, figure_camera const& camera, std::vector<ground_ring> const& rings, float gamma) {
		if(rings.empty() || !prepare_ring(files))
			return;
		glUseProgram(ring_program);
		glUniform4f(ring_camera_uniform, std::cos(camera.angle), std::sin(camera.angle), camera.distance, camera.aspect);
		glUniform2f(ring_turned_uniform, std::cos(ring_speed * time), std::sin(ring_speed * time));
		glUniform1f(ring_gamma_uniform, gamma);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, ring_texture);
		glBindVertexArray(ring_vertex_array);
		glDisable(GL_DEPTH_TEST);
		glDisable(GL_CULL_FACE);
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		for(auto const& r : rings) {
			glUniform3f(ring_place_uniform, r.x, r.y, r.radius);
			glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
		}
		glBindVertexArray(0);
	}

	std::vector<unit_files::matrix> const& find_pose(int32_t model, int32_t animation, float phase) {
		auto const step = uint32_t(std::clamp(phase, 0.0f, 1.0f) * 255.0f);
		auto& result = poses[(uint64_t(uint32_t(model)) << 32) | (uint64_t(uint32_t(animation + 1)) << 8) | uint64_t(step)];
		if(result.frame == frame)
			return result.nodes;
		result.frame = frame;

		auto const& m = models[model].data;
		unit_files::animation const* a = animation >= 0 && animations[animation].state == progress::ready ? &animations[animation].data : nullptr;
		if(a && result.tracks.empty())
			result.tracks = unit_files::match_tracks(m, *a);
		float const now = a && a->duration > 0.0f ? std::fmod(time + phase * a->duration, a->duration) : 0.0f;
		unit_files::find_pose(m, a, result.tracks, now, result.nodes);
		return result.nodes;
	}

	static int32_t pass_of(part_kind kind) {
		return kind == part_kind::shadow ? 0 : kind == part_kind::smoke ? 2 : 1;
	}

	void draw_figure(figure_camera const& camera, figure const& f, float depth, float depth_range) {
		auto const& c = costumes[f.costume];

		// The camera is so high above the ground that it would see little more than helmets. So the figures lean back, and those that are not in the
		// middle of the screen are turned half way towards the camera. Their shadows lie flat on the ground.
		float const feet[3] = { f.x, f.y * std::cos(camera.angle), -camera.distance - f.y * std::sin(camera.angle) };
		float const lean = 0.56f + 0.4f * camera.angle;
		auto const upright = turn_right(0.5f * std::atan(feet[0] / feet[2])) * lean_forward(quarter_turn - lean - 0.5f * std::atan(feet[1] / feet[2]));
		auto const standing = upright * turn_right(f.turn);
		auto const lying = lean_forward(quarter_turn - camera.angle) * turn_right(f.turn);

		bases.assign(c.pieces.size(), unit_files::matrix{});
		piece_nodes.assign(c.pieces.size(), nullptr);
		for(size_t i = 0; i < c.pieces.size(); ++i) {
			auto const& p = c.pieces[i];
			if(models[p.model].state != progress::ready)
				continue;
			if(p.holder >= 0) {
				if(!piece_nodes[p.holder])
					continue;
				auto const node = models[c.pieces[p.holder].model].data.find_node(p.node);
				if(node < 0)
					continue;
				bases[i] = bases[p.holder] * (*piece_nodes[p.holder])[node];
			}
			bases[i] = bases[i] * unit_files::scaling(p.scale, p.scale, p.scale);
			piece_nodes[i] = &find_pose(p.model, p.animations[size_t(f.action)], f.phase);
		}

		glUniform3fv(feet_uniform, 1, feet);
		glUniform1f(size_uniform, f.size);
		glUniform2f(lens_uniform, camera.distance / camera.aspect, camera.distance);
		glUniform2f(slice_uniform, depth, depth_range / reach);
		glUniform3fv(first_color_uniform, 1, f.first_color.data());
		glUniform3fv(second_color_uniform, 1, f.second_color.data());

		for(int32_t pass = 0; pass < 3; ++pass) { // shadows, then what is solid, then smoke
			glUniform4f(lowest_uniform, upright.m[0][1], upright.m[1][1], upright.m[2][1], c.at_sea && pass != 0 ? 0.0f : -reach);
			for(size_t i = 0; i < c.pieces.size(); ++i) {
				if(!piece_nodes[i])
					continue;
				auto const& m = models[c.pieces[i].model];
				if(std::none_of(m.parts.begin(), m.parts.end(), [&](loaded_model::part const& part) { return pass_of(part.kind) == pass; }))
					continue;

				for(size_t j = 0; j < m.data.bones.size(); ++j) {
					auto const& bone = m.data.bones[j];
					auto const rows = (pass == 0 ? lying : standing) * bases[i] * (*piece_nodes[i])[bone.node] * bone.from_rest;
					static_assert(sizeof(rows.m) == 12 * sizeof(float));
					std::memcpy(&bone_rows[j * 12], rows.m, sizeof(rows.m));
				}
				glUniform4fv(bones_uniform, GLsizei(m.data.bones.size() * 3), bone_rows.data());
				glBindVertexArray(m.vertex_array);
				glDepthMask(pass == 1 ? GL_TRUE : GL_FALSE);

				for(auto const& part : m.parts) {
					if(pass_of(part.kind) != pass)
						continue;
					auto const texture = part.kind == part_kind::flag ? f.flag : part.picture >= 0 ? pictures[part.picture].texture : 0;
					if(!texture)
						continue;

					glActiveTexture(GL_TEXTURE1);
					glBindTexture(GL_TEXTURE_2D, part.details >= 0 ? pictures[part.details].texture : 0);
					glActiveTexture(GL_TEXTURE0);
					glBindTexture(GL_TEXTURE_2D, texture);
					glUniform1i(kind_uniform, pass != 1 ? 2 : part.kind == part_kind::flag ? 1 : 0);
					bool const rolls = part.kind == part_kind::track && f.action == figure_action::move;
					glUniform2f(uv_shift_uniform, 0.0f, rolls ? time - std::floor(time) : 0.0f);
					glDrawElements(GL_TRIANGLES, GLsizei(part.index_count), GL_UNSIGNED_INT, reinterpret_cast<void const*>(size_t(part.first_index) * sizeof(uint32_t)));
				}
			}
		}
	}
};

figure_painter::figure_painter() : impl(std::make_unique<implementation>()) { }
figure_painter::~figure_painter() = default;

void figure_painter::read_definitions(figure_files& files) {
	impl->read_definitions(files);
}

float figure_painter::room_ahead(int32_t costume) const {
	return costume >= 0 && size_t(costume) < impl->costumes.size() ? impl->costumes[costume].room_ahead : 0.0f;
}

int32_t figure_painter::find_costume(figure_files& files, std::string_view unit, std::string_view culture, bool late_uniform, bool at_sea) {
	auto const key = lower_case(unit) + '|' + lower_case(culture) + (late_uniform ? "|2" : "|1");
	if(auto const found = impl->costume_names.find(key); found != impl->costume_names.end())
		return found->second;

	impl->read_definitions(files);
	auto made = impl->make_costume(unit, std::string(culture), late_uniform, at_sea);
	int32_t index = -1;
	if(made.body >= 0) {
		index = int32_t(impl->costumes.size());
		impl->costumes.push_back(std::move(made));
	}
	impl->costume_names.insert_or_assign(key, index);
	return index;
}

bool figure_painter::draw(figure_files& files, figure_camera const& camera, std::vector<ground_ring> const& rings, std::vector<figure> const& figures,
		float time, float gamma) {
	++impl->frame;
	impl->time = time;
	impl->files_read = 0;
	impl->frame_start = std::chrono::steady_clock::now();

	impl->draw_rings(files, camera, rings, gamma);

	std::vector<figure const*> ready;
	bool complete = true;
	for(auto const& f : figures) {
		if(f.costume < 0)
			continue;
		if(impl->prepare(files, impl->costumes[f.costume]))
			ready.push_back(&f);
		else
			complete = false;
	}
	if(ready.empty() || !impl->prepare_program())
		return complete;

	glUseProgram(impl->program);
	glUniform1f(impl->gamma_uniform, gamma);
	glDisable(GL_CULL_FACE);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glEnable(GL_DEPTH_TEST);
	glDepthFunc(GL_LEQUAL);
	glDepthMask(GL_TRUE);
	glClearDepth(1.0);
	glClear(GL_DEPTH_BUFFER_BIT);

	// each figure has its own part of the depth buffer, from the back to the front
	float const range = 1.0f / float(ready.size());
	for(size_t i = 0; i < ready.size(); ++i)
		impl->draw_figure(camera, *ready[i], 1.0f - range * float(2 * i + 1), range);

	glDepthMask(GL_TRUE);
	glDepthFunc(GL_LESS);
	glDisable(GL_DEPTH_TEST);
	glBindVertexArray(0);
	glActiveTexture(GL_TEXTURE1);
	glBindTexture(GL_TEXTURE_2D, 0);
	glActiveTexture(GL_TEXTURE0);
	return complete;
}

} // namespace map
