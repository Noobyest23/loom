#include "engine.h"
#include "../../utils.h"
#include "../window/window.h"
#include "../renderer/ascii_renderer.h"
#include "../renderer/opengl_renderer.h"
#include "../scene/scene.h"
#include "../scripting/silk_runtime.h"

#include <GLFW/glfw3.h>
#include <algorithm>
#include <cctype>
#include <iostream>
#include <sstream>
#include <string>

namespace {
std::string to_upper(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char ch) {
        return static_cast<char>(std::toupper(ch));
    });
    return s;
}

std::string trim_copy(const std::string& s) {
    const auto first = std::find_if_not(s.begin(), s.end(), [](unsigned char ch) {
        return std::isspace(ch);
    });
    if (first == s.end()) {
        return {};
    }
    const auto last = std::find_if_not(s.rbegin(), s.rend(), [](unsigned char ch) {
        return std::isspace(ch);
    }).base();
    return std::string(first, last);
}

int parse_key_code(const std::string& raw) {
    const std::string key = to_upper(raw);
    if (key.size() == 1) {
        const char ch = key[0];
        if (ch >= 'A' && ch <= 'Z') return GLFW_KEY_A + (ch - 'A');
        if (ch >= '0' && ch <= '9') return GLFW_KEY_0 + (ch - '0');
        switch (ch) {
            case ' ': return GLFW_KEY_SPACE;
            case '\'': return GLFW_KEY_APOSTROPHE;
            case ',': return GLFW_KEY_COMMA;
            case '-': return GLFW_KEY_MINUS;
            case '.': return GLFW_KEY_PERIOD;
            case '/': return GLFW_KEY_SLASH;
            case ';': return GLFW_KEY_SEMICOLON;
            case '=': return GLFW_KEY_EQUAL;
            case '[': return GLFW_KEY_LEFT_BRACKET;
            case '\\': return GLFW_KEY_BACKSLASH;
            case ']': return GLFW_KEY_RIGHT_BRACKET;
            case '`': return GLFW_KEY_GRAVE_ACCENT;
            default: break;
        }
    }

    if (key == "SPACE") return GLFW_KEY_SPACE;
    if (key == "ENTER" || key == "RETURN") return GLFW_KEY_ENTER;
    if (key == "ESCAPE" || key == "ESC") return GLFW_KEY_ESCAPE;
    if (key == "TAB") return GLFW_KEY_TAB;
    if (key == "BACKSPACE") return GLFW_KEY_BACKSPACE;
    if (key == "DELETE" || key == "DEL") return GLFW_KEY_DELETE;
    if (key == "INSERT") return GLFW_KEY_INSERT;
    if (key == "HOME") return GLFW_KEY_HOME;
    if (key == "END") return GLFW_KEY_END;
    if (key == "PAGE_UP" || key == "PGUP") return GLFW_KEY_PAGE_UP;
    if (key == "PAGE_DOWN" || key == "PGDN") return GLFW_KEY_PAGE_DOWN;
    if (key == "UP") return GLFW_KEY_UP;
    if (key == "DOWN") return GLFW_KEY_DOWN;
    if (key == "LEFT") return GLFW_KEY_LEFT;
    if (key == "RIGHT") return GLFW_KEY_RIGHT;
    if (key == "SHIFT" || key == "LEFT_SHIFT") return GLFW_KEY_LEFT_SHIFT;
    if (key == "RIGHT_SHIFT") return GLFW_KEY_RIGHT_SHIFT;
    if (key == "CTRL" || key == "CONTROL" || key == "LEFT_CONTROL") return GLFW_KEY_LEFT_CONTROL;
    if (key == "RIGHT_CONTROL") return GLFW_KEY_RIGHT_CONTROL;
    if (key == "ALT" || key == "LEFT_ALT") return GLFW_KEY_LEFT_ALT;
    if (key == "RIGHT_ALT") return GLFW_KEY_RIGHT_ALT;
    if (key == "SUPER" || key == "LEFT_SUPER") return GLFW_KEY_LEFT_SUPER;
    if (key == "RIGHT_SUPER") return GLFW_KEY_RIGHT_SUPER;
    if (key.size() >= 2 && key[0] == 'F') {
        try {
            const int fn = std::stoi(key.substr(1));
            if (fn >= 1 && fn <= 12) {
                return GLFW_KEY_F1 + (fn - 1);
            }
        } catch (...) {}
    }

    return GLFW_KEY_UNKNOWN;
}

int parse_mouse_button(const std::string& raw) {
    const std::string btn = to_upper(raw);
    if (btn == "LEFT" || btn == "0" || btn == "LMB") return GLFW_MOUSE_BUTTON_LEFT;
    if (btn == "RIGHT" || btn == "1" || btn == "RMB") return GLFW_MOUSE_BUTTON_RIGHT;
    if (btn == "MIDDLE" || btn == "2" || btn == "MMB") return GLFW_MOUSE_BUTTON_MIDDLE;
    return -1;
}

void print_terminal_help() {
    std::cout
        << "Terminal mode input commands:\n"
        << "  <Enter>                 Advance to the next frame\n"
        << "  key <KEY>               Send key press + release (e.g. key W, key SPACE, key UP)\n"
        << "  press <KEY>             Send key press\n"
        << "  release <KEY>           Send key release\n"
        << "  text <TEXT>             Send character input events\n"
        << "  move <x> <y>            Send mouse motion event\n"
        << "  click <btn> [x] [y]     Send mouse button press + release (left|right|middle)\n"
        << "  scroll <dx> <dy>        Send mouse scroll event\n"
        << "  help                    Show this help\n"
        << "  quit                    Exit\n";
}
} // namespace

Engine* Engine::instance = nullptr;

// @export #Config
/*
    <p>Loom reads its startup configuration from <code>.loom/config.ini</code> in the active working directory via <code>IniParser</code>.</p>

    <b>File Location:</b>
    <code>.loom/config.ini</code> (for example, <code>project/.loom/config.ini</code> when running inside <code>project/</code>).

    <b>INI Syntax:</b>
    <ul>
        <li>Blank lines and lines beginning with <code>;</code> or <code>#</code> are ignored as comments.</li>
        <li>Optional <code>[section]</code> headers group keys into named sections; global keys appear before any section header.</li>
        <li>Entries use <code>key = value</code> format with surrounding whitespace trimmed.</li>
    </ul>

    <b>Configuration Keys:</b>
    <table>
        <thead>
            <tr><th>Key</th><th>Type</th><th>Description</th></tr>
        </thead>
        <tbody>
            <tr><td><code>width</code></td><td><code>int</code></td><td>Initial window width in pixels (required by <code>Engine::Engine()</code>).</td></tr>
            <tr><td><code>height</code></td><td><code>int</code></td><td>Initial window height in pixels (required by <code>Engine::Engine()</code>).</td></tr>
            <tr><td><code>title</code></td><td><code>string</code></td><td>Initial window title bar text (required by <code>Engine::Engine()</code>).</td></tr>
            <tr><td><code>scene_file</code></td><td><code>string</code></td><td>Path to the startup scene JSON file loaded into <code>Scene</code> (required by <code>Engine::Engine()</code>).</td></tr>
            <tr><td><code>render_backend</code></td><td><code>int</code></td><td>Renderer backend selector in config files (<code>0 = OpenGL</code>, <code>1 = Vulkan</code>).</td></tr>
        </tbody>
    </table>

    <b>Example <code>.loom/config.ini</code>:</b>
    <pre><code class="language-ini">; Window Settings
width = 800
height = 800
title = Loom

; Scene Settings
scene_file = scenes/scene.json

; Render Settings
; 0 = OpenGL, 1 = Vulkan
render_backend = 0</code></pre>
*/
Engine::Engine(bool terminal_mode)
    : terminal_mode(terminal_mode) {
    IniParser parser;
    parser.load(".loom/config.ini");

    std::string scene_file = parser.get_string("scene_file");

    if (terminal_mode) {
        auto ascii = std::make_shared<AsciiRenderer>(80, 30, std::cout);
        ascii->set_ansi_cursor_home(false);
        renderer = ascii;
    } else {
        int width = parser.get_int("width");
        int height = parser.get_int("height");
        std::string title = parser.get_string("title");

        window = std::make_shared<Window>(width, height, title.c_str());
        window->set_input_callback([this](const InputEvent& event) {
            pending_input_events.push_back(event);
        });
        renderer = std::make_shared<OpenGLRenderer>(*window);
    }

    script_runtime = SilkRuntime::global();
    Engine::instance = this;
    scene = std::make_shared<Scene>(scene_file);
}

Engine::~Engine() {
    if (window) {
        window->set_input_callback({});
    }
    if (Engine::instance == this) {
        Engine::instance = nullptr;
    }
}

void Engine::run() {
    if (terminal_mode) {
        run_terminal();
        return;
    }

    scene->ready();
    while (!window->should_close()) {
        window->poll();
        if (window->should_close()) {
            break;
        }

        const auto input_events = std::move(pending_input_events);
        pending_input_events.clear();
        for (const auto& event : input_events) {
            scene->input_event(event);
        }

        renderer->clear(glm::vec3(0.07f, 0.13f, 0.17f));

        scene->update();
        scene->draw();

        window->paint();
    }
}

void Engine::run_terminal() {
    auto ascii = std::dynamic_pointer_cast<AsciiRenderer>(renderer);
    scene->ready();
    print_terminal_help();

    constexpr float fixed_dt = 1.0f / 60.0f;

    while (true) {
        const auto input_events = std::move(pending_input_events);
        pending_input_events.clear();
        for (const auto& event : input_events) {
            scene->input_event(event);
        }

        renderer->clear(glm::vec3(0.0f));
        scene->update(fixed_dt);
        scene->draw();
        if (ascii) {
            ascii->present();
        }

        if (!read_terminal_input()) {
            break;
        }
    }
}

bool Engine::read_terminal_input() {
    while (true) {
        std::cout << "input> " << std::flush;
        std::string line;
        if (!std::getline(std::cin, line)) {
            return false;
        }

        line = trim_copy(line);
        if (line.empty()) {
            return true;
        }

        std::istringstream iss(line);
        std::string cmd;
        iss >> cmd;
        const std::string lower_cmd = [&cmd]() {
            std::string out = cmd;
            std::transform(out.begin(), out.end(), out.begin(), [](unsigned char ch) {
                return static_cast<char>(std::tolower(ch));
            });
            return out;
        }();

        if (lower_cmd == "quit" || lower_cmd == "exit" || lower_cmd == "q") {
            return false;
        }
        if (lower_cmd == "help" || lower_cmd == "?") {
            print_terminal_help();
            continue;
        }

        if (lower_cmd == "key" || lower_cmd == "press" || lower_cmd == "release") {
            std::string key_token;
            if (!(iss >> key_token)) {
                std::cout << "Usage: " << lower_cmd << " <KEY>\n";
                continue;
            }
            const int key_code = parse_key_code(key_token);
            if (key_code == GLFW_KEY_UNKNOWN) {
                std::cout << "Unknown key: " << key_token << "\n";
                continue;
            }

            if (lower_cmd == "key" || lower_cmd == "press") {
                InputEvent ev;
                ev.type = InputEvent::Type::Key;
                ev.action = InputEvent::Action::Press;
                ev.key = key_code;
                pending_input_events.push_back(ev);
            }
            if (lower_cmd == "key" || lower_cmd == "release") {
                InputEvent ev;
                ev.type = InputEvent::Type::Key;
                ev.action = InputEvent::Action::Release;
                ev.key = key_code;
                pending_input_events.push_back(ev);
            }
            return true;
        }

        if (lower_cmd == "text" || lower_cmd == "type") {
            std::string text;
            std::getline(iss, text);
            if (!text.empty() && text.front() == ' ') {
                text.erase(text.begin());
            }
            if (text.empty()) {
                std::cout << "Usage: " << lower_cmd << " <TEXT>\n";
                continue;
            }
            for (unsigned char ch : text) {
                InputEvent ev;
                ev.type = InputEvent::Type::Char;
                ev.action = InputEvent::Action::Press;
                ev.codepoint = static_cast<uint32_t>(ch);
                pending_input_events.push_back(ev);
            }
            return true;
        }

        if (lower_cmd == "move") {
            float x = 0.0f;
            float y = 0.0f;
            if (!(iss >> x >> y)) {
                std::cout << "Usage: move <x> <y>\n";
                continue;
            }
            InputEvent ev;
            ev.type = InputEvent::Type::MouseMotion;
            ev.position = glm::vec2(x, y);
            ev.delta = ev.position - terminal_cursor_pos;
            terminal_cursor_pos = ev.position;
            pending_input_events.push_back(ev);
            return true;
        }

        if (lower_cmd == "click") {
            std::string button_token;
            if (!(iss >> button_token)) {
                std::cout << "Usage: click <left|right|middle> [x] [y]\n";
                continue;
            }
            const int button = parse_mouse_button(button_token);
            if (button < 0) {
                std::cout << "Unknown mouse button: " << button_token << "\n";
                continue;
            }
            float x = terminal_cursor_pos.x;
            float y = terminal_cursor_pos.y;
            if (iss >> x >> y) {
                terminal_cursor_pos = glm::vec2(x, y);
            }

            InputEvent press_ev;
            press_ev.type = InputEvent::Type::MouseButton;
            press_ev.action = InputEvent::Action::Press;
            press_ev.button = button;
            press_ev.position = terminal_cursor_pos;
            pending_input_events.push_back(press_ev);

            InputEvent release_ev = press_ev;
            release_ev.action = InputEvent::Action::Release;
            pending_input_events.push_back(release_ev);
            return true;
        }

        if (lower_cmd == "scroll") {
            float dx = 0.0f;
            float dy = 0.0f;
            if (!(iss >> dx >> dy)) {
                std::cout << "Usage: scroll <dx> <dy>\n";
                continue;
            }
            InputEvent ev;
            ev.type = InputEvent::Type::MouseScroll;
            ev.scroll = glm::vec2(dx, dy);
            ev.position = terminal_cursor_pos;
            pending_input_events.push_back(ev);
            return true;
        }

        std::cout << "Unknown command '" << cmd << "'. Type 'help' for commands.\n";
    }
}

Engine* Engine::get_instance() {
    return instance;
}