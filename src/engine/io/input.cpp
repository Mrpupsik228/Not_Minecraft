#include "input.hpp"

#include <vector>
#include <algorithm>
#include <mutex>

// We store per-instance state. Callbacks are installed per-window and use the
// GLFW window user pointer to find the instance.
namespace {
    static std::mutex globalCallbackMutex; // guards user pointer operations
}

Input::Input(GLFWwindow* window) : window(window) {
    // allocate state arrays
    currKeys.assign(GLFW_KEY_LAST + 1, 0);
    prevKeys.assign(GLFW_KEY_LAST + 1, 0);
    currMouse.assign(GLFW_MOUSE_BUTTON_LAST + 1, 0);
    prevMouse.assign(GLFW_MOUSE_BUTTON_LAST + 1, 0);

    if (window) glfwGetCursorPos(window, &cursorX, &cursorY);

    attachToWindow();
}

Input::~Input() {
    detachFromWindow();
}

void Input::attachToWindow() {
    std::lock_guard<std::mutex> guard(globalCallbackMutex);
    // store this pointer in the window
    glfwSetWindowUserPointer(window, this);

    // install static callbacks
    glfwSetKeyCallback(window, Input::keyCallback);
    glfwSetMouseButtonCallback(window, Input::mouseButtonCallback);
    glfwSetCursorPosCallback(window, Input::cursorPosCallback);
}

void Input::detachFromWindow() {
    std::lock_guard<std::mutex> guard(globalCallbackMutex);
    if (window) {
        // Clear callbacks only if they point to our static handlers (best-effort)
        glfwSetKeyCallback(window, nullptr);
        glfwSetMouseButtonCallback(window, nullptr);
        glfwSetCursorPosCallback(window, nullptr);
        glfwSetWindowUserPointer(window, nullptr);
    }
}

// copy current -> previous so glfw callbacks invoked during poll will update
// the true current state for this frame
void Input::update() {
    prevKeys = currKeys;
    prevMouse = currMouse;
}

void Input::onKey(int key, int action) {
    if (key < 0 || key > GLFW_KEY_LAST) return;
    if (action == GLFW_PRESS)
        currKeys[key] = 1;
    else if (action == GLFW_RELEASE)
        currKeys[key] = 0;
}

void Input::onMouseButton(int button, int action) {
    if (button < 0 || button > GLFW_MOUSE_BUTTON_LAST) return;
    if (action == GLFW_PRESS)
        currMouse[button] = 1;
    else if (action == GLFW_RELEASE)
        currMouse[button] = 0;
}

void Input::onCursorPos(double x, double y) {
    cursorX = x;
    cursorY = y;
}

void Input::keyCallback(GLFWwindow* w, int key, int /*scancode*/, int action, int /*mods*/) {
    // find instance
    Input* inst = static_cast<Input*>(glfwGetWindowUserPointer(w));
    if (inst) inst->onKey(key, action);
}

void Input::mouseButtonCallback(GLFWwindow* w, int button, int action, int /*mods*/) {
    Input* inst = static_cast<Input*>(glfwGetWindowUserPointer(w));
    if (inst) inst->onMouseButton(button, action);
}

void Input::cursorPosCallback(GLFWwindow* w, double x, double y) {
    Input* inst = static_cast<Input*>(glfwGetWindowUserPointer(w));
    if (inst) inst->onCursorPos(x, y);
}

bool Input::isPressed(int key) const {
    if (key < 0 || key > GLFW_KEY_LAST) return false;
    return currKeys[key];
}

bool Input::justPressed(int key) const {
    if (key < 0 || key > GLFW_KEY_LAST) return false;
    return currKeys[key] && !prevKeys[key];
}

bool Input::justReleased(int key) const {
    if (key < 0 || key > GLFW_KEY_LAST) return false;
    return !currKeys[key] && prevKeys[key];
}

bool Input::isMousePressed(int button) const {
    if (button < 0 || button > GLFW_MOUSE_BUTTON_LAST) return false;
    return currMouse[button];
}

bool Input::justMousePressed(int button) const {
    if (button < 0 || button > GLFW_MOUSE_BUTTON_LAST) return false;
    return currMouse[button] && !prevMouse[button];
}

bool Input::justMouseReleased(int button) const {
    if (button < 0 || button > GLFW_MOUSE_BUTTON_LAST) return false;
    return !currMouse[button] && prevMouse[button];
}

void Input::getCursorPos(double &x, double &y) const {
    x = cursorX; y = cursorY;
}

void Input::reset() {
    std::fill(currKeys.begin(), currKeys.end(), 0);
    std::fill(prevKeys.begin(), prevKeys.end(), 0);
    std::fill(currMouse.begin(), currMouse.end(), 0);
    std::fill(prevMouse.begin(), prevMouse.end(), 0);
}

