#include <cstdint>
#include <climits>
#include <cstdlib>
#include <cstring>
#include <string>

#include <iostream>

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <imgui.h>
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_vulkan.h>

#include "graphics_internal.hpp"
#include "application.hpp"

namespace {

constexpr int32_t default_window_width = 1280;
constexpr int32_t default_window_height = 720;

constexpr const char* default_window_title = CG_LAB_LEVEL==2 ? "CG Lab 2 - Camera and Lighting" : CG_LAB_LEVEL==3 ? "CG Lab 3 - Texture Mapping" : "CG Lab 4 - Shadow Mapping";

GLFWwindow* glfw_window;

}

int main(int argc, char** argv) {
	int status = EXIT_SUCCESS;
	int frame_limit = 0, frames = 0;
	bool resize_test = false;
	bool test_controls = false;
	std::string capture;
	for (int i=1;i<argc;++i) {
		if (std::strcmp(argv[i],"--frames")==0 && i+1<argc) {
			char* end = nullptr;
			const long value = std::strtol(argv[++i],&end,10);
			if (*end || value<=0 || value>INT_MAX) { std::cerr << "Invalid frame limit\n"; return EXIT_FAILURE; }
			frame_limit = static_cast<int>(value);
		} else if (std::strcmp(argv[i],"--capture")==0 && i+1<argc) capture=argv[++i];
		else if (std::strcmp(argv[i],"--resize-test")==0) resize_test=true;
		else if (std::strcmp(argv[i],"--test-controls")==0) test_controls=true;
		else { std::cout << "Usage: " << argv[0] << " [--frames N] [--capture image.ppm] [--resize-test] [--test-controls]\n"; return std::strcmp(argv[i],"--help")==0 ? EXIT_SUCCESS : EXIT_FAILURE; }
	}
	if (!capture.empty() && frame_limit==0) frame_limit=60;
	glfwSetErrorCallback([](int code,const char* message) { std::cerr << "GLFW " << code << ": " << message << '\n'; });

	if (!glfwInit()) {
		std::cerr << "Failed to initialize GLFW\n";
		return EXIT_FAILURE;
	}

	glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

	glfw_window = glfwCreateWindow(default_window_width, default_window_height,
	                               default_window_title, nullptr, nullptr);
	if (glfw_window == nullptr) {
		status = EXIT_FAILURE;
		goto err_null_window;
	}
	glfwSetWindowSizeLimits(glfw_window,960,620,GLFW_DONT_CARE,GLFW_DONT_CARE);

	glfwSetFramebufferSizeCallback(glfw_window, [](GLFWwindow*, int width, int height){
		if (width == 0 || height == 0) {
			return;
		}

		graphics::internal::resize(width, height);
	});

	if (ImGui::CreateContext() == nullptr) {
		std::cerr << "Failed to create ImGUI context\n";
		status = EXIT_FAILURE;
		goto err_imgui_init;
	}

	if (!ImGui_ImplGlfw_InitForVulkan(glfw_window, true)) {
		std::cerr << "Failed to initialize ImGUI GLFW backend for Vulkan renderer\n";
		status = EXIT_FAILURE;
		goto err_imgui_glfw_init;
	}

	if (!graphics::internal::initialize(glfw_window)) {
		std::cerr << "Failed to initialize graphics\n";
		status = EXIT_FAILURE;
		goto err_graphics_init;
	}

	if (!application::initialize()) {
		std::cerr << "Failed to initialize application\n";
		status = EXIT_FAILURE;
		goto err_application_init;
	}

	try {
	while (!glfwWindowShouldClose(glfw_window) && (frame_limit==0 || frames<frame_limit)) {

		glfwPollEvents();
		int width, height;
		glfwGetFramebufferSize(glfw_window,&width,&height);
		if (width==0 || height==0) { glfwWaitEvents(); continue; }
		if (resize_test && frames==20) glfwSetWindowSize(glfw_window,1040,680);
		if (resize_test && frames==50) glfwSetWindowSize(glfw_window,1280,720);
		if (test_controls && frames==20) application::testControls();
		ImGui_ImplVulkan_NewFrame();
		ImGui_ImplGlfw_NewFrame();

		ImGui::NewFrame();
		application::update();
		ImGui::Render();
		if (!capture.empty() && frames+1==frame_limit) graphics::internal::requestCapture(capture.c_str());

		graphics::internal::FrameData fd = graphics::internal::prepare();
		application::render(fd);
		graphics::internal::submitAndPresent();
		++frames;
	}
	} catch (const std::exception& e) { std::cerr << e.what() << '\n'; status=EXIT_FAILURE; }
	if (!capture.empty() && !graphics::internal::captureSucceeded()) status=EXIT_FAILURE;

	application::shutdown();
err_application_init:
	graphics::internal::shutdown();
err_graphics_init:
	ImGui_ImplGlfw_Shutdown();
err_imgui_glfw_init:
	ImGui::DestroyContext();
err_imgui_init:
	glfwDestroyWindow(glfw_window);
err_null_window:
	glfwTerminate();

	return status;
}
