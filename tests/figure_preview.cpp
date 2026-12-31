// Draws the 3D units without the game, to see if they look right and how long they take:
// figure_preview <game folder> <scene.txt> <width> <height> <time> <picture.raw>
//
// The scene has one figure per line: unit, graphical culture, later uniform (0 or 1), at sea (0 or 1), action (0: idle, 1: move, 2: attack), x, y,
// size, turn, phase, number of the flag, first color and second color (three numbers for each). Places and sizes are the ones of map::figure. Other
// lines of the scene:
//   background <red> <green> <blue>
//   flag <file with four bytes for each pixel> <width> <height>
//   angle <of the camera, in radians>
//   ring <x> <y> <radius>
// The picture has four bytes for each pixel and begins with the bottom row.

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <algorithm>
#include <bit>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <sstream>

#include "../src/map/unit_model_files.cpp"
#include "../src/map/unit_figures.cpp"

namespace ogl {
enum {
	SOIL_FLAG_TEXTURE_REPEATS = 4,
};
// the first part of src/graphics/texture.cpp
#include "texture_loader.inc"
} // namespace ogl

namespace {

std::string read_file(std::filesystem::path const& path) {
	std::ifstream file(path, std::ios::binary);
	return std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}

class folder_files final : public map::figure_files {
public:
	explicit folder_files(std::filesystem::path folder) : root(std::move(folder)) { }

	bool read(std::string_view path, std::string& contents) override {
		auto const full = root / std::filesystem::path(path);
		if(!std::filesystem::is_regular_file(full))
			return false;
		contents = read_file(full);
		++files;
		bytes += contents.size();
		return true;
	}
	std::vector<std::string> read_all(std::string_view folder, std::string_view ending) override {
		std::vector<std::string> result;
		for(auto const& entry : std::filesystem::directory_iterator(root / std::filesystem::path(folder))) {
			if(entry.is_regular_file() && unit_files::same_text(entry.path().extension().string(), ending))
				result.push_back(read_file(entry.path()));
		}
		return result;
	}
	uint32_t make_texture(std::string const& contents) override {
		uint32_t width = 0;
		uint32_t height = 0;
		return ogl::SOIL_direct_load_DDS_from_memory(reinterpret_cast<unsigned char const*>(contents.data()), uint32_t(contents.size()), width, height,
			ogl::SOIL_FLAG_TEXTURE_REPEATS);
	}

	size_t files = 0;
	size_t bytes = 0;

private:
	std::filesystem::path root;
};

double milliseconds_since(std::chrono::steady_clock::time_point start) {
	return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
}

bool make_context() {
	WNDCLASSA window_class{};
	window_class.style = CS_OWNDC;
	window_class.lpfnWndProc = DefWindowProcA;
	window_class.hInstance = GetModuleHandleA(nullptr);
	window_class.lpszClassName = "figure_preview";
	RegisterClassA(&window_class);
	auto const window = CreateWindowA("figure_preview", "figure_preview", WS_OVERLAPPEDWINDOW, 0, 0, 64, 64, nullptr, nullptr, window_class.hInstance, nullptr);
	auto const device = window ? GetDC(window) : nullptr;
	if(!device)
		return false;
	PIXELFORMATDESCRIPTOR format{};
	format.nSize = sizeof(format);
	format.nVersion = 1;
	format.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
	format.iPixelType = PFD_TYPE_RGBA;
	format.cColorBits = 32;
	format.cDepthBits = 24;
	if(!SetPixelFormat(device, ChoosePixelFormat(device, &format), &format))
		return false;
	auto const context = wglCreateContext(device);
	return context && wglMakeCurrent(device, context) && glewInit() == GLEW_OK;
}

void show_log(GLenum type, char const* name, char const* source) {
	auto const shader = glCreateShader(type);
	glShaderSource(shader, 1, &source, nullptr);
	glCompileShader(shader);
	GLint result = GL_FALSE;
	glGetShaderiv(shader, GL_COMPILE_STATUS, &result);
	char log[4096] = "";
	glGetShaderInfoLog(shader, GLsizei(sizeof(log)), nullptr, log);
	std::printf("%s: %s %s\n", name, result == GL_TRUE ? "good" : "BAD", log);
}

} // namespace

int main(int count, char** arguments) {
	if(count < 7) {
		std::printf("figure_preview <game folder> <scene.txt> <width> <height> <time> <picture.raw>\n");
		return 2;
	}
	if(!make_context()) {
		std::printf("no OpenGL\n");
		return 1;
	}
	std::printf("%s, %s\n", reinterpret_cast<char const*>(glGetString(GL_RENDERER)), reinterpret_cast<char const*>(glGetString(GL_VERSION)));
	show_log(GL_VERTEX_SHADER, "vertex shader", map::vertex_source);
	show_log(GL_FRAGMENT_SHADER, "fragment shader", map::fragment_source);
	show_log(GL_VERTEX_SHADER, "vertex shader of the rings", map::ring_vertex_source);
	show_log(GL_FRAGMENT_SHADER, "fragment shader of the rings", map::ring_fragment_source);

	auto const width = std::atoi(arguments[3]);
	auto const height = std::atoi(arguments[4]);
	auto const time = float(std::atof(arguments[5]));

	folder_files files(arguments[1]);
	map::figure_painter painter;
	map::figure_camera camera;
	camera.aspect = float(width) / float(height);
	std::vector<map::ground_ring> rings;
	std::vector<map::figure> figures;
	std::vector<uint32_t> flags;
	float background[3] = { 0.45f, 0.5f, 0.4f };

	auto const definitions_start = std::chrono::steady_clock::now();
	std::istringstream scene(read_file(arguments[2]));
	for(std::string line; std::getline(scene, line);) {
		std::istringstream words(line);
		std::string unit;
		if(!(words >> unit))
			continue;
		if(unit == "background") {
			words >> background[0] >> background[1] >> background[2];
		} else if(unit == "angle") {
			words >> camera.angle;
		} else if(unit == "ring") {
			map::ground_ring r;
			words >> r.x >> r.y >> r.radius;
			rings.push_back(r);
		} else if(unit == "flag") {
			std::string path;
			int flag_width = 0;
			int flag_height = 0;
			words >> path >> flag_width >> flag_height;
			auto const pixels = read_file(path);
			GLuint texture = 0;
			glGenTextures(1, &texture);
			glBindTexture(GL_TEXTURE_2D, texture);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
			if(pixels.size() == size_t(flag_width) * size_t(flag_height) * 4)
				glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, flag_width, flag_height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
			else
				std::printf("bad flag %s\n", path.c_str());
			flags.push_back(texture);
		} else {
			std::string culture;
			int late = 0;
			int sea = 0;
			int action = 0;
			size_t flag = 0;
			map::figure f;
			words >> culture >> late >> sea >> action >> f.x >> f.y >> f.size >> f.turn >> f.phase >> flag;
			words >> f.first_color[0] >> f.first_color[1] >> f.first_color[2] >> f.second_color[0] >> f.second_color[1] >> f.second_color[2];
			if(!words)
				std::printf("bad line: %s\n", line.c_str());
			f.costume = painter.find_costume(files, unit, culture, late != 0, sea != 0);
			f.action = map::figure_action(action);
			f.flag = flag < flags.size() ? flags[flag] : 0;
			if(f.costume < 0)
				std::printf("nothing for %s of %s\n", unit.c_str(), culture.c_str());
			figures.push_back(f);
		}
	}
	std::printf("definitions: %.1f ms\n", milliseconds_since(definitions_start));

	GLuint framebuffer = 0;
	GLuint surfaces[2] = { 0, 0 };
	glGenFramebuffers(1, &framebuffer);
	glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
	glGenRenderbuffers(2, surfaces);
	glBindRenderbuffer(GL_RENDERBUFFER, surfaces[0]);
	glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, width, height);
	glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, surfaces[0]);
	glBindRenderbuffer(GL_RENDERBUFFER, surfaces[1]);
	glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, width, height);
	glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, surfaces[1]);
	if(glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
		std::printf("bad framebuffer\n");
	glViewport(0, 0, width, height);

	auto const draw = [&](float moment) {
		glClearColor(background[0], background[1], background[2], 1.0f);
		glClear(GL_COLOR_BUFFER_BIT);
		return painter.draw(files, camera, rings, figures, moment, 1.0f);
	};

	int loading_frames = 1;
	double slowest = 0.0;
	auto const loading_start = std::chrono::steady_clock::now();
	for(;; ++loading_frames) {
		auto const start = std::chrono::steady_clock::now();
		bool const complete = draw(time);
		slowest = std::max(slowest, milliseconds_since(start));
		if(complete || loading_frames >= 100000)
			break;
	}
	glFinish();
	std::printf("read: %zu files, %.1f MB, %d frames, %.1f ms, slowest frame %.1f ms\n", files.files, double(files.bytes) / 1e6, loading_frames,
		milliseconds_since(loading_start), slowest);

	constexpr int frames = 60;
	double own_time = 0.0;
	auto const drawing_start = std::chrono::steady_clock::now();
	for(int i = 0; i < frames; ++i) {
		auto const start = std::chrono::steady_clock::now();
		draw(float(i) / 60.0f);
		own_time += milliseconds_since(start);
	}
	glFinish();
	std::printf("%zu figures: %.2f ms for each frame, %.2f of them in this program\n", figures.size(), milliseconds_since(drawing_start) / frames, own_time / frames);

	draw(time);
	std::vector<char> pixels(size_t(width) * size_t(height) * 4);
	glPixelStorei(GL_PACK_ALIGNMENT, 1);
	glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
	std::ofstream(arguments[6], std::ios::binary).write(pixels.data(), std::streamsize(pixels.size()));
	for(auto error = glGetError(); error != GL_NO_ERROR; error = glGetError())
		std::printf("OpenGL error %x\n", error);
	return 0;
}
