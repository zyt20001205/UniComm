#include "terminal/module/terminalCast.h"

template<>
QColor uni_cast<QColor, GhosttyColorRgb>(const GhosttyColorRgb &s, int) {
    return {s.r, s.g, s.b};
}

template<>
GhosttyColorRgb uni_cast<GhosttyColorRgb, QColor>(const QColor &s, int) {
    return {static_cast<uint8_t>(s.red()), static_cast<uint8_t>(s.green()), static_cast<uint8_t>(s.blue())};
}

template<>
QString uni_cast<QString, GhosttyString>(const GhosttyString &s, int) {
    return QString::fromUtf8(reinterpret_cast<const char *>(s.ptr), static_cast<qsizetype>(s.len));
}

template<>
GhosttyString uni_cast<GhosttyString, QByteArray>(const QByteArray &s, int) {
    return {reinterpret_cast<const uint8_t *>(s.constData()), static_cast<size_t>(s.size())};
}

template<>
GhosttyMods uni_cast<GhosttyMods, Qt::KeyboardModifiers>(const Qt::KeyboardModifiers &s, int) {
    GhosttyMods mods{};
    if (s & Qt::ShiftModifier) mods |= GHOSTTY_MODS_SHIFT;
    if (s & Qt::ControlModifier) mods |= GHOSTTY_MODS_CTRL;
    if (s & Qt::AltModifier) mods |= GHOSTTY_MODS_ALT;
    if (s & Qt::MetaModifier) mods |= GHOSTTY_MODS_SUPER;
    return mods;
}

template<>
GhosttyMouseButton uni_cast<GhosttyMouseButton, Qt::MouseButton>(const Qt::MouseButton &s, int) {
    switch (s) {
        case Qt::LeftButton: return GHOSTTY_MOUSE_BUTTON_LEFT;
        case Qt::MiddleButton: return GHOSTTY_MOUSE_BUTTON_MIDDLE;
        case Qt::RightButton: return GHOSTTY_MOUSE_BUTTON_RIGHT;
        default: return GHOSTTY_MOUSE_BUTTON_UNKNOWN;
    }
}

template<>
GhosttyKey uni_cast<GhosttyKey, int>(const int &s, int) {
    if (s >= Qt::Key_A && s <= Qt::Key_Z) return static_cast<GhosttyKey>(GHOSTTY_KEY_A + s - Qt::Key_A);
    if (s >= Qt::Key_0 && s <= Qt::Key_9) return static_cast<GhosttyKey>(GHOSTTY_KEY_DIGIT_0 + s - Qt::Key_0);
    if (s >= Qt::Key_F1 && s <= Qt::Key_F25) return static_cast<GhosttyKey>(GHOSTTY_KEY_F1 + s - Qt::Key_F1);
    switch (s) {
        case Qt::Key_Return: return GHOSTTY_KEY_ENTER;
        case Qt::Key_Enter: return GHOSTTY_KEY_NUMPAD_ENTER;
        case Qt::Key_Tab: return GHOSTTY_KEY_TAB;
        case Qt::Key_Backtab: return GHOSTTY_KEY_TAB;
        case Qt::Key_Escape: return GHOSTTY_KEY_ESCAPE;
        case Qt::Key_Backspace: return GHOSTTY_KEY_BACKSPACE;
        case Qt::Key_Delete: return GHOSTTY_KEY_DELETE;
        case Qt::Key_Insert: return GHOSTTY_KEY_INSERT;
        case Qt::Key_Home: return GHOSTTY_KEY_HOME;
        case Qt::Key_End: return GHOSTTY_KEY_END;
        case Qt::Key_PageUp: return GHOSTTY_KEY_PAGE_UP;
        case Qt::Key_PageDown: return GHOSTTY_KEY_PAGE_DOWN;
        case Qt::Key_Up: return GHOSTTY_KEY_ARROW_UP;
        case Qt::Key_Down: return GHOSTTY_KEY_ARROW_DOWN;
        case Qt::Key_Left: return GHOSTTY_KEY_ARROW_LEFT;
        case Qt::Key_Right: return GHOSTTY_KEY_ARROW_RIGHT;
        case Qt::Key_Space: return GHOSTTY_KEY_SPACE;
        case Qt::Key_QuoteLeft: return GHOSTTY_KEY_BACKQUOTE;
        case Qt::Key_Minus: return GHOSTTY_KEY_MINUS;
        case Qt::Key_Equal: return GHOSTTY_KEY_EQUAL;
        case Qt::Key_BracketLeft: return GHOSTTY_KEY_BRACKET_LEFT;
        case Qt::Key_BracketRight: return GHOSTTY_KEY_BRACKET_RIGHT;
        case Qt::Key_Backslash: return GHOSTTY_KEY_BACKSLASH;
        case Qt::Key_Semicolon: return GHOSTTY_KEY_SEMICOLON;
        case Qt::Key_Apostrophe: return GHOSTTY_KEY_QUOTE;
        case Qt::Key_Comma: return GHOSTTY_KEY_COMMA;
        case Qt::Key_Period: return GHOSTTY_KEY_PERIOD;
        case Qt::Key_Slash: return GHOSTTY_KEY_SLASH;
        case Qt::Key_Control: return GHOSTTY_KEY_CONTROL_LEFT;
        case Qt::Key_Shift: return GHOSTTY_KEY_SHIFT_LEFT;
        case Qt::Key_Alt: return GHOSTTY_KEY_ALT_LEFT;
        case Qt::Key_Meta: return GHOSTTY_KEY_META_LEFT;
        default: return GHOSTTY_KEY_UNIDENTIFIED;
    }
}
