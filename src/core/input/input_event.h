#ifndef LOOM_INPUT_EVENT_H
#define LOOM_INPUT_EVENT_H

#include <cstdint>
#include <string>
#include <glm/glm.hpp>

// @export Core/InputEvent
/*
    <p><code>InputEvent</code> represents user input captured from GLFW callbacks on <a href="#core-window" data-page="core-window"><code>Window</code></a> and dispatched during the main loop to <code>Scene::input_event(event)</code> and down the <a href="#instance-object" data-page="instance-object"><code>Object</code></a> tree.</p>

    <p>Both C++ subclasses (via <code>virtual void on_input(InputEvent event)</code>) and attached Silk scripts (via <code>func on_input_event(event)</code>) can override input handling.</p>
*/

// @export Core/InputEvent#InputEvent.Type
/*
    <p>Indicates the category of input event:</p>
    <ul>
        <li><code>InputEvent::Type::None</code> (<code>"None"</code>)</li>
        <li><code>InputEvent::Type::Key</code> (<code>"Key"</code>): Keyboard key press, release, or repeat.</li>
        <li><code>InputEvent::Type::Char</code> (<code>"Char"</code>): Unicode text character input.</li>
        <li><code>InputEvent::Type::MouseButton</code> (<code>"MouseButton"</code>): Mouse button press or release.</li>
        <li><code>InputEvent::Type::MouseMotion</code> (<code>"MouseMotion"</code>): Cursor movement with <code>position</code> and <code>delta</code>.</li>
        <li><code>InputEvent::Type::MouseScroll</code> (<code>"MouseScroll"</code>): Mouse wheel / trackpad scroll offset.</li>
    </ul>
*/

// @export Core/InputEvent#InputEvent.Action
/*
    <p>Indicates the state transition for key, char, and mouse button events:</p>
    <ul>
        <li><code>InputEvent::Action::None</code> (<code>"None"</code>)</li>
        <li><code>InputEvent::Action::Release</code> (<code>"Release"</code>)</li>
        <li><code>InputEvent::Action::Press</code> (<code>"Press"</code>)</li>
        <li><code>InputEvent::Action::Repeat</code> (<code>"Repeat"</code>)</li>
    </ul>
*/

// @export Core/InputEvent#Fields and C++ Helpers
/*
    <table>
        <thead>
            <tr><th>Field / Helper</th><th>Type</th><th>Description</th></tr>
        </thead>
        <tbody>
            <tr><td><code>type</code> / <code>type_name()</code></td><td><code>Type</code> / <code>std::string</code></td><td>Event category.</td></tr>
            <tr><td><code>action</code> / <code>action_name()</code></td><td><code>Action</code> / <code>std::string</code></td><td>Event action state.</td></tr>
            <tr><td><code>key</code> / <code>key_name()</code></td><td><code>int</code> / <code>std::string</code></td><td>GLFW key code and uppercase name (e.g. <code>"ESCAPE"</code>, <code>"W"</code>).</td></tr>
            <tr><td><code>scancode</code></td><td><code>int</code></td><td>Platform-specific scancode for key events.</td></tr>
            <tr><td><code>button</code></td><td><code>int</code></td><td>GLFW mouse button index (e.g. <code>GLFW_MOUSE_BUTTON_LEFT</code>).</td></tr>
            <tr><td><code>mods</code></td><td><code>int</code></td><td>GLFW modifier bitmask (<code>Shift</code>, <code>Control</code>, <code>Alt</code>, <code>Super</code>).</td></tr>
            <tr><td><code>codepoint</code> / <code>char_utf8()</code></td><td><code>uint32_t</code> / <code>std::string</code></td><td>Unicode codepoint and UTF-8 string for <code>Char</code> events.</td></tr>
            <tr><td><code>position</code></td><td><code>glm::vec2</code></td><td>Cursor coordinates in window space.</td></tr>
            <tr><td><code>delta</code></td><td><code>glm::vec2</code></td><td>Cursor movement delta since the previous motion event.</td></tr>
            <tr><td><code>scroll</code></td><td><code>glm::vec2</code></td><td>Horizontal and vertical scroll offset.</td></tr>
            <tr><td><code>is_key()</code>, <code>is_char()</code>, <code>is_mouse_button()</code>, <code>is_mouse_motion()</code>, <code>is_scroll()</code></td><td><code>bool</code></td><td>Type predicate helpers.</td></tr>
            <tr><td><code>is_pressed()</code>, <code>is_released()</code>, <code>is_repeat()</code></td><td><code>bool</code></td><td>Action predicate helpers.</td></tr>
            <tr><td><code>is_shift()</code>, <code>is_ctrl()</code>, <code>is_alt()</code>, <code>is_super()</code></td><td><code>bool</code></td><td>Modifier flag helpers.</td></tr>
        </tbody>
    </table>
*/

// @export Core/InputEvent#Silk InputEvent Methods
/*
    <p>When an object's Silk script defines <code>func on_input_event(event)</code>, <code>event</code> is an <code>InputEvent</code> userdata object with the following methods:</p>

    <ul>
        <li><code>event.type()</code> / <code>event.get_type()</code> &rarr; <code>String</code></li>
        <li><code>event.action()</code> / <code>event.get_action()</code> &rarr; <code>String</code></li>
        <li><code>event.is_key()</code>, <code>event.is_char()</code>, <code>event.is_mouse_button()</code>, <code>event.is_mouse_motion()</code>, <code>event.is_scroll()</code> / <code>event.is_mouse_scroll()</code> &rarr; <code>Bool</code></li>
        <li><code>event.is_pressed()</code>, <code>event.is_released()</code>, <code>event.is_repeat()</code> &rarr; <code>Bool</code></li>
        <li><code>event.key()</code> / <code>event.get_key()</code> &rarr; <code>Int</code></li>
        <li><code>event.key_name()</code> / <code>event.get_key_name()</code> &rarr; <code>String</code></li>
        <li><code>event.scancode()</code> / <code>event.get_scancode()</code> &rarr; <code>Int</code></li>
        <li><code>event.button()</code> / <code>event.get_button()</code> &rarr; <code>Int</code></li>
        <li><code>event.mods()</code> / <code>event.get_mods()</code> &rarr; <code>Int</code></li>
        <li><code>event.codepoint()</code> / <code>event.get_codepoint()</code> &rarr; <code>Int</code></li>
        <li><code>event.text()</code> / <code>event.get_char()</code> &rarr; <code>String</code></li>
        <li><code>event.position()</code> / <code>event.get_position()</code> &rarr; <code>vec2</code></li>
        <li><code>event.delta()</code> / <code>event.get_delta()</code> &rarr; <code>vec2</code></li>
        <li><code>event.scroll()</code> / <code>event.get_scroll()</code> &rarr; <code>vec2</code></li>
        <li><code>event.shift()</code> / <code>event.is_shift()</code>, <code>event.ctrl()</code> / <code>event.is_ctrl()</code>, <code>event.alt()</code> / <code>event.is_alt()</code>, <code>event.super()</code> / <code>event.is_super()</code> &rarr; <code>Bool</code></li>
        <li><code>event.get(field_name)</code> &rarr; field value by name (<code>"type"</code>, <code>"action"</code>, <code>"key"</code>, <code>"key_name"</code>, <code>"scancode"</code>, <code>"button"</code>, <code>"mods"</code>, <code>"codepoint"</code>, <code>"text"</code>, <code>"position"</code>, <code>"delta"</code>, <code>"scroll"</code>, <code>"pressed"</code>, <code>"released"</code>, <code>"repeat"</code>, <code>"shift"</code>, <code>"ctrl"</code>, <code>"alt"</code>, <code>"super"</code>)</li>
        <li><code>event.to_map()</code> &rarr; <code>Map</code> containing all event fields</li>
    </ul>
*/

// @export Core/InputEvent#Silk Input Constants & Example
/*
    <p>Global constant maps registered in the Silk VM:</p>
    <ul>
        <li><code>Key</code>: Key codes such as <code>Key.A</code>..<code>Key.Z</code>, <code>Key.NUM_0</code>..<code>Key.NUM_9</code>, <code>Key.SPACE</code>, <code>Key.ESCAPE</code>, <code>Key.ENTER</code>, <code>Key.TAB</code>, <code>Key.BACKSPACE</code>, <code>Key.LEFT</code>/<code>RIGHT</code>/<code>UP</code>/<code>DOWN</code>, <code>Key.F1</code>..<code>Key.F12</code>, <code>Key.LEFT_SHIFT</code>, <code>Key.LEFT_CONTROL</code>, <code>Key.LEFT_ALT</code>, <code>Key.LEFT_SUPER</code>.</li>
        <li><code>MouseButton</code>: <code>LEFT</code>, <code>RIGHT</code>, <code>MIDDLE</code>, <code>BUTTON_4</code>..<code>BUTTON_8</code>.</li>
        <li><code>InputMod</code>: <code>SHIFT</code>, <code>CONTROL</code>, <code>ALT</code>, <code>SUPER</code>, <code>CAPS_LOCK</code>, <code>NUM_LOCK</code>.</li>
        <li><code>InputAction</code>: <code>NONE</code>, <code>RELEASE</code>, <code>PRESS</code>, <code>REPEAT</code>.</li>
        <li><code>InputEventType</code>: <code>NONE</code>, <code>KEY</code>, <code>CHAR</code>, <code>MOUSE_BUTTON</code>, <code>MOUSE_MOTION</code>, <code>MOUSE_SCROLL</code>.</li>
    </ul>

    <b>Silk Script Example:</b>
    <pre><code class="language-javascript">func on_input_event(event) {
    if (event.is_key() && event.is_pressed()) {
        if (event.key() == Key.SPACE) {
            self.translate(vec3(0.0, 0.5, 0.0))
        }
    }
    if (event.is_mouse_motion()) {
        var delta = event.delta()
        self.rotate(delta.x() * 0.1, vec3(0.0, 1.0, 0.0))
    }
}</code></pre>
*/
struct InputEvent {
    enum class Type {
        None,
        Key,
        Char,
        MouseButton,
        MouseMotion,
        MouseScroll
    };

    enum class Action {
        None,
        Release,
        Press,
        Repeat
    };

    Type type = Type::None;
    Action action = Action::None;

    int key = -1;
    int scancode = 0;
    int button = -1;
    int mods = 0;
    uint32_t codepoint = 0;

    glm::vec2 position{0.0f, 0.0f};
    glm::vec2 delta{0.0f, 0.0f};
    glm::vec2 scroll{0.0f, 0.0f};

    bool is_key() const { return type == Type::Key; }
    bool is_char() const { return type == Type::Char; }
    bool is_mouse_button() const { return type == Type::MouseButton; }
    bool is_mouse_motion() const { return type == Type::MouseMotion; }
    bool is_scroll() const { return type == Type::MouseScroll; }

    bool is_pressed() const { return action == Action::Press; }
    bool is_released() const { return action == Action::Release; }
    bool is_repeat() const { return action == Action::Repeat; }

    bool is_shift() const;
    bool is_ctrl() const;
    bool is_alt() const;
    bool is_super() const;

    std::string type_name() const;
    std::string action_name() const;
    std::string key_name() const;
    std::string char_utf8() const;
};

#endif
