#include "core/Input.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>

namespace zszm {

namespace {

int ActionIndex(Action action) { return static_cast<int>(action); }

constexpr int kMaxPads = 4;
constexpr float kPadDeadzone = 0.28f;

int ActivePad() {
    for (int i = 0; i < kMaxPads; ++i) {
        if (IsGamepadAvailable(i)) return i;
    }
    return -1;
}

struct PadButtonBinding {
    Action action;
    int button;
};

// M8：手柄按键映射（与键位重绑定互不影响；手柄始终使用默认布局）
constexpr PadButtonBinding kPadButtons[] = {
    {Action::MoveUp, GAMEPAD_BUTTON_LEFT_FACE_UP},
    {Action::MoveDown, GAMEPAD_BUTTON_LEFT_FACE_DOWN},
    {Action::MoveLeft, GAMEPAD_BUTTON_LEFT_FACE_LEFT},
    {Action::MoveRight, GAMEPAD_BUTTON_LEFT_FACE_RIGHT},
    {Action::Attack, GAMEPAD_BUTTON_RIGHT_FACE_LEFT},         // X
    {Action::Dodge, GAMEPAD_BUTTON_RIGHT_FACE_RIGHT},         // B
    {Action::Teleport, GAMEPAD_BUTTON_RIGHT_FACE_UP},         // Y
    {Action::Confirm, GAMEPAD_BUTTON_RIGHT_FACE_DOWN},        // A
    {Action::Interact, GAMEPAD_BUTTON_RIGHT_FACE_DOWN},       // A（对话 / 调查）
    {Action::Domain, GAMEPAD_BUTTON_RIGHT_TRIGGER_1},         // RB
    {Action::TeamCommand, GAMEPAD_BUTTON_LEFT_TRIGGER_1},     // LB
    {Action::UseHeal, GAMEPAD_BUTTON_RIGHT_TRIGGER_2},        // RT
    {Action::UseMp, GAMEPAD_BUTTON_LEFT_TRIGGER_2},           // LT
    {Action::QuestPanel, GAMEPAD_BUTTON_MIDDLE_LEFT},         // Select / Back
    {Action::Pause, GAMEPAD_BUTTON_MIDDLE_RIGHT},             // Start
};

bool PadDown(Action action, int pad) {
    if (pad < 0) return false;
    if (action == Action::MoveUp && GetGamepadAxisMovement(pad, GAMEPAD_AXIS_LEFT_Y) < -kPadDeadzone) return true;
    if (action == Action::MoveDown && GetGamepadAxisMovement(pad, GAMEPAD_AXIS_LEFT_Y) > kPadDeadzone) return true;
    if (action == Action::MoveLeft && GetGamepadAxisMovement(pad, GAMEPAD_AXIS_LEFT_X) < -kPadDeadzone) return true;
    if (action == Action::MoveRight && GetGamepadAxisMovement(pad, GAMEPAD_AXIS_LEFT_X) > kPadDeadzone) return true;
    for (const PadButtonBinding& b : kPadButtons) {
        if (b.action == action && IsGamepadButtonDown(pad, b.button)) return true;
    }
    return false;
}

bool PadPressed(Action action, int pad) {
    if (pad < 0) return false;
    for (const PadButtonBinding& b : kPadButtons) {
        if (b.action == action && IsGamepadButtonPressed(pad, b.button)) return true;
    }
    return false;
}

bool PadReleased(Action action, int pad) {
    if (pad < 0) return false;
    for (const PadButtonBinding& b : kPadButtons) {
        if (b.action == action && IsGamepadButtonReleased(pad, b.button)) return true;
    }
    return false;
}

bool IsMouseKey(int key) { return key < kMouseKeyBase && key >= kMouseKeyBase - 16; }

bool RawDown(int key) {
    if (key == kKeyNone) return false;
    if (IsMouseKey(key)) return IsMouseButtonDown(kMouseKeyBase - key);
    return IsKeyDown(key);
}

bool RawPressed(int key) {
    if (key == kKeyNone) return false;
    if (IsMouseKey(key)) return IsMouseButtonPressed(kMouseKeyBase - key);
    return IsKeyPressed(key);
}

bool RawReleased(int key) {
    if (key == kKeyNone) return false;
    if (IsMouseKey(key)) return IsMouseButtonReleased(kMouseKeyBase - key);
    return IsKeyReleased(key);
}

std::string_view Trim(std::string_view s) {
    while (!s.empty() && (s.front() == ' ' || s.front() == '\t')) s.remove_prefix(1);
    while (!s.empty() && (s.back() == ' ' || s.back() == '\t')) s.remove_suffix(1);
    return s;
}

}  // namespace

InputMap& InputMap::Instance() {
    static InputMap instance;
    return instance;
}

void InputMap::ResetToDefaults() { LoadDefaults(); }

void InputMap::LoadDefaults() {
    for (auto& slot : bindings_) slot = {kKeyNone, kKeyNone};

    Bind(Action::MoveUp, KEY_W);
    Bind(Action::MoveUp, KEY_UP, 1);
    Bind(Action::MoveDown, KEY_S);
    Bind(Action::MoveDown, KEY_DOWN, 1);
    Bind(Action::MoveLeft, KEY_A);
    Bind(Action::MoveLeft, KEY_LEFT, 1);
    Bind(Action::MoveRight, KEY_D);
    Bind(Action::MoveRight, KEY_RIGHT, 1);

    Bind(Action::Attack, KEY_J);
    Bind(Action::Attack, MouseKey(MOUSE_BUTTON_LEFT), 1);
    Bind(Action::Teleport, KEY_K);
    Bind(Action::Domain, KEY_L);
    Bind(Action::Dodge, KEY_LEFT_SHIFT);
    Bind(Action::Dodge, KEY_SPACE, 1);
    Bind(Action::Interact, KEY_E);
    Bind(Action::TeamCommand, KEY_Q);
    Bind(Action::QuestPanel, KEY_TAB);

    Bind(Action::Confirm, KEY_ENTER);
    Bind(Action::Confirm, KEY_SPACE, 1);
    Bind(Action::Pause, KEY_ESCAPE);
    Bind(Action::ToggleFullscreen, KEY_F11);

    Bind(Action::DebugOverlay, KEY_F1);
    Bind(Action::DebugTeleport, KEY_F2);
    Bind(Action::DebugShake, KEY_F3);
    Bind(Action::DebugDeath, KEY_F4);
    Bind(Action::DebugEnding, KEY_F5);
    Bind(Action::DebugHurt, KEY_F6);
    Bind(Action::DebugXp, KEY_F7);
    Bind(Action::DebugRace, KEY_F8);
    Bind(Action::DebugRed, KEY_F9);
    Bind(Action::DebugAlly, KEY_F10);
    Bind(Action::UseHeal, KEY_R);
    Bind(Action::UseMp, KEY_T);
    Bind(Action::DebugMap, KEY_F12);
    Bind(Action::DebugStory, KEY_P);
}

void InputMap::Bind(Action action, int key, int slot) {
    if (action == Action::Count || slot < 0 || slot >= kMaxBindings) return;
    bindings_[static_cast<size_t>(ActionIndex(action))][static_cast<size_t>(slot)] = key;
}

void InputMap::Unbind(Action action, int slot) {
    Bind(action, kKeyNone, slot);
}

int InputMap::Key(Action action, int slot) const {
    if (action == Action::Count || slot < 0 || slot >= kMaxBindings) return kKeyNone;
    return bindings_[static_cast<size_t>(ActionIndex(action))][static_cast<size_t>(slot)];
}

bool InputMap::RealDown(Action action) const {
    for (int k : bindings_[static_cast<size_t>(ActionIndex(action))]) {
        if (RawDown(k)) return true;
    }
    return PadDown(action, ActivePad());
}

bool InputMap::RealPressed(Action action) const {
    for (int k : bindings_[static_cast<size_t>(ActionIndex(action))]) {
        if (RawPressed(k)) return true;
    }
    if (PadPressed(action, ActivePad())) return true;
    // 确认键的额外兼容：小键盘 Enter 与鼠标左键
    if (action == Action::Confirm) {
        if (IsKeyPressed(KEY_KP_ENTER) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) return true;
    }
    return false;
}

bool InputMap::RealReleased(Action action) const {
    for (int k : bindings_[static_cast<size_t>(ActionIndex(action))]) {
        if (RawReleased(k)) return true;
    }
    return PadReleased(action, ActivePad());
}

bool InputMap::Down(Action action) const {
    if (action == Action::Count) return false;
    const int i = ActionIndex(action);
    return RealDown(action) || SimActive(i);
}

bool InputMap::Pressed(Action action) const {
    if (action == Action::Count) return false;
    const int i = ActionIndex(action);
    return RealPressed(action) ||
           (SimActive(i) && !simPrev_[static_cast<size_t>(i)]);
}

bool InputMap::Released(Action action) const {
    if (action == Action::Count) return false;
    const int i = ActionIndex(action);
    return RealReleased(action) ||
           (!SimActive(i) && simPrev_[static_cast<size_t>(i)]);
}

Vector2 InputMap::MoveAxis() const {
    float x = (Down(Action::MoveRight) ? 1.0f : 0.0f) - (Down(Action::MoveLeft) ? 1.0f : 0.0f);
    float y = (Down(Action::MoveDown) ? 1.0f : 0.0f) - (Down(Action::MoveUp) ? 1.0f : 0.0f);
    // M8：左摇杆模拟量（键盘 / 十字键 / 摇杆叠加后归一化，长度 ≤ 1）
    const int pad = ActivePad();
    if (pad >= 0) {
        const float lx = GetGamepadAxisMovement(pad, GAMEPAD_AXIS_LEFT_X);
        const float ly = GetGamepadAxisMovement(pad, GAMEPAD_AXIS_LEFT_Y);
        if (std::fabs(lx) > kPadDeadzone) x += lx;
        if (std::fabs(ly) > kPadDeadzone) y += ly;
    }
    const float len = std::sqrt(x * x + y * y);
    if (len > 1.0f) {
        x /= len;
        y /= len;
    }
    return Vector2{x, y};
}

void InputMap::SimulateHold(Action action, bool down) {
    if (action == Action::Count) return;
    simHold_[static_cast<size_t>(ActionIndex(action))] = down;
}

void InputMap::SimulatePulse(Action action) {
    if (action == Action::Count) return;
    simPulse_[static_cast<size_t>(ActionIndex(action))] = true;
}

void InputMap::ClearSimulated() {
    simHold_.fill(false);
    simPulse_.fill(false);
    simPrev_.fill(false);
}

void InputMap::EndFrame() {
    for (int i = 0; i < kActionCount; ++i) {
        const size_t idx = static_cast<size_t>(i);
        simPrev_[idx] = simHold_[idx] || simPulse_[idx];
        simPulse_[idx] = false;
    }
}

std::string_view InputMap::ActionName(Action action) {
    switch (action) {
        case Action::MoveUp: return "MoveUp";
        case Action::MoveDown: return "MoveDown";
        case Action::MoveLeft: return "MoveLeft";
        case Action::MoveRight: return "MoveRight";
        case Action::Attack: return "Attack";
        case Action::Teleport: return "Teleport";
        case Action::Domain: return "Domain";
        case Action::Dodge: return "Dodge";
        case Action::Interact: return "Interact";
        case Action::TeamCommand: return "TeamCommand";
        case Action::QuestPanel: return "QuestPanel";
        case Action::Confirm: return "Confirm";
        case Action::Pause: return "Pause";
        case Action::ToggleFullscreen: return "ToggleFullscreen";
        case Action::DebugOverlay: return "DebugOverlay";
        case Action::DebugTeleport: return "DebugTeleport";
        case Action::DebugShake: return "DebugShake";
        case Action::DebugDeath: return "DebugDeath";
        case Action::DebugEnding: return "DebugEnding";
        case Action::DebugHurt: return "DebugHurt";
        case Action::DebugXp: return "DebugXp";
        case Action::DebugRace: return "DebugRace";
        case Action::DebugRed: return "DebugRed";
        case Action::DebugAlly: return "DebugAlly";
        case Action::UseHeal: return "UseHeal";
        case Action::UseMp: return "UseMp";
        case Action::DebugMap: return "DebugMap";
        case Action::DebugStory: return "DebugStory";
        default: return "Unknown";
    }
}

bool InputMap::ActionFromName(std::string_view name, Action& out) {
    for (int i = 0; i < kActionCount; ++i) {
        const Action a = static_cast<Action>(i);
        if (ActionName(a) == name) {
            out = a;
            return true;
        }
    }
    return false;
}

bool ParseInputScript(std::string_view script, std::vector<InputScriptEvent>& out,
                      std::string* error) {
    out.clear();
    auto fail = [&](const std::string& msg) {
        if (error != nullptr) *error = msg;
        return false;
    };

    size_t pos = 0;
    while (pos < script.size()) {
        size_t end = script.find(';', pos);
        if (end == std::string_view::npos) end = script.size();
        std::string_view item = Trim(script.substr(pos, end - pos));
        pos = end + 1;
        if (item.empty()) continue;

        const size_t c1 = item.find(':');
        const size_t c2 = (c1 == std::string_view::npos) ? std::string_view::npos
                                                          : item.find(':', c1 + 1);
        if (c1 == std::string_view::npos || c2 == std::string_view::npos) {
            return fail("script item must be frame:Action:down|up|press -> " + std::string(item));
        }

        const std::string frameStr(item.substr(0, c1));
        const std::string_view actionStr = Trim(item.substr(c1 + 1, c2 - c1 - 1));
        const std::string_view modeStr = Trim(item.substr(c2 + 1));

        char* endPtr = nullptr;
        const long frame = std::strtol(frameStr.c_str(), &endPtr, 10);
        if (endPtr == frameStr.c_str() || *endPtr != '\0' || frame < 0) {
            return fail("bad frame number: " + frameStr);
        }

        Action action = Action::Count;
        if (!InputMap::ActionFromName(actionStr, action)) {
            return fail("unknown action: " + std::string(actionStr));
        }

        InputScriptEvent ev;
        ev.frame = static_cast<int>(frame);
        ev.action = action;
        if (modeStr == "down") ev.mode = InputScriptEvent::Mode::Down;
        else if (modeStr == "up") ev.mode = InputScriptEvent::Mode::Up;
        else if (modeStr == "press") ev.mode = InputScriptEvent::Mode::Press;
        else return fail("unknown mode: " + std::string(modeStr));
        out.push_back(ev);
    }

    std::stable_sort(out.begin(), out.end(), [](const InputScriptEvent& a, const InputScriptEvent& b) {
        return a.frame < b.frame;
    });
    return true;
}

// ---------------------------------------------------------------------------
// M6：按键显示名 / 键位设置用名称
// ---------------------------------------------------------------------------

int ConnectedGamepads() {
    int count = 0;
    for (int i = 0; i < kMaxPads; ++i) {
        if (IsGamepadAvailable(i)) ++count;
    }
    return count;
}

std::string GamepadDisplayName(int index) {
    if (index < 0 || index >= kMaxPads || !IsGamepadAvailable(index)) return std::string();
    const char* name = GetGamepadName(index);
    return (name != nullptr && name[0] != '\0') ? std::string(name) : std::string("Gamepad");
}

std::string KeyDisplayName(int key) {
    if (key == kKeyNone) return "未绑定";
    if (key <= kMouseKeyBase) {
        const int btn = kMouseKeyBase - key;
        if (btn == MOUSE_BUTTON_LEFT) return "鼠标左键";
        if (btn == MOUSE_BUTTON_RIGHT) return "鼠标右键";
        if (btn == MOUSE_BUTTON_MIDDLE) return "鼠标中键";
        return "鼠标键";
    }
    if (key >= KEY_A && key <= KEY_Z) return std::string(1, static_cast<char>('A' + (key - KEY_A)));
    if (key >= KEY_ZERO && key <= KEY_NINE) return std::string(1, static_cast<char>('0' + (key - KEY_ZERO)));
    switch (key) {
        case KEY_SPACE: return "空格";
        case KEY_LEFT_SHIFT: return "Shift";
        case KEY_RIGHT_SHIFT: return "右Shift";
        case KEY_LEFT_CONTROL: return "Ctrl";
        case KEY_RIGHT_CONTROL: return "右Ctrl";
        case KEY_LEFT_ALT: return "Alt";
        case KEY_TAB: return "Tab";
        case KEY_ENTER: return "Enter";
        case KEY_ESCAPE: return "Esc";
        case KEY_UP: return "↑";
        case KEY_DOWN: return "↓";
        case KEY_LEFT: return "←";
        case KEY_RIGHT: return "→";
        case KEY_COMMA: return ",";
        case KEY_PERIOD: return ".";
        case KEY_SLASH: return "/";
        case KEY_SEMICOLON: return ";";
        case KEY_F1: return "F1";
        case KEY_F2: return "F2";
        case KEY_F3: return "F3";
        case KEY_F4: return "F4";
        case KEY_F5: return "F5";
        case KEY_F6: return "F6";
        default: return "按键" + std::to_string(key);
    }
}

int KeyFromName(std::string_view name) {
    if (name.empty()) return kKeyNone;
    std::string up(name);
    for (char& c : up) {
        if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    }
    if (up.size() == 1) {
        const char c = up[0];
        if (c >= 'A' && c <= 'Z') return KEY_A + (c - 'A');
        if (c >= '0' && c <= '9') return KEY_ZERO + (c - '0');
        if (c == ',') return KEY_COMMA;
        if (c == '.') return KEY_PERIOD;
        if (c == '/') return KEY_SLASH;
        if (c == ';') return KEY_SEMICOLON;
    }
    if (up == "SPACE") return KEY_SPACE;
    if (up == "LSHIFT" || up == "SHIFT") return KEY_LEFT_SHIFT;
    if (up == "RSHIFT") return KEY_RIGHT_SHIFT;
    if (up == "LCTRL" || up == "CTRL") return KEY_LEFT_CONTROL;
    if (up == "LALT" || up == "ALT") return KEY_LEFT_ALT;
    if (up == "UP") return KEY_UP;
    if (up == "DOWN") return KEY_DOWN;
    if (up == "LEFT") return KEY_LEFT;
    if (up == "RIGHT") return KEY_RIGHT;
    if (up == "TAB") return KEY_TAB;
    if (up == "ENTER" || up == "RETURN") return KEY_ENTER;
    if (up == "ESC" || up == "ESCAPE") return KEY_ESCAPE;
    if (up == "MOUSE_LEFT" || up == "LMB") return MouseKey(MOUSE_BUTTON_LEFT);
    if (up == "MOUSE_RIGHT" || up == "RMB") return MouseKey(MOUSE_BUTTON_RIGHT);
    if (up == "MOUSE_MIDDLE" || up == "MMB") return MouseKey(MOUSE_BUTTON_MIDDLE);
    return kKeyNone;
}

std::string_view ActionDisplayName(Action action) {
    switch (action) {
        case Action::MoveUp: return "向上移动";
        case Action::MoveDown: return "向下移动";
        case Action::MoveLeft: return "向左移动";
        case Action::MoveRight: return "向右移动";
        case Action::Attack: return "攻击（爪击）";
        case Action::Teleport: return "传送";
        case Action::Domain: return "灵质领域";
        case Action::Dodge: return "闪避";
        case Action::Interact: return "交互（对话 / 调查）";
        case Action::TeamCommand: return "队友指令";
        case Action::UseHeal: return "使用回春丹";
        case Action::UseMp: return "使用聚灵丹";
        default: return "动作";
    }
}

}  // namespace zszm