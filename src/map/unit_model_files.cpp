#include "unit_model_files.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstring>

namespace unit_files {

namespace {

// Reads values out of a file in memory. Reading past the end gives zeros and sets "failed".
struct byte_reader {
	char const* position = nullptr;
	char const* end = nullptr;
	bool failed = false;

	byte_reader(std::string_view contents) : position(contents.data()), end(contents.data() + contents.size()) { }

	size_t left() const {
		return size_t(end - position);
	}
	template<typename T>
	T get() {
		T value{};
		if(left() < sizeof(T)) {
			failed = true;
			position = end;
		} else {
			std::memcpy(&value, position, sizeof(T));
			position += sizeof(T);
		}
		return value;
	}
	void skip(size_t count) {
		if(left() < count) {
			failed = true;
			position = end;
		} else {
			position += count;
		}
	}
	std::string text() {
		auto const length = get<uint32_t>();
		if(left() < length) {
			failed = true;
			position = end;
			return std::string{};
		}
		std::string value(position, length);
		position += length;
		return value;
	}
	vector3 position_3d() {
		auto const x = get<float>();
		auto const y = get<float>();
		auto const z = get<float>();
		return vector3{ x, y, z };
	}
	quaternion rotation() {
		auto const x = get<float>();
		auto const y = get<float>();
		auto const z = get<float>();
		auto const w = get<float>();
		return quaternion{ x, y, z, w };
	}
	quaternion packed_rotation() {
		auto const x = get<int16_t>();
		auto const y = get<int16_t>();
		auto const z = get<int16_t>();
		auto const w = get<int16_t>();
		return quaternion{ float(x) / 32767.0f, float(y) / 32767.0f, float(z) / 32767.0f, float(w) / 32767.0f };
	}
	// A count that is followed by that many items of at least the given size. A damaged file can not make the program ask for more memory than the
	// size of the file.
	uint32_t count(size_t item_size) {
		auto const value = get<uint32_t>();
		if(size_t(value) > left() / item_size) {
			failed = true;
			return 0;
		}
		return value;
	}
};

struct chunk_header {
	uint32_t kind = 0;
	uint32_t length = 0;
	uint32_t version = 0;
};

struct raw_mesh {
	struct piece {
		std::vector<uint32_t> indices;
		int32_t material = -1;
	};
	std::vector<vector3> positions;
	std::vector<vector3> normals;
	std::vector<vector2> uvs;
	std::vector<uint32_t> influences; // for each vertex, its range in the skin
	std::vector<piece> pieces;
	int32_t node = -1;
	bool collision = false;
};
struct raw_skin {
	struct influence {
		float weight = 0.0f;
		int32_t node = -1;
	};
	struct range {
		uint32_t first = 0;
		uint32_t count = 0;
	};
	std::vector<influence> influences;
	std::vector<range> ranges;
	int32_t node = -1;
	bool collision = false;
};

constexpr uint8_t diffuse_layer = 2;
constexpr uint8_t specular_layer = 3;

void add_layer(model_material& material, uint8_t kind, std::string&& picture) {
	if(kind == diffuse_layer && material.diffuse.empty())
		material.diffuse = std::move(picture);
	else if(kind == specular_layer && material.specular.empty())
		material.specular = std::move(picture);
}

raw_mesh read_mesh(byte_reader& file) {
	raw_mesh mesh;
	mesh.node = file.get<int32_t>();
	file.skip(sizeof(uint32_t)); // number of ranges in the skin
	auto const vertex_count = file.count(sizeof(vector3));
	file.skip(sizeof(uint32_t)); // number of indices
	auto const piece_count = file.get<uint32_t>();
	auto const layer_count = file.get<uint32_t>();
	mesh.collision = file.get<uint8_t>() != 0;
	file.skip(3);

	for(uint32_t i = 0; i < layer_count && !file.failed; ++i) {
		auto const kind = file.get<uint32_t>();
		auto const item_size = file.get<uint32_t>();
		file.skip(4);

		auto const total_size = size_t(item_size) * size_t(vertex_count);
		byte_reader items = file;
		file.skip(total_size);
		if(file.failed)
			break;

		if(kind == 0 && item_size == sizeof(vector3)) {
			mesh.positions.resize(vertex_count);
			for(auto& v : mesh.positions)
				v = items.position_3d();
		} else if(kind == 1 && item_size == sizeof(vector3)) {
			mesh.normals.resize(vertex_count);
			for(auto& v : mesh.normals)
				v = items.position_3d();
		} else if(kind == 3 && item_size == sizeof(vector2) && mesh.uvs.empty()) {
			mesh.uvs.resize(vertex_count);
			for(auto& v : mesh.uvs) {
				v.x = items.get<float>();
				v.y = items.get<float>();
			}
		} else if(kind == 5 && item_size == sizeof(uint32_t)) {
			mesh.influences.resize(vertex_count);
			for(auto& v : mesh.influences)
				v = items.get<uint32_t>();
		}
	}

	// the indices of each piece start at its own first vertex
	uint32_t first_vertex = 0;
	for(uint32_t i = 0; i < piece_count && !file.failed; ++i) {
		auto const index_count = file.count(sizeof(uint32_t));
		auto const vertices = file.get<uint32_t>();
		auto& piece = mesh.pieces.emplace_back();
		piece.material = file.get<int32_t>();
		auto const bone_count = file.get<uint32_t>();
		piece.indices.resize(index_count);
		for(auto& index : piece.indices)
			index = file.get<uint32_t>() + first_vertex;
		file.skip(size_t(bone_count) * sizeof(uint32_t));
		first_vertex += vertices;
	}
	return mesh;
}

raw_skin read_skin(byte_reader& file, uint32_t version, char const* chunk_end) {
	raw_skin skin;
	skin.node = file.get<int32_t>();
	if(version >= 3)
		file.skip(sizeof(uint32_t)); // number of different bones
	constexpr size_t influence_size = 8;
	auto const influence_count = file.count(influence_size);
	skin.collision = file.get<uint8_t>() != 0;
	file.skip(3);

	skin.influences.resize(influence_count);
	for(auto& v : skin.influences) {
		v.weight = file.get<float>();
		v.node = int32_t(file.get<int16_t>());
		file.skip(2);
	}
	while(!file.failed && file.position + sizeof(raw_skin::range) <= chunk_end) {
		auto& v = skin.ranges.emplace_back();
		v.first = file.get<uint32_t>();
		v.count = file.get<uint32_t>();
	}
	return skin;
}

model_node read_node(byte_reader& file, bool alone) {
	model_node node;
	node.rotation = file.rotation();
	file.skip(sizeof(quaternion)); // rotation of the scale
	node.position = file.position_3d();
	node.scale = file.position_3d();
	file.skip(sizeof(vector3));
	if(alone) { // the older kind of file has one chunk for each node
		file.skip(4);
		node.parent = file.get<int32_t>();
		file.skip(4);
		file.skip(16 * sizeof(float));
	} else {
		file.skip(8);
		node.parent = file.get<int32_t>();
		file.skip(8);
		file.skip(16 * sizeof(float));
		file.skip(sizeof(float));
	}
	node.name = file.text();
	return node;
}

std::vector<matrix> rest_pose(model const& m) {
	std::vector<matrix> result;
	find_pose(m, nullptr, std::vector<int32_t>{}, 0.0f, result);
	return result;
}

// Puts the meshes that can be seen into one list of vertices
void add_mesh(model& result, raw_mesh const& mesh, raw_skin const* skin, std::vector<matrix> const& rest) {
	auto const node_count = int32_t(result.nodes.size());
	if(mesh.positions.empty() || mesh.uvs.empty() || mesh.node < 0 || mesh.node >= node_count)
		return;

	// a node is there twice when it moves a skin and also has a mesh that is fixed to it
	auto const find_bone = [&](int32_t node, matrix const& from_rest) {
		for(size_t i = 0; i < result.bones.size(); ++i) {
			if(result.bones[i].node == node && std::memcmp(&result.bones[i].from_rest, &from_rest, sizeof(matrix)) == 0)
				return float(i);
		}
		result.bones.push_back(model_bone{ node, from_rest });
		return float(result.bones.size() - 1);
	};

	std::vector<float> bone_of_node(result.nodes.size(), -1.0f);
	auto const first_vertex = uint32_t(result.vertices.size());
	bool const follows_skin = skin && !skin->ranges.empty() && mesh.influences.size() == mesh.positions.size();
	float const fixed_bone = follows_skin ? 0.0f : find_bone(mesh.node, matrix{});

	for(size_t i = 0; i < mesh.positions.size(); ++i) {
		auto& v = result.vertices.emplace_back();
		v.position = mesh.positions[i];
		if(i < mesh.normals.size())
			v.normal = mesh.normals[i];
		v.uv = mesh.uvs[i];
		v.bones[0] = fixed_bone;
		v.bones[1] = fixed_bone;

		if(follows_skin && mesh.influences[i] < skin->ranges.size()) {
			// the two strongest influences are enough: no model of the original game has more
			raw_skin::influence best[2];
			auto const range = skin->ranges[mesh.influences[i]];
			for(uint32_t j = 0; j < range.count && size_t(range.first) + j < skin->influences.size(); ++j) {
				auto const& candidate = skin->influences[size_t(range.first) + j];
				if(candidate.node < 0 || candidate.node >= node_count)
					continue;
				if(candidate.weight > best[0].weight) {
					best[1] = best[0];
					best[0] = candidate;
				} else if(candidate.weight > best[1].weight) {
					best[1] = candidate;
				}
			}
			float const total = best[0].weight + best[1].weight;
			for(int32_t j = 0; j < 2; ++j) {
				if(best[j].node < 0) {
					v.weights[j] = 0.0f;
					continue;
				}
				auto& bone = bone_of_node[best[j].node];
				if(bone < 0.0f)
					bone = find_bone(best[j].node, inverse(rest[best[j].node]));
				v.bones[j] = bone;
				v.weights[j] = best[j].weight / total;
			}
		}
	}

	for(auto const& piece : mesh.pieces) {
		// parts without a picture are the ones that nobody was meant to see
		if(piece.material < 0 || piece.material >= int32_t(result.materials.size()) || piece.indices.empty())
			continue;
		auto const& material = result.materials[piece.material];
		if(material.diffuse.empty() || material.name == "initialShadingGroup")
			continue;
		if(std::any_of(piece.indices.begin(), piece.indices.end(), [&](uint32_t index) { return index >= mesh.positions.size(); }))
			continue;

		auto& part = result.parts.emplace_back();
		part.first_index = uint32_t(result.indices.size());
		part.index_count = uint32_t(piece.indices.size());
		part.material = piece.material;
		part.node = follows_skin ? -1 : mesh.node;
		for(auto index : piece.indices)
			result.indices.push_back(first_vertex + index);
	}
}

bool has_start(std::string_view contents, char const* start) {
	return contents.size() >= 8 && std::memcmp(contents.data(), start, 4) == 0;
}

template<typename K, typename V>
V value_at(std::vector<K> const& keys, float time, V const& without_keys, V (*mix)(V const&, V const&, float)) {
	if(keys.empty())
		return without_keys;
	if(time <= keys.front().time)
		return keys.front().value;
	if(time >= keys.back().time)
		return keys.back().value;
	auto const after = std::upper_bound(keys.begin(), keys.end(), time, [](float t, K const& key) { return t < key.time; });
	auto const before = after - 1;
	float const span = after->time - before->time;
	return mix(before->value, after->value, span > 0.0f ? (time - before->time) / span : 0.0f);
}
vector3 mix_vectors(vector3 const& a, vector3 const& b, float t) {
	return vector3{ a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t };
}
quaternion mix_rotations(quaternion const& a, quaternion const& b, float t) {
	float const side = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w < 0.0f ? -t : t;
	float const rest = 1.0f - t;
	return quaternion{ a.x * rest + b.x * side, a.y * rest + b.y * side, a.z * rest + b.z * side, a.w * rest + b.w * side };
}

} // namespace

matrix operator*(matrix const& a, matrix const& b) {
	matrix result;
	for(int32_t i = 0; i < 3; ++i) {
		for(int32_t j = 0; j < 4; ++j)
			result.m[i][j] = a.m[i][0] * b.m[0][j] + a.m[i][1] * b.m[1][j] + a.m[i][2] * b.m[2][j];
		result.m[i][3] += a.m[i][3];
	}
	return result;
}

matrix inverse(matrix const& a) {
	auto const& m = a.m;
	float const c00 = m[1][1] * m[2][2] - m[1][2] * m[2][1];
	float const c01 = m[1][2] * m[2][0] - m[1][0] * m[2][2];
	float const c02 = m[1][0] * m[2][1] - m[1][1] * m[2][0];
	float const determinant = m[0][0] * c00 + m[0][1] * c01 + m[0][2] * c02;
	matrix result;
	if(determinant == 0.0f)
		return result;
	float const f = 1.0f / determinant;
	result.m[0][0] = c00 * f;
	result.m[0][1] = (m[0][2] * m[2][1] - m[0][1] * m[2][2]) * f;
	result.m[0][2] = (m[0][1] * m[1][2] - m[0][2] * m[1][1]) * f;
	result.m[1][0] = c01 * f;
	result.m[1][1] = (m[0][0] * m[2][2] - m[0][2] * m[2][0]) * f;
	result.m[1][2] = (m[0][2] * m[1][0] - m[0][0] * m[1][2]) * f;
	result.m[2][0] = c02 * f;
	result.m[2][1] = (m[0][1] * m[2][0] - m[0][0] * m[2][1]) * f;
	result.m[2][2] = (m[0][0] * m[1][1] - m[0][1] * m[1][0]) * f;
	for(int32_t i = 0; i < 3; ++i)
		result.m[i][3] = -(result.m[i][0] * m[0][3] + result.m[i][1] * m[1][3] + result.m[i][2] * m[2][3]);
	return result;
}

matrix scaling(float x, float y, float z) {
	matrix result;
	result.m[0][0] = x;
	result.m[1][1] = y;
	result.m[2][2] = z;
	return result;
}

matrix placement(quaternion const& rotation, vector3 const& position, vector3 const& scale) {
	float const length = std::sqrt(rotation.x * rotation.x + rotation.y * rotation.y + rotation.z * rotation.z + rotation.w * rotation.w);
	quaternion q;
	if(length > 0.0f)
		q = quaternion{ rotation.x / length, rotation.y / length, rotation.z / length, rotation.w / length };

	matrix result;
	result.m[0][0] = (1.0f - 2.0f * (q.y * q.y + q.z * q.z)) * scale.x;
	result.m[0][1] = 2.0f * (q.x * q.y - q.z * q.w) * scale.y;
	result.m[0][2] = 2.0f * (q.x * q.z + q.y * q.w) * scale.z;
	result.m[0][3] = position.x;
	result.m[1][0] = 2.0f * (q.x * q.y + q.z * q.w) * scale.x;
	result.m[1][1] = (1.0f - 2.0f * (q.x * q.x + q.z * q.z)) * scale.y;
	result.m[1][2] = 2.0f * (q.y * q.z - q.x * q.w) * scale.z;
	result.m[1][3] = position.y;
	result.m[2][0] = 2.0f * (q.x * q.z - q.y * q.w) * scale.x;
	result.m[2][1] = 2.0f * (q.y * q.z + q.x * q.w) * scale.y;
	result.m[2][2] = (1.0f - 2.0f * (q.x * q.x + q.y * q.y)) * scale.z;
	result.m[2][3] = position.z;
	return result;
}

int32_t model::find_node(std::string_view name) const {
	for(size_t i = 0; i < nodes.size(); ++i) {
		if(nodes[i].name == name)
			return int32_t(i);
	}
	return -1;
}

bool read_model(std::string_view contents, model& result) {
	result = model{};
	if(!has_start(contents, "XAC "))
		return false;

	std::vector<raw_mesh> meshes;
	std::vector<raw_skin> skins;
	byte_reader file(contents);
	file.skip(8);

	while(file.left() >= sizeof(chunk_header) && !file.failed) {
		auto const chunk = file.get<chunk_header>();
		auto const chunk_end = file.position + std::min(size_t(chunk.length), file.left());
		bool jump_to_end = true; // the length of some kinds of chunk is wrong in many files; these have to be read to their end

		switch(chunk.kind) {
		case 0:
			result.nodes.push_back(read_node(file, true));
			break;
		case 11: {
			auto const count = file.get<uint32_t>();
			file.skip(sizeof(uint32_t));
			for(uint32_t i = 0; i < count && !file.failed; ++i)
				result.nodes.push_back(read_node(file, false));
			jump_to_end = false;
			break;
		}
		case 1:
			meshes.push_back(read_mesh(file));
			jump_to_end = false;
			break;
		case 2:
			skins.push_back(read_skin(file, chunk.version, chunk_end));
			break;
		case 3: {
			auto& material = result.materials.emplace_back();
			file.skip(20 * sizeof(float));
			file.skip(3);
			auto const layer_count = file.get<uint8_t>();
			material.name = file.text();
			if(chunk.version >= 2) {
				for(uint32_t i = 0; i < layer_count && !file.failed; ++i) {
					file.skip(6 * sizeof(float) + sizeof(int16_t));
					auto const kind = file.get<uint8_t>();
					file.skip(1);
					add_layer(material, kind, file.text());
				}
				jump_to_end = false;
			}
			break;
		}
		case 4: { // the older kind of file has the layers on their own
			file.skip(6 * sizeof(float));
			auto const material = file.get<int16_t>();
			auto const kind = file.get<uint8_t>();
			file.skip(1);
			auto picture = file.text();
			if(material >= 0 && size_t(material) < result.materials.size())
				add_layer(result.materials[material], kind, std::move(picture));
			break;
		}
		default:
			break;
		}

		if(jump_to_end)
			file.position = chunk_end;
	}
	if(file.failed)
		return false;

	for(size_t i = 0; i < result.nodes.size(); ++i) {
		if(result.nodes[i].parent >= int32_t(i))
			result.nodes[i].parent = -1;
	}

	auto const rest = rest_pose(result);
	for(auto const& mesh : meshes) {
		if(mesh.collision)
			continue;
		auto const skin = std::find_if(skins.begin(), skins.end(), [&](raw_skin const& s) { return s.node == mesh.node && !s.collision; });
		add_mesh(result, mesh, skin != skins.end() ? &*skin : nullptr, rest);
	}
	return !result.parts.empty();
}

bool read_animation(std::string_view contents, animation& result) {
	result = animation{};
	if(!has_start(contents, "XSM "))
		return false;

	byte_reader file(contents);
	file.skip(8);
	while(file.left() >= sizeof(chunk_header) && !file.failed) {
		auto const chunk = file.get<chunk_header>();
		bool const is_track = chunk.kind == 200 && chunk.version == 1; // on its own, as one of the files has them
		if(chunk.kind != 202 && !is_track) {
			file.skip(std::min(size_t(chunk.length), file.left()));
			continue;
		}

		bool const packed = chunk.version >= 2;
		auto const read_rotation = [&]() { return packed ? file.packed_rotation() : file.rotation(); };
		size_t const rotation_size = (packed ? 8 : 16) + sizeof(float);

		auto const track_count = is_track ? 1u : file.get<uint32_t>();
		for(uint32_t i = 0; i < track_count && !file.failed; ++i) {
			auto& track = result.tracks.emplace_back();
			track.rotation = read_rotation();
			for(int32_t j = 0; j < 3; ++j)
				(void)read_rotation(); // of the pose in which the model was made, and of the scale
			track.position = file.position_3d();
			track.scale = file.position_3d();
			file.skip(2 * sizeof(vector3));

			auto const position_count = file.get<uint32_t>();
			auto const rotation_count = file.get<uint32_t>();
			auto const scale_count = file.get<uint32_t>();
			auto const scale_rotation_count = file.get<uint32_t>();
			if(!is_track)
				file.skip(sizeof(float));
			track.node = file.text();

			auto const size = (size_t(position_count) + size_t(scale_count)) * sizeof(vector_key)
				+ (size_t(rotation_count) + size_t(scale_rotation_count)) * rotation_size;
			if(size > file.left())
				return false;

			track.positions.resize(position_count);
			for(auto& key : track.positions) {
				key.value = file.position_3d();
				key.time = file.get<float>();
			}
			track.rotations.resize(rotation_count);
			for(auto& key : track.rotations) {
				key.value = read_rotation();
				key.time = file.get<float>();
			}
			track.scales.resize(scale_count);
			for(auto& key : track.scales) {
				key.value = file.position_3d();
				key.time = file.get<float>();
			}
			file.skip(size_t(scale_rotation_count) * rotation_size);

			if(!track.positions.empty())
				result.duration = std::max(result.duration, track.positions.back().time);
			if(!track.rotations.empty())
				result.duration = std::max(result.duration, track.rotations.back().time);
			if(!track.scales.empty())
				result.duration = std::max(result.duration, track.scales.back().time);
		}
	}
	return !file.failed && !result.tracks.empty();
}

std::vector<int32_t> match_tracks(model const& m, animation const& a) {
	std::vector<int32_t> result(m.nodes.size(), -1);
	for(size_t i = 0; i < m.nodes.size(); ++i) {
		for(size_t j = 0; j < a.tracks.size(); ++j) {
			if(a.tracks[j].node == m.nodes[i].name)
				result[i] = int32_t(j);
		}
	}
	return result;
}

void find_pose(model const& m, animation const* a, std::vector<int32_t> const& tracks, float time, std::vector<matrix>& result) {
	result.resize(m.nodes.size());
	for(size_t i = 0; i < m.nodes.size(); ++i) {
		auto const& node = m.nodes[i];
		matrix local;
		if(a && i < tracks.size() && tracks[i] >= 0) {
			auto const& track = a->tracks[tracks[i]];
			local = placement(value_at(track.rotations, time, track.rotation, &mix_rotations),
				value_at(track.positions, time, track.position, &mix_vectors), value_at(track.scales, time, track.scale, &mix_vectors));
		} else {
			local = placement(node.rotation, node.position, node.scale);
		}
		result[i] = node.parent >= 0 ? result[node.parent] * local : local;
	}
}

//
// text files
//

namespace {

// "key = value", "key = { ... }" or a value on its own
struct entry {
	std::string_view key;
	std::string_view value;
	std::vector<entry> group;
	bool is_group = false;
};

struct text_reader {
	char const* position = nullptr;
	char const* end = nullptr;

	text_reader(std::string_view contents) : position(contents.data()), end(contents.data() + contents.size()) { }

	static bool is_space(char c) {
		return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\f' || c == ',' || c == ';';
	}
	// Empty at the end of the file. Braces and = come back as they are and quotes are removed.
	std::string_view next(bool& quoted) {
		quoted = false;
		while(position < end) {
			if(is_space(*position)) {
				++position;
			} else if(*position == '#') {
				while(position < end && *position != '\n')
					++position;
			} else {
				break;
			}
		}
		if(position >= end)
			return std::string_view{};

		auto const start = position;
		if(*position == '{' || *position == '}' || *position == '=') {
			++position;
			return std::string_view(start, 1);
		}
		if(*position == '"') {
			quoted = true;
			++position;
			while(position < end && *position != '"' && *position != '\n')
				++position;
			auto const text = std::string_view(start + 1, size_t(position - start - 1));
			if(position < end)
				++position;
			return text;
		}
		while(position < end && !is_space(*position) && *position != '{' && *position != '}' && *position != '=' && *position != '#' && *position != '"')
			++position;
		return std::string_view(start, size_t(position - start));
	}
};

bool is_mark(std::string_view text, bool quoted, char mark) {
	return !quoted && text.size() == 1 && text[0] == mark;
}

std::vector<entry> read_group(text_reader& file, int32_t depth) {
	std::vector<entry> result;
	bool after_equals = false;
	while(true) {
		bool quoted = false;
		auto const text = file.next(quoted);
		if(text.empty() && !quoted)
			return result;
		if(is_mark(text, quoted, '}'))
			return result;
		if(is_mark(text, quoted, '=')) {
			after_equals = !result.empty();
			continue;
		}

		if(is_mark(text, quoted, '{')) {
			auto group = depth < 32 ? read_group(file, depth + 1) : std::vector<entry>{};
			if(!after_equals)
				result.emplace_back();
			result.back().group = std::move(group);
			result.back().is_group = true;
		} else if(after_equals) {
			result.back().value = text;
		} else {
			result.emplace_back();
			result.back().key = text;
		}
		after_equals = false;
	}
}

std::vector<entry> read_text(std::string_view contents) {
	text_reader file(contents);
	std::vector<entry> result;
	// an extra } must not hide the rest of the file
	while(file.position < file.end) {
		auto part = read_group(file, 0);
		for(auto& e : part)
			result.push_back(std::move(e));
	}
	return result;
}

float to_float(std::string_view text) {
	float value = 0.0f;
	bool negative = false;
	size_t i = 0;
	if(i < text.size() && (text[i] == '-' || text[i] == '+')) {
		negative = text[i] == '-';
		++i;
	}
	for(; i < text.size() && '0' <= text[i] && text[i] <= '9'; ++i)
		value = value * 10.0f + float(text[i] - '0');
	if(i < text.size() && text[i] == '.') {
		float place = 0.1f;
		for(++i; i < text.size() && '0' <= text[i] && text[i] <= '9'; ++i) {
			value += place * float(text[i] - '0');
			place *= 0.1f;
		}
	}
	return negative ? -value : value;
}

void read_actor(std::vector<entry> const& group, actor& result) {
	for(auto const& e : group) {
		if(e.is_group) {
			if(same_text(e.key, "attach")) {
				auto& attachment = result.attachments.emplace_back();
				for(auto const& a : e.group) {
					if(same_text(a.key, "name"))
						attachment.actor = a.value;
					else if(same_text(a.key, "node"))
						attachment.node = a.value;
				}
			} else if(same_text(e.key, "animation")) {
				std::string_view name;
				std::string_view file;
				for(auto const& a : e.group) {
					if(same_text(a.key, "name"))
						name = a.value;
					else if(same_text(a.key, "file"))
						file = a.value;
				}
				if(same_text(name, "idle"))
					result.idle = file;
				else if(same_text(name, "move"))
					result.move = file;
				else if(same_text(name, "attack"))
					result.attack = file;
			}
		} else if(same_text(e.key, "name")) {
			result.name = e.value;
		} else if(same_text(e.key, "actorfile")) {
			result.model = e.value;
		} else if(same_text(e.key, "idle")) {
			result.idle = e.value;
		} else if(same_text(e.key, "move")) {
			result.move = e.value;
		} else if(same_text(e.key, "attack")) {
			result.attack = e.value;
		} else if(same_text(e.key, "scale")) {
			result.scale = to_float(e.value);
		}
	}
}

} // namespace

bool same_text(std::string_view a, std::string_view b) {
	auto const lower = [](char c) { return 'A' <= c && c <= 'Z' ? char(c - 'A' + 'a') : c; };
	return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [&](char x, char y) { return lower(x) == lower(y); });
}

void read_actors(std::string_view contents, std::vector<actor>& result) {
	if(contents.find("EMFXActorType") == std::string_view::npos)
		return;
	for(auto const& section : read_text(contents)) {
		for(auto const& e : section.group) {
			if(e.is_group && same_text(e.key, "EMFXActorType")) {
				actor a;
				read_actor(e.group, a);
				if(!a.name.empty() && !a.model.empty())
					result.push_back(std::move(a));
			}
		}
	}
}

void read_unit_sprites(std::string_view contents, std::vector<unit_sprite>& result) {
	for(auto const& e : read_text(contents)) {
		if(!e.is_group)
			continue;
		unit_sprite unit;
		unit.unit = e.key;
		std::string_view replacement;
		for(auto const& a : e.group) {
			if(same_text(a.key, "sprite"))
				unit.sprite = a.value;
			else if(same_text(a.key, "sprite_override"))
				replacement = a.value;
			else if(same_text(a.key, "sprite_mount"))
				unit.mount = a.value;
			else if(same_text(a.key, "sprite_mount_attach_node"))
				unit.mount_node = a.value;
			else if(same_text(a.key, "floating_flag"))
				unit.floating_flag = same_text(a.value, "yes");
		}
		if(!replacement.empty())
			unit.sprite = replacement;
		if(!unit.sprite.empty())
			result.push_back(std::move(unit));
	}
}

void read_country_files(std::string_view contents, std::vector<country_file>& result) {
	for(auto const& e : read_text(contents)) {
		if(!e.is_group && e.key.size() == 3 && !e.value.empty())
			result.push_back(country_file{ std::string(e.key), std::string(e.value) });
	}
}

std::string read_graphical_culture(std::string_view contents) {
	for(auto const& e : read_text(contents)) {
		if(same_text(e.key, "graphical_culture"))
			return std::string(e.value);
	}
	return std::string{};
}

void read_country_uniforms(std::string_view contents, std::vector<country_uniform>& result) {
	for(auto const& e : read_text(contents)) {
		if(!e.is_group || e.key.size() != 3)
			continue;
		auto& uniform = result.emplace_back();
		uniform.tag = e.key;
		for(auto const& a : e.group) {
			int32_t const which = same_text(a.key, "color1") ? 0 : same_text(a.key, "color2") ? 1 : same_text(a.key, "color3") ? 2 : -1;
			if(which >= 0 && a.group.size() >= 3)
				uniform.colors[which] = vector3{ to_float(a.group[0].key) / 255.0f, to_float(a.group[1].key) / 255.0f, to_float(a.group[2].key) / 255.0f };
		}
	}
}

} // namespace unit_files
