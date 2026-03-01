/*
 * 	SPDX-FileCopyrightText: 2022 Slant Tech, Dylan Wadler
 * <dwadler@slant.tech>
 *
 * 	SPDX-License-Identifier: GPL-3.0-or-later
 */

/* Need this because C++ sucks */
#include <ui/ui_main.h>
#define restrict __restrict__

#include <GLFW/glfw3.h>
#include <atomic>
#include <cstddef>
#include <ctime>
#include <filesystem>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <imchart.h>
#include <memory>
#include <misc/cpp/imgui_stdlib.h>
#include <nfd.h>
#include <stdio.h>
#include <string>
#include <thread>
#include <time.h>
#include <utils.h>
#include <yder.h>

// #include <plugin_api.h>

#include <settings/settings.h>
#include <ui/ui_main.h>
#include <ui/ui_themes.h>
#include <ui/ui_login.h>

#include <wc-api/wc-api-cpp.h>


#ifdef _WIN32
	#include <windows.h>
	#define sleep(x) Sleep(x)
#else
	#if defined(__APPLE__)
		#include <sysdir.h>
		#include <wordexp.h>
	#endif
	#include <unistd.h>
#endif

/* Font */
#include <boxicons.h>
#include <hack.h>


static void glfw_error_callback(int error, const char* description) {
	y_log_message(Y_LOG_LEVEL_ERROR, "GLFW Error %d: %s", error, description);
}


using namespace std::literals::chrono_literals;
#define DB_REFRESH_SEC (1s)

#define DEFAULT_ROOT_W 1280
#define DEFAULT_ROOT_H 720

/* Variable to continue running */
static std::atomic<bool> run_flag = true;

struct wc_flags_t {
	bool db_connected;
};

// static std::atomic<DataCache **> cache;

static int thread_srv_update(std::shared_ptr<DataCache***>      cache,
                             std::shared_ptr<WCSettings*>       settings,
                             std::shared_ptr<struct wc_flags_t> flags) {

	int sync_count = 0;
	const int DUMP_INTERVAL = 60; /* ~5 minutes at 5s sleep */

	/* Check if database is connected */
	while ( run_flag ) {
		/* Update part quantities */

		if ( **cache != nullptr ) {
			bool is_init = cache_get_status(**cache);
			if ( !is_init ) {
				if ( !init_cache(**cache) ) {
					y_log_message(Y_LOG_LEVEL_WARNING, "Failed to reconnect to server");
				}
				else {
					y_log_message(Y_LOG_LEVEL_INFO, "Reconnected to server");
				}
			}
			else {
				y_log_message(Y_LOG_LEVEL_DEBUG, "Connected to server");
				ConfigFfi* cfg = cache_get_config(**cache);
				if ( cfg != nullptr ) {
					flags->db_connected = api_check_server(cfg);
					if ( flags->db_connected ) {
						/* Update inventory (containers + sensors) */
						cache_update_inv(**cache);
						/* Use incremental changelog sync instead of full cache refreshes.
						 * This holds the write lock only briefly to apply diffs,
						 * avoiding contention with the UI thread. */
						if ( cache_check_sync_needed(**cache) ) {
							y_log_message(Y_LOG_LEVEL_DEBUG, "Start incremental sync");
							if ( !cache_sync_incremental(**cache) ) {
								y_log_message(Y_LOG_LEVEL_WARNING, "Incremental sync failed");
							}
							y_log_message(Y_LOG_LEVEL_DEBUG, "End incremental sync");
						}
					}
					else {
						y_log_message(Y_LOG_LEVEL_INFO, "First connect, full cache update");
						y_log_message(Y_LOG_LEVEL_DEBUG, "Start full cache update");
						cache_update_local(**cache);
						y_log_message(Y_LOG_LEVEL_DEBUG, "End full cache update");
					}
				}
			}
		}

		/* Periodically dump cache to disk */
		if (++sync_count >= DUMP_INTERVAL) {
			std::string cache_path = (*settings)->get_cache_path();
			if (!cache_path.empty()) {
				std::filesystem::path cp(cache_path);
				std::filesystem::create_directories(cp.parent_path());
				cache_dump_to_file(**cache, cache_path.c_str());
			}
			sync_count = 0;
		}

		std::this_thread::sleep_for(5s);
	}
	return 0;
}

static int thread_ui(std::shared_ptr<DataCache***> cache, std::shared_ptr<WCSettings*> settings,
                     std::shared_ptr<struct fonts_t> fonts, GLFWwindow** win,
                     std::shared_ptr<struct wc_flags_t> flags) {

	y_log_message(Y_LOG_LEVEL_INFO, "Start thread_ui");

	GLFWwindow* window = *win;

	/* Setup colors */
	ImVec4 clear_color = ImVec4(0.45f, 0.55f, 0.60f, 1.00f);

	/* Main viewport */
	const ImGuiViewport* main_viewport = ImGui::GetMainViewport();

	/* Getting display width and height */
	int display_w = DEFAULT_ROOT_W, display_h = DEFAULT_ROOT_H;

	bool             bool_root_window  = true;
	ImGuiWindowFlags root_window_flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove
	                                   | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse
	                                   | ImGuiWindowFlags_MenuBar
	                                   | ImGuiWindowFlags_NoScrollbar
	                                   | ImGuiWindowFlags_NoScrollWithMouse
	                                   | ImGuiWindowFlags_NoBringToFrontOnFocus;

	float font_size = 16.0f;

	if ( NFD_Init() != NFD_OKAY ) {
		y_log_message(Y_LOG_LEVEL_ERROR, "Could not iniailize NFD: %s", NFD_GetError());
		run_flag = false;
		return -1;
	}

	/* Main application loop */
	while ( !glfwWindowShouldClose(window) ) {

		/* Poll and handle events */
		glfwPollEvents();

		if ( !run_flag ) {
			y_log_message(Y_LOG_LEVEL_DEBUG, "Quit button pressed");
			glfwSetWindowShouldClose(window, true);
		}
		/* Start ImGui frame */
		ImGui_ImplOpenGL3_NewFrame();
		ImGui_ImplGlfw_NewFrame();
		ImGui::NewFrame();

		/* Setup root window. Keep size dynamic to maximum area */
		ImGui::SetNextWindowPos(ImVec2(main_viewport->WorkPos.x, main_viewport->WorkPos.y));
		ImGui::SetNextWindowSize(ImVec2((float)display_w, (float)display_h));
		ImGui::Begin("Root", &bool_root_window, root_window_flags);

		/* Calculate font size */
		// if( (display_w > 1920) && (display_h > 1080) ) {
		// 	font_size = 16.0f;
		// }
		// else if( (display_w > 800) && (display_h > 600) ) {
		// 	font_size = 1.0f;
		// }
		// else {
		// 	font_size = 14.0f;
		// }
		ImGui::PushFont(NULL, font_size);

		// ImGui::PushFont(fonts->icons);

		/* Window Routing Logic */

		run_flag = root_view(*cache, *settings, *fonts, flags->db_connected);
		ImGui::PopFont();

		ImGui::End();

		/* End Projects view creation */

		/* Rendering section */
		ImGui::Render();
		glfwGetFramebufferSize(window, &display_w, &display_h);
		glViewport(0, 0, display_w, display_h);
		glClearColor(clear_color.x * clear_color.w, clear_color.y * clear_color.w,
		             clear_color.z * clear_color.w, clear_color.w);
		glClear(GL_COLOR_BUFFER_BIT);
		ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

		glfwSwapBuffers(window);
	}



	/* Application cleanup */
	NFD_Quit();
	ImGui_ImplOpenGL3_Shutdown();
	ImGui_ImplGlfw_Shutdown();
	ImGui::DestroyContext();

	glfwDestroyWindow(window);
	glfwTerminate();

	y_log_message(Y_LOG_LEVEL_INFO, "Exit thread_ui");

	/* Force run flag to terminate if the UI exits */
	run_flag = false;

	return 0;
}

int main(int, char**) {

	/* Initialize logging */
	// y_init_logs("warecache", Y_LOG_MODE_FILE, Y_LOG_LEVEL_DEBUG, "./warecache.log",
	// 			"warecache Inventory Management");

	y_init_logs("warecache", Y_LOG_MODE_CONSOLE, Y_LOG_LEVEL_DEBUG, NULL,
	            "warecache Inventory Management: initialization");

	/* Get configuration */
	std::string settings_file = "settings.toml";
	std::string settings_path;
#ifdef _WIN32
	std::string appdata = getenv("APPDATA");
	settings_path       = appdata + "\\warecache\\";
#else
	#if defined(__APPLE__)
	/* MACOS paths — Application Support via sysdir, with tilde expansion */
	char path[PATH_MAX];
	auto state = sysdir_start_search_path_enumeration(SYSDIR_DIRECTORY_APPLICATION_SUPPORT,
	                                                  SYSDIR_DOMAIN_MASK_USER);
	if ( (state = sysdir_get_next_search_path_enumeration(state, path)) ) {
		wordexp_t exp_result;
		if (wordexp(path, &exp_result, 0) == 0) {
			settings_path  = exp_result.we_wordv[0];
			settings_path += "/warecache/";
			wordfree(&exp_result);
		} else {
			y_log_message(Y_LOG_LEVEL_ERROR, "Could not expand settings path. Exiting");
			return -1;
		}
	}
	else {
		y_log_message(Y_LOG_LEVEL_ERROR, "Could not get Application Support directory. Exiting");
		return -1;
	}

	#else
	/*Linux Paths*/
	char* config_home = getenv("XDG_CONFIG_HOME");
	if ( config_home == nullptr ) {
		y_log_message(Y_LOG_LEVEL_WARNING, "XDG_CONFIG_HOME not found/unset");
		/* Try again with $HOME/.config */
		config_home = getenv("HOME");
		if ( config_home == nullptr ) {
			y_log_message(Y_LOG_LEVEL_ERROR, "Could not get configuration directory path. Exiting");
			return -1;
		}
		else {
			settings_path  = config_home;
			settings_path += "/.config/warecache/";
		}
	}
	else {
		settings_path  = config_home;
		settings_path += "/warecache/";
	}

	#endif
#endif
	bool        settings_path_exists = std::filesystem::exists(settings_path);
	std::string settings_full_path   = settings_path + settings_file;

	WCSettings                   settings        = WCSettings(settings_full_path.c_str());
	std::shared_ptr<WCSettings*> client_settings = std::make_shared<WCSettings*>();
	*client_settings                             = &settings;

	if ( !settings_path_exists && !std::filesystem::is_directory(settings_path) ) {
		std::filesystem::create_directories(settings_path);
		y_log_message(Y_LOG_LEVEL_WARNING, "Settings path does not exist, creatin: %s",
		              settings_path.c_str());
	}

	if ( !std::filesystem::exists(settings_full_path) ) {
		/* Settings file doesn't exist; create with defaults */
		(*client_settings)->write_default();
		y_log_message(Y_LOG_LEVEL_WARNING, "Settings file does not exist, writing file: %s",
		              settings_full_path.c_str());
	}

	if ( !(*client_settings)->read() ) {
		y_log_message(Y_LOG_LEVEL_ERROR, "Could not read settings, using default");
		(*client_settings)->set_default();
	}

	y_log_message(Y_LOG_LEVEL_INFO, "Server connection from settings: %s:%u",
	              (*client_settings)->get_server_name().c_str(),
	              (*client_settings)->get_server_port());
	y_close_logs();

	y_init_logs("warecache", (*client_settings)->get_log_output(),
	            (*client_settings)->get_log_level(), NULL, "warecache Inventory Management");

	/* Create data cache; these settings provide preallocation for arrays */
	const uint64_t maxprjs   = 256;    // 32768;
	const uint64_t maxboms   = 256;    // 32768;
	const uint64_t maxptypes = 256;    // 32768;

	// static ConfigFfi server_cfg = {
	// 	.https = true,
	// 	.base_url = "app.warecache.com",
	// 	.port = 443,
	// 	.version = "v1"
	// };

	ConfigFfi server_cfg = (*client_settings)->get_server_cfg();


	/* DataCache setup */
	static DataCache** data_cache = new_cache(&server_cfg, maxprjs, maxboms, maxptypes);
	static std::shared_ptr<DataCache***> data_cache_ptr = std::make_shared<DataCache***>();
	// static DataCache ***data_cache_ptr = &data_cache;
	*data_cache_ptr                                     = &data_cache;

	/* Flags setup */
	ConfigFfi* cfg = cache_get_config(data_cache);

	static std::shared_ptr<struct wc_flags_t> wc_flags_ptr = std::make_shared<struct wc_flags_t>();
	wc_flags_ptr->db_connected                             = api_check_server(cfg);

	/* Check if logged in, or token is not expired */







	/* initialize GLFW/OpenGL */

	/* Setup window */
	glfwSetErrorCallback(glfw_error_callback);
	if ( !glfwInit() ) {
		return 1;
	}

	/* Determine GL+GLSL versions. For now, just force GL3.3 */
#if defined(__APPLE__)
	const char* glsl_version = "#version 150";
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
#else
	const char* glsl_version = "#version 130";
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
#endif
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);

	/* Create window with graphics content */
	GLFWwindow* window
		= glfwCreateWindow(DEFAULT_ROOT_W, DEFAULT_ROOT_H, "warecache", nullptr, nullptr);
	if ( window == nullptr ) {
		return 1;
	}

	glfwMakeContextCurrent(window);

	/* Set minimum size */
	glfwSetWindowSizeLimits(window, 640, 480, GLFW_DONT_CARE, GLFW_DONT_CARE);

	/* Enable vsync */
	glfwSwapInterval(1);

	/* Setup ImGui Context */
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImChart::CreateContext();
	ImGuiIO& io = ImGui::GetIO();
	(void)io;
	io.IniFilename = nullptr;
	//	io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
	io.BackendFlags   |= ImGuiBackendFlags_RendererHasTextures;
	/* Set ImGui color style */
	ImGuiStyle* style  = nullptr;
	ImGui::StyleColorsLight(style);
	StyleColorsSlantTech(style);
	/* Dark colors */
	// ImGui::StyleColorsDark();
	/* Classic colors */
	// ImGui::StyleColorsClassic();

	/* Setup Backends */
	ImGui_ImplGlfw_InitForOpenGL(window, true);
	ImGui_ImplOpenGL3_Init(glsl_version);

	y_log_message(Y_LOG_LEVEL_DEBUG, "Getting font file");
	/* Load fonts if possible  */
#if 0
	#ifndef _WIN32
		#if defined(__APPLE__)
		ImFont* font_hack = io.Fonts->AddFontFromFileTTF( "/Users/dylanwadler/Library/Fonts/Hack-Regular.ttf", 14.0f );
		#else
		ImFont* font_hack = io.Fonts->AddFontFromFileTTF( "/usr/share/fonts/TTF/Hack-Regular.ttf", 14.0f);
		#endif
	#else
	ImFont* font_hack = io.Fonts->AddFontFromFileTTF( "Hack-Regular.ttf", 14.0f);
	#endif
	IM_ASSERT( nullptr != font_hack );
	if( nullptr == font_hack ){
		y_log_message(Y_LOG_LEVEL_WARNING, "Could not find Hack-Regular.ttf font");
		io.Fonts->AddFontDefault();
	}
	y_log_message(Y_LOG_LEVEL_DEBUG, "Found font file" );
#endif

	static struct fonts_t app_fonts = { nullptr, nullptr };


	// io.Fonts->AddFontDefault();
	static ImWchar      ranges[] = { 0xe900, 0xef5a, 0 };
	static ImFontConfig font_cfg;
	font_cfg.PixelSnapH  = true;
	font_cfg.OversampleH = 2;
	font_cfg.OversampleV = 1;
	font_cfg.MergeMode   = true;

#if 0
 	app_fonts.main = io.Fonts->AddFontFromMemoryCompressedBase85TTF(
		HackRegular_compressed_data_base85, 0, &font_cfg);
  	// font_cfg.GlyphExtraAdvanceX = 1.0f;
   	font_cfg.GlyphOffset = ImVec2(0.0f, 2.0f);
	app_fonts.icons = io.Fonts->AddFontFromMemoryCompressedBase85TTF(
		boxicons_compressed_data_base85, 0, &font_cfg, ranges
	);
#endif
	font_cfg.MergeMode = false;
	io.Fonts->AddFontFromMemoryCompressedBase85TTF(HackRegular_compressed_data_base85, 17.0f,
	                                               &font_cfg);
	font_cfg.MergeMode = true;
	io.Fonts->AddFontFromMemoryCompressedBase85TTF(boxicons_compressed_data_base85, 17.0f,
	                                               &font_cfg, ranges);
	io.Fonts->Build();


	/* Make shared pointer for app_fonts */
	static std::shared_ptr<struct fonts_t> app_font_ptr = std::make_shared<struct fonts_t>();
	*app_font_ptr                                       = app_fonts;


	/* Start database connection thread */
	std::thread db(thread_srv_update, data_cache_ptr, client_settings, wc_flags_ptr);

	/* Start UI thread */

	/* macs don't like having renders in threads, and pretty sure GLFW doesn't
	 * like it either. Leaving commented out part incase opengl/glfw isn't used
	 * in the future */

	thread_ui(data_cache_ptr, client_settings, app_font_ptr, &window, wc_flags_ptr);

	/* Make sure that if the UI is closed, subsequent threads also close too */
	run_flag = false;

	/* Join threads */
	db.join();

	/* Dump cache to disk before freeing */
	std::string cache_path = (*client_settings)->get_cache_path();
	if (!cache_path.empty()) {
		std::filesystem::path cp(cache_path);
		std::filesystem::create_directories(cp.parent_path());
		cache_dump_to_file(data_cache, cache_path.c_str());
	}

	/* Free the data cache */
	free_cache(data_cache);

	y_close_logs();

	return 0;
}
