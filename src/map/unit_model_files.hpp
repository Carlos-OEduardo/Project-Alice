#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

// Readers for the files that describe the 3D units of the original game. They know nothing about the rest of the program: each of them takes the
// contents of a file and gives back plain data.
namespace unit_files {

struct vector2 {
	float x = 0.0f;
	float y = 0.0f;
};
struct vector3 {
	float x = 0.0f;
	float y = 0.0f;
	float z = 0.0f;
};
struct quaternion {
	float x = 0.0f;
	float y = 0.0f;
	float z = 0.0f;
	float w = 1.0f;
};

// A rotation, scale and displacement, stored by rows. The last row, 0 0 0 1, is not stored.
struct matrix {
	float m[3][4] = { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f } };
};
matrix operator*(matrix const& a, matrix const& b);
matrix inverse(matrix const& a);
matrix scaling(float x, float y, float z);
matrix placement(quaternion const& rotation, vector3 const& position, vector3 const& scale);

//
// models (.xac)
//

struct model_node {
	std::string name;
	quaternion rotation;
	vector3 position;
	vector3 scale{ 1.0f, 1.0f, 1.0f };
	int32_t parent = -1; // always before the node itself
};
struct model_material {
	std::string name;
	std::string diffuse; // names of pictures, without the end of the file name
	std::string specular;
};
struct model_vertex {
	vector3 position;
	vector3 normal;
	vector2 uv;
	float bones[2] = { 0.0f, 0.0f }; // positions in the list of bones of the model
	float weights[2] = { 1.0f, 0.0f };
};
struct model_part {
	uint32_t first_index = 0;
	uint32_t index_count = 0;
	int32_t material = -1;
	int32_t node = -1; // for a mesh that is fixed to a node instead of following the skeleton
};
struct model_bone {
	int32_t node = -1;
	matrix from_rest; // takes a vertex from the pose in which it was modelled to the axes of the node
};
struct model {
	std::vector<model_node> nodes;
	std::vector<model_material> materials;
	std::vector<model_vertex> vertices;
	std::vector<uint32_t> indices;
	std::vector<model_part> parts;
	std::vector<model_bone> bones;

	int32_t find_node(std::string_view name) const;
};
// false when there is nothing that can be drawn in the file
bool read_model(std::string_view contents, model& result);

//
// animations (.xsm)
//

struct vector_key {
	vector3 value;
	float time = 0.0f;
};
struct rotation_key {
	quaternion value;
	float time = 0.0f;
};
struct animation_track {
	std::string node;
	// for a track without keys
	quaternion rotation;
	vector3 position;
	vector3 scale{ 1.0f, 1.0f, 1.0f };

	std::vector<vector_key> positions;
	std::vector<rotation_key> rotations;
	std::vector<vector_key> scales;
};
struct animation {
	std::vector<animation_track> tracks;
	float duration = 0.0f;
};
bool read_animation(std::string_view contents, animation& result);

// the track of each node of the model, or -1
std::vector<int32_t> match_tracks(model const& m, animation const& a);
// where each node is at a given moment; without an animation, where it was when the model was made
void find_pose(model const& m, animation const* a, std::vector<int32_t> const& tracks, float time, std::vector<matrix>& result);

//
// text files
//

struct actor_attachment {
	std::string actor;
	std::string node;
};
struct actor {
	std::string name;
	std::string model;
	std::string idle;
	std::string move;
	std::string attack;
	float scale = 1.0f;
	std::vector<actor_attachment> attachments;
};
void read_actors(std::string_view contents, std::vector<actor>& result); // interface/*.gfx

struct unit_sprite {
	std::string unit;
	std::string sprite;
	std::string mount;
	std::string mount_node;
	bool floating_flag = false;
};
void read_unit_sprites(std::string_view contents, std::vector<unit_sprite>& result); // units/*.txt

struct country_file {
	std::string tag;
	std::string path;
};
void read_country_files(std::string_view contents, std::vector<country_file>& result); // common/countries.txt
std::string read_graphical_culture(std::string_view contents);						   // common/countries/*.txt

struct country_uniform {
	std::string tag;
	vector3 colors[3];
};
void read_country_uniforms(std::string_view contents, std::vector<country_uniform>& result); // common/country_colors.txt

bool same_text(std::string_view a, std::string_view b); // without regard to upper and lower case

} // namespace unit_files
