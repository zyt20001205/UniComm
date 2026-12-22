#include "terminal/module/terminalCast.h"

// color
template<>
QColor uni_cast<QColor, GhosttyColorRgb>(const GhosttyColorRgb &from) {
    return {from.r, from.g, from.b};
}

template<>
GhosttyColorRgb uni_cast<GhosttyColorRgb, QColor>(const QColor &from) {
    return {static_cast<uint8_t>(from.red()), static_cast<uint8_t>(from.green()), static_cast<uint8_t>(from.blue())};
}

// point
template<>
GhosttyPoint uni_cast<GhosttyPoint>(const QPointF &from, const GhosttySizeReportSize &size) {
    const GhosttyPointCoordinate coordinate{
        static_cast<uint16_t>(qBound(0, qFloor(from.x() / size.cell_width), size.columns - 1)),
        static_cast<uint32_t>(qBound(0, qFloor(from.y() / size.cell_height), size.rows - 1))
    };
    return {GHOSTTY_POINT_TAG_VIEWPORT, {coordinate}};
}

template<>
GhosttySurfacePosition uni_cast<GhosttySurfacePosition, QPointF>(const QPointF &from) {
    return {from.x(), from.y()};
}

// string
template<>
QString uni_cast<QString, GhosttyString>(const GhosttyString &from) {
    return QString::fromUtf8(reinterpret_cast<const char *>(from.ptr), static_cast<qsizetype>(from.len));
}

template<>
GhosttyString uni_cast<GhosttyString, QByteArray>(const QByteArray &from) {
    return {reinterpret_cast<const uint8_t *>(from.constData()), static_cast<size_t>(from.size())};
}

// key
template<>
GhosttyKeyEvent uni_cast<GhosttyKeyEvent>(const QKeyEvent &from, QByteArray &text) {
    GhosttyKeyEvent to{};
    if (ghostty_key_event_new(nullptr, &to) != GHOSTTY_SUCCESS) return nullptr;
    const auto action = from.type() == QEvent::KeyRelease ? GHOSTTY_KEY_ACTION_RELEASE : from.isAutoRepeat() ? GHOSTTY_KEY_ACTION_REPEAT : GHOSTTY_KEY_ACTION_PRESS;
    auto modifiers = from.modifiers();
    if (from.key() == Qt::Key_Backtab) modifiers |= Qt::ShiftModifier;
    ghostty_key_event_set_action(to, action);
    ghostty_key_event_set_key(to, uni_cast<GhosttyKey>(from.key()));
    ghostty_key_event_set_mods(to, uni_cast<GhosttyMods>(modifiers));
    if (from.key() >= Qt::Key_Space && from.key() <= Qt::Key_AsciiTilde)
        ghostty_key_event_set_unshifted_codepoint(to, QChar(from.key()).toLower().unicode());

    // Windows may already supply a control character. Let the encoder apply Ctrl once.
    const auto input = from.text();
    text = input.toUtf8();
    if (!input.isEmpty() && input.front().unicode() >= 0x20 && input.front().unicode() != 0x7f) {
        ghostty_key_event_set_utf8(to, uni_cast<GhosttyString>(text));
        ghostty_key_event_set_consumed_mods(to, GHOSTTY_MODS_SHIFT);
    }
    return to;
}

template<>
GhosttyKey uni_cast<GhosttyKey, int>(const int &from) {
    if (from >= Qt::Key_A && from <= Qt::Key_Z) return static_cast<GhosttyKey>(GHOSTTY_KEY_A + from - Qt::Key_A);
    if (from >= Qt::Key_0 && from <= Qt::Key_9) return static_cast<GhosttyKey>(GHOSTTY_KEY_DIGIT_0 + from - Qt::Key_0);
    if (from >= Qt::Key_F1 && from <= Qt::Key_F25) return static_cast<GhosttyKey>(GHOSTTY_KEY_F1 + from - Qt::Key_F1);
    switch (from) {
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

template<>
GhosttyMods uni_cast<GhosttyMods, Qt::KeyboardModifiers>(const Qt::KeyboardModifiers &from) {
    GhosttyMods mods{};
    if (from & Qt::ShiftModifier) mods |= GHOSTTY_MODS_SHIFT;
    if (from & Qt::ControlModifier) mods |= GHOSTTY_MODS_CTRL;
    if (from & Qt::AltModifier) mods |= GHOSTTY_MODS_ALT;
    if (from & Qt::MetaModifier) mods |= GHOSTTY_MODS_SUPER;
    return mods;
}

// mouse
template<>
GhosttyMouseEvent uni_cast<GhosttyMouseEvent>(const QSinglePointEvent &from, const int wheelLines) {
    GhosttyMouseAction action;
    auto button = uni_cast<GhosttyMouseButton>(from.button());
    switch (from.type()) {
        case QEvent::MouseButtonPress:
        case QEvent::MouseButtonDblClick:
            action = GHOSTTY_MOUSE_ACTION_PRESS;
            break;
        case QEvent::MouseButtonRelease:
            action = GHOSTTY_MOUSE_ACTION_RELEASE;
            break;
        case QEvent::MouseMove:
        case QEvent::HoverMove:
            action = GHOSTTY_MOUSE_ACTION_MOTION;
            if (from.buttons().testFlag(Qt::LeftButton)) button = GHOSTTY_MOUSE_BUTTON_LEFT;
            else if (from.buttons().testFlag(Qt::RightButton)) button = GHOSTTY_MOUSE_BUTTON_RIGHT;
            else if (from.buttons().testFlag(Qt::MiddleButton)) button = GHOSTTY_MOUSE_BUTTON_MIDDLE;
            break;
        case QEvent::Wheel:
            if (!wheelLines) return nullptr;
            action = GHOSTTY_MOUSE_ACTION_PRESS;
            button = wheelLines > 0 ? GHOSTTY_MOUSE_BUTTON_FOUR : GHOSTTY_MOUSE_BUTTON_FIVE;
            break;
        default: return nullptr;
    }

    GhosttyMouseEvent to{};
    if (ghostty_mouse_event_new(nullptr, &to) != GHOSTTY_SUCCESS) return nullptr;
    ghostty_mouse_event_set_action(to, action);
    if (button != GHOSTTY_MOUSE_BUTTON_UNKNOWN) ghostty_mouse_event_set_button(to, button);
    ghostty_mouse_event_set_mods(to, uni_cast<GhosttyMods>(from.modifiers()));
    ghostty_mouse_event_set_position(to, {static_cast<float>(from.position().x()), static_cast<float>(from.position().y())});
    return to;
}

template<>
GhosttyMouseButton uni_cast<GhosttyMouseButton, Qt::MouseButton>(const Qt::MouseButton &from) {
    switch (from) {
        case Qt::LeftButton: return GHOSTTY_MOUSE_BUTTON_LEFT;
        case Qt::MiddleButton: return GHOSTTY_MOUSE_BUTTON_MIDDLE;
        case Qt::RightButton: return GHOSTTY_MOUSE_BUTTON_RIGHT;
        default: return GHOSTTY_MOUSE_BUTTON_UNKNOWN;
    }
}
