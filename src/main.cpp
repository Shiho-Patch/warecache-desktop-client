/*
 * 	SPDX-FileCopyrightText: 2022 Slant Tech, Dylan Wadler
 * <dwadler@slant.tech>
 *
 * 	SPDX-License-Identifier: GPL-3.0-or-later
 */

/* Need this because C++ sucks */
#include "ui/ui_main.h"
#define restrict __restrict__

#include <GLFW/glfw3.h>
#include <L2DFileDialog.h>
#include <atomic>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <implot.h>
#include <iterator>
#include <misc/cpp/imgui_stdlib.h>
#include <mutex>
// #include <plugin_api.h>
#include <sstream>
#include <stdio.h>
#include <string>
#include <yder.h>
#include <thread>
#include <time.h>
#include <vector>

#include <ui/ui_themes.h>
#include <ui/ui_main.h>

// #include <cfg/settings.h>

#include <wc-api/wc-api-cpp.h>

// #include <bom_cache.h>
// #include <part_cache.h>
// #include <prj_cache.h>

#include <ctype.h>
// #include <ui/ui_parts.h>
// #include <ui/ui_prjview.h>

#ifdef _WIN32
#include <windows.h>
#define sleep(x) Sleep(x)
#else
#include <unistd.h>
#endif

/* Font */
#include <hack.h>

// static part_t *gselected_part = nullptr;

struct db_settings_t
{
	char *hostname;
	int port;
};

static struct db_settings_t db_set = {NULL, 0};

static void glfw_error_callback(int error, const char *description)
{
	y_log_message(Y_LOG_LEVEL_ERROR, "GLFW Error %d: %s", error, description);
}

/* Pass structure of projects and number of projects inside of struct */

/* All project view: will show projects that do or do not have a subproject */
static bool show_all_projects = false;

/* Auto refresh once every 15 seconds.
 * Issue is longer times leads to longer quit times.
 * Need to figure out better way to do this*/
#ifndef _WIN32
#define DB_REFRESH_SEC (5)
#else
#define DB_REFRESH_SEC (5 * 1000)
#endif

// bool show_new_part_window = false;
// bool show_edit_part_window = false;
// bool show_new_proj_window = false;
// bool show_new_bom_window = false;
// bool show_import_parts_window = false;
// bool show_db_settings_window = false;

#define DEFAULT_ROOT_W 1280
#define DEFAULT_ROOT_H 720

/* Variable to continue running */
static std::atomic<bool> run_flag = true;

static int thread_srv_update(DataCache **cache)
{

	return 0;
}

static int thread_ui(DataCache **cache, GLFWwindow **win)
{
	y_log_message(Y_LOG_LEVEL_INFO, "Start thread_ui");

	GLFWwindow *window = *win;

	/* Setup colors */
	ImVec4 clear_color = ImVec4(0.45f, 0.55f, 0.60f, 1.00f);

	/* Main viewport */
	const ImGuiViewport *main_viewport = ImGui::GetMainViewport();

	/* Getting display width and height */
	int display_w = DEFAULT_ROOT_W, display_h = DEFAULT_ROOT_H;

	bool bool_root_window = true;
	ImGuiWindowFlags root_window_flags =
		ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
		ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse |
		ImGuiWindowFlags_MenuBar;

	/* Main application loop */
	while (!glfwWindowShouldClose(window))
	{

		/* Poll and handle events */
		glfwPollEvents();

		if (!run_flag)
		{
			y_log_message(Y_LOG_LEVEL_DEBUG, "Quit button pressed");
			glfwSetWindowShouldClose(window, true);
		}
		/* Start ImGui frame */
		ImGui_ImplOpenGL3_NewFrame();
		ImGui_ImplGlfw_NewFrame();
		ImGui::NewFrame();

		/* Setup root window. Keep size dynamic to maximum area */
		ImGui::SetNextWindowPos(
			ImVec2(main_viewport->WorkPos.x, main_viewport->WorkPos.y));
		ImGui::SetNextWindowSize(ImVec2(display_w, display_h));
		ImGui::Begin("Root", &bool_root_window, root_window_flags);

		/* Window Routing Logic */

		run_flag = root_view(cache);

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
	ImGui_ImplOpenGL3_Shutdown();
	ImGui_ImplGlfw_Shutdown();
	ImGui::DestroyContext();

	glfwDestroyWindow(window);
	glfwTerminate();

	y_log_message(Y_LOG_LEVEL_INFO, "Exit thread_ui");

	return 0;
}

int main(int, char **)
{
	/* Initialize logging */
	y_init_logs("warecache", Y_LOG_MODE_FILE, Y_LOG_LEVEL_DEBUG, "./warecache.log",
				"warecache Inventory Management");

	/* Create data cache; these settings provide preallocation for arrays */
	const uint64_t maxprjs = 256;	// 32768;
	const uint64_t maxboms = 256;	// 32768;
	const uint64_t maxinv = 256;	// 32768;
	const uint64_t maxptypes = 256; // 32768;

	static ConfigFfi server_cfg = {
		.https = false,
		.base_url = "localhost",
		.port = 8118,
		.version = "v1"
	};

	static DataCache **data_cache = new_cache( &server_cfg, maxprjs, maxboms, maxinv, maxptypes);
	/* Initialize data cache */
	if( !init_cache(data_cache) ){
		y_log_message(Y_LOG_LEVEL_WARNING, "Was not able to initialize the datacache. Check your internet connection, or server settings");
	}

	/* initialize GLFW/OpenGL */

	/* Setup window */
	glfwSetErrorCallback(glfw_error_callback);
	if (!glfwInit())
	{
		return 1;
	}

	/* Determine GL+GLSL versions. For now, just force GL3.3 */
#if defined(__APPLE__)
	const char *glsl_version = "#version 150";
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
#else
	const char *glsl_version = "#version 130";
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
#endif
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);

	/* Create window with graphics content */
	GLFWwindow *window =
		glfwCreateWindow(DEFAULT_ROOT_W, DEFAULT_ROOT_H, "warecache", NULL, NULL);
	if (window == NULL)
	{
		return 1;
	}

	glfwMakeContextCurrent(window);

	/* Enable vsync */
	glfwSwapInterval(1);

	/* Setup ImGui Context */
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImPlot::CreateContext();
	ImGuiIO &io = ImGui::GetIO();
	(void)io;
	//	io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

	/* Set ImGui color style */
	ImGui::StyleColorsLight();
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

	ImFont *font = io.Fonts->AddFontFromMemoryCompressedBase85TTF(
		HackRegular_compressed_data_base85, 14.0f);
	/* Start database connection thread */
	// std::thread db(thread_db_connection, prjcache, &partcache);

	/* Start UI thread */

	/* macs don't like having renders in threads, and pretty sure GLFW doesn't
	 * like it either. Leaving commented out part incase opengl/glfw isn't used
	 * in the future */

	thread_ui(data_cache, &window);
	/* Join threads */
	//	ui.join();

	/* Make sure that if the UI is closed, subsequent threads also close too */
	run_flag = false;

	/* Free the data cache */
	free_cache(data_cache);

	y_close_logs();

	return 0;
}
