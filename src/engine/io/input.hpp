#pragma once

#include <GLFW/glfw3.h>
#include <cstdint>
#include <utility>
#include <vector>
#include <algorithm>

// Input: class-based wrapper that installs GLFW callbacks and tracks
// key/mouse states across frames. Typical usage:
//
//   Input input(window.getHandle());
//   while (running) {
//       input.update(); // call before glfwPollEvents()
//       glfwPollEvents();
//       if (input.justPressed(GLFW_KEY_ESCAPE)) break;
//   }
class Input {
public:
	// Construct and install callbacks on the provided `GLFWwindow*`.
	explicit Input(GLFWwindow* window);

	// Copying is allowed (shallow window handle copy), but state is per-instance.
	Input(const Input&) = delete;
	Input& operator=(const Input&) = delete;

	~Input();

	// Call once per-frame BEFORE polling events to copy the current state
	// into the previous state so that callbacks invoked by `glfwPollEvents()`
	// update the current state for this frame.
	void update();

	// Keyboard helpers
	bool isPressed(int key) const;
	bool justPressed(int key) const;
	bool justReleased(int key) const;

	// Mouse button helpers
	bool isMousePressed(int button) const;
	bool justMousePressed(int button) const;
	bool justMouseReleased(int button) const;

	// Cursor
	void getCursorPos(double &x, double &y) const;

	// Reset all state to released (useful for tests or when focus is lost)
	void reset();

private:
	GLFWwindow* window{nullptr};

	// State arrays sized to GLFW key/button counts
	std::vector<unsigned char> currKeys;
	std::vector<unsigned char> prevKeys;
	std::vector<unsigned char> currMouse;
	std::vector<unsigned char> prevMouse;

	double cursorX{0.0}, cursorY{0.0};

	// Internal helpers used by callbacks
	void onKey(int key, int action);
	void onMouseButton(int button, int action);
	void onCursorPos(double x, double y);

	// Static trampoline callbacks to call instance methods
	static void keyCallback(GLFWwindow* w, int key, int scancode, int action, int mods);
	static void mouseButtonCallback(GLFWwindow* w, int button, int action, int mods);
	static void cursorPosCallback(GLFWwindow* w, double x, double y);

	// Store pointer to this instance in GLFW window user pointer for callbacks
	void attachToWindow();
	void detachFromWindow();
};

