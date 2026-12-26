// Basic Nugget Doom launcher with gamepad nav (SDL3 + SDL_Renderer)
#include <SDL3/SDL.h>
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
#include "imgui.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_sdlrenderer3.h"

#include "uwp_iwad.h"

// From Nugget's m_argv.c (C linkage)
extern "C" {
extern int myargc;
extern char **myargv;
int M_CheckParm(const char *check);
}

namespace fs = std::filesystem;
using List = std::vector<std::string>;

// SDL and Nugget expect UTF-8 paths (requires C++20 here)
static std::string ToUtf8(const fs::path &p)
{
	const auto u = p.u8string();
	return std::string(u.begin(), u.end());
}

static fs::path FromUtf8(const std::string &s)
{
	return fs::path(std::u8string(s.begin(), s.end()));
}

static std::string Lower(std::string s)
{
	for (auto &c : s) c = (char)std::tolower((unsigned char)c);
	return s;
}

static bool IsDeh(const std::string &p)
{
	const std::string l = Lower(p);
	return l.ends_with(".deh") || l.ends_with(".bex");
}

static void Scan(const fs::path &root, List &iwads, List &mods)
{
	std::error_code ec;
	fs::recursive_directory_iterator it(root, fs::directory_options::skip_permission_denied, ec), end;
	for (; !ec && it != end; it.increment(ec))
	{
		std::error_code fileError;
		const std::string name = Lower(ToUtf8(it->path().filename()));

		// Nugget loads autoload folders on its own.
		if (it->is_directory(fileError))
		{
			if (name == "autoload") it.disable_recursion_pending();
			continue;
		}
		// The engine's own resource file isn't a mod.
		if (!it->is_regular_file(fileError) || name == "nugget-doom.pk3") continue;

		const std::string path = ToUtf8(it->path());
		const std::string ext = Lower(ToUtf8(it->path().extension()));

		if (ext == ".wad")
		{
			char magic[4] = {};
			std::ifstream(it->path(), std::ios::binary).read(magic, 4);
			(std::string(magic, 4) == "IWAD" ? iwads : mods).push_back(path);
		}
		else if (ext == ".pk3" || ext == ".zip" || ext == ".deh" || ext == ".bex")
			mods.push_back(path);
	}
	std::sort(iwads.begin(), iwads.end());
	std::sort(mods.begin(), mods.end());
}

static void AppendArgs(const List &extra)
{
	char **argv = (char **)std::malloc((myargc + extra.size() + 1) * sizeof(char *));
	if (!argv) return;

	int argc = 0;
	for (; argc < myargc; ++argc) argv[argc] = myargv[argc];
	for (auto &a : extra) argv[argc++] = SDL_strdup(a.c_str());
	argv[argc] = nullptr;

	// The old array is left alone, since we don't know how it was allocated.
	myargv = argv;
	myargc = argc;
}

extern "C" void RunLauncher()
{
	// Respect an explicit command line, including loose (drag and drop) files.
	if (myargc > 1 && myargv[1][0] != '-') return;

	// Show first launch folder picker or get existing value
	const char* dataDir = uwp_GetIWADDir(); 

	const fs::path root = FromUtf8(dataDir);

	// Keep the save file in SDL's pref path, which is always writable.
	std::string saveDir;
	if (char *pref = SDL_GetPrefPath("", "nugget-doom"))
	{
		saveDir = pref;
		SDL_free(pref);
	}
	const fs::path saveFile = FromUtf8(saveDir + "launcher_last.txt");

	List iwads, mods, picked; // picked is in load order
	Scan(root, iwads, mods);

	std::string iwad, line;
	std::ifstream in(saveFile);
	std::getline(in, iwad);
	while (std::getline(in, line))
		if (std::find(mods.begin(), mods.end(), line) != mods.end()) picked.push_back(line);
	in.close();
	if (std::find(iwads.begin(), iwads.end(), iwad) == iwads.end())
		iwad = iwads.empty() ? "" : iwads[0];

	constexpr SDL_InitFlags subsystems = SDL_INIT_VIDEO | SDL_INIT_GAMEPAD;
	if (!SDL_InitSubSystem(subsystems))
	{
		SDL_Log("Launcher: %s", SDL_GetError());
		return;
	}
	SDL_Window *win = SDL_CreateWindow("Launcher", 1280, 720,
		SDL_WINDOW_FULLSCREEN | SDL_WINDOW_HIGH_PIXEL_DENSITY);
	SDL_Renderer *ren = win ? SDL_CreateRenderer(win, nullptr) : nullptr;
	if (!ren)
	{
		SDL_Log("Launcher: %s", SDL_GetError());
		if (win) SDL_DestroyWindow(win);
		SDL_QuitSubSystem(subsystems);
		return;
	}
	SDL_SetRenderVSync(ren, 1);

	ImGui::CreateContext();
	ImGuiIO &io = ImGui::GetIO();
	io.IniFilename = nullptr;
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;

	ImGui_ImplSDL3_InitForSDLRenderer(win, ren);
	ImGui_ImplSDLRenderer3_Init(ren);

	auto label = [&](const std::string &p) { return ToUtf8(FromUtf8(p).lexically_relative(root)); };
	bool launch = false, first = true;

	while (!launch)
	{
		SDL_Event e;
		while (SDL_PollEvent(&e))
		{
			ImGui_ImplSDL3_ProcessEvent(&e);
			if (e.type == SDL_EVENT_QUIT) std::exit(0);
		}
		ImGui_ImplSDLRenderer3_NewFrame();
		ImGui_ImplSDL3_NewFrame();

		const ImVec2 size = io.DisplaySize;
        io.FontGlobalScale = size.y / 540.0f;
		ImGui::NewFrame();

		// inset 5% for TV overscan
		ImGui::SetNextWindowPos(ImVec2(size.x * .05f, size.y * .05f));
		ImGui::SetNextWindowSize(ImVec2(size.x * .9f, size.y * .9f));
		ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
		ImGui::Begin("Nugget Doom", nullptr, ImGuiWindowFlags_NoDecoration);
		ImGui::PopStyleVar();
		ImGui::TextUnformatted("Nugget Doom 6.1    Start: Launch current config   Y: Clear selected mods");

		ImGui::BeginChild("iwads", ImVec2(size.x * .3f, 0), ImGuiChildFlags_Borders | ImGuiChildFlags_NavFlattened);
		ImGui::TextUnformatted("Game");
		for (auto &p : iwads)
		{
			const std::string text = label(p) + "###" + p;
			if (ImGui::Selectable(text.c_str(), p == iwad)) iwad = p;
			if (first && p == iwad) ImGui::SetItemDefaultFocus();
		}
		if (iwads.empty()) ImGui::TextWrapped("No IWADs found in %s", dataDir);
		ImGui::EndChild();
		ImGui::SameLine();

		ImGui::BeginChild("mods", ImVec2(0, 0), ImGuiChildFlags_Borders | ImGuiChildFlags_NavFlattened);
		ImGui::TextUnformatted("Mods");
		for (auto &p : mods)
		{
			auto at = std::find(picked.begin(), picked.end(), p);
			const bool on = at != picked.end();
			std::string text = (on ? "[" + std::to_string(at - picked.begin() + 1) + "] " : "[ ] ")
				+ label(p) + "###" + p;
			if (ImGui::Selectable(text.c_str(), on))
			{
				if (on) picked.erase(at);
				else picked.push_back(p);
			}
		}
		ImGui::EndChild();

		if (!iwads.empty() && ImGui::IsKeyPressed(ImGuiKey_GamepadStart, false)) launch = true;
		else if (ImGui::IsKeyPressed(ImGuiKey_GamepadFaceUp, false)) picked.clear();
		ImGui::End();
		first = false;

		ImGui::Render();
		SDL_SetRenderScale(ren, io.DisplayFramebufferScale.x, io.DisplayFramebufferScale.y);
		SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
		SDL_RenderClear(ren);
		ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), ren);
		SDL_RenderPresent(ren);
	}

	std::ofstream out(saveFile, std::ios::trunc);
	out << iwad << '\n';
	for (auto &p : picked) out << p << '\n';
	out.close();

	// WADs/PK3s go after -file and patches after -deh, each in selection order.
	List args = { "-iwad", iwad }, wads, patches;
	for (auto &p : picked) (IsDeh(p) ? patches : wads).push_back(p);
	if (!wads.empty())
	{
		args.push_back("-file");
		args.insert(args.end(), wads.begin(), wads.end());
	}
	if (!patches.empty())
	{
		args.push_back("-deh");
		args.insert(args.end(), patches.begin(), patches.end());
	}
	AppendArgs(args);

	// Release everything so the engine can create its own window.
	ImGui_ImplSDLRenderer3_Shutdown();
	ImGui_ImplSDL3_Shutdown();
	ImGui::DestroyContext();
	SDL_DestroyRenderer(ren);
	SDL_DestroyWindow(win);
	SDL_QuitSubSystem(subsystems);
}
