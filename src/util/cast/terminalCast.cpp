#include "util/cast/terminalCast.h"

// color
template<>
QColor uni_cast<QColor, GhosttyColorRgb>(const GhosttyColorRgb &from) {
    return {from.r, from.g, from.b};
}

template<>
GhosttyColorRgb uni_cast<GhosttyColorRgb, QColor>(const QColor &from) {
    return {static_cast<uint8_t>(from.red()), static_cast<uint8_t>(from.green()), static_cast<uint8_t>(from.blue())};
}

// cursor
template<>
QRect uni_cast<QRect>(const GhosttyRenderStateCursor &from, const QSize &cellSize) {
    if (!from.viewport_has_value) return {};
    const int col = from.viewport_x - (from.wide_tail ? 1 : 0);
    return {col * cellSize.width(), from.viewport_y * cellSize.height(), cellSize.width(), cellSize.height()};
}

// formatter
template<>
QString uni_cast<QString>(const GhosttySelection &from, const GhosttyTerminal terminal) {
    if (!from.start.node || !from.end.node) return {};
    GhosttyFormatter formatter{};
    if (ghostty_formatter_terminal_new(nullptr, &formatter, terminal) != GHOSTTY_SUCCESS) return {};
    const bool unwrap = true;
    uint8_t *data = nullptr;
    size_t len = 0;
    QString to;
    if (ghostty_formatter_set(formatter, GHOSTTY_FORMATTER_OPT_SELECTION, &from) == GHOSTTY_SUCCESS &&
        ghostty_formatter_set(formatter, GHOSTTY_FORMATTER_OPT_UNWRAP, &unwrap) == GHOSTTY_SUCCESS &&
        ghostty_formatter_format_alloc(formatter, nullptr, &data, &len) == GHOSTTY_SUCCESS) {
        to = uni_cast<QString>(GhosttyString{data, len});
        ghostty_free(nullptr, data, len);
    }
    ghostty_formatter_free(formatter);
    return to;
}

// grid ref
template<>
GhosttyGridRef uni_cast<GhosttyGridRef>(const QPointF &from, const GhosttyTerminal terminal, const GhosttySizeReportSize &size) {
    const auto point = uni_cast<GhosttyPoint>(from, size);
    GhosttyGridRef to{};
    if (ghostty_terminal_grid_ref(terminal, point, &to) != GHOSTTY_SUCCESS) return {};
    return to;
}

// image
template<>
QImage uni_cast<QImage, GhosttyKittyGraphicsImage>(const GhosttyKittyGraphicsImage &from) {
    uint32_t width{}, height{};
    GhosttyKittyImageFormat format{};
    GhosttyString pixels{};
    if (!from ||
        ghostty_kitty_graphics_image_get(from, GHOSTTY_KITTY_GRAPHICS_IMAGE_DATA_WIDTH, &width) != GHOSTTY_SUCCESS ||
        ghostty_kitty_graphics_image_get(from, GHOSTTY_KITTY_GRAPHICS_IMAGE_DATA_HEIGHT, &height) != GHOSTTY_SUCCESS ||
        ghostty_kitty_graphics_image_get(from, GHOSTTY_KITTY_GRAPHICS_IMAGE_DATA_FORMAT, &format) != GHOSTTY_SUCCESS ||
        ghostty_kitty_graphics_image_get(from, GHOSTTY_KITTY_GRAPHICS_IMAGE_DATA_PIXELS, &pixels) != GHOSTTY_SUCCESS)
        return {};

    QImage::Format imageFormat;
    switch (format) {
        case GHOSTTY_KITTY_IMAGE_FORMAT_RGB: imageFormat = QImage::Format_RGB888;
            break;
        case GHOSTTY_KITTY_IMAGE_FORMAT_RGBA: imageFormat = QImage::Format_RGBA8888;
            break;
        default: return {};
    }
    // Ghostty owns tightly packed pixels only until the next terminal mutation.
    const qsizetype stride = static_cast<qsizetype>(width) * (format == GHOSTTY_KITTY_IMAGE_FORMAT_RGB ? 3 : 4);
    return QImage(pixels.ptr, width, height, stride, imageFormat).copy();
}

template<>
TerminalImage uni_cast<TerminalImage>(const GhosttyRenderStateImageIterator &from, const QSize &cellSize) {
    GhosttyImageProtocol protocol{};
    GhosttyImageLayer layer{};
    ghostty_render_state_image_get(from, GHOSTTY_RENDER_STATE_IMAGE_DATA_PROTOCOL, &protocol);
    ghostty_render_state_image_get(from, GHOSTTY_RENDER_STATE_IMAGE_DATA_LAYER, &layer);
    if (protocol != GHOSTTY_IMAGE_PROTOCOL_KITTY || layer != GHOSTTY_IMAGE_LAYER_ABOVE_TEXT) return {};

    uint32_t offsetX{}, offsetY{}, width{}, height{}, x{}, y{}, sourceWidth{}, sourceHeight{};
    int32_t col{}, row{};
    TerminalImage to;
    ghostty_render_state_image_get(from, GHOSTTY_RENDER_STATE_IMAGE_DATA_IMAGE_ID, &to.id);
    ghostty_render_state_image_get(from, GHOSTTY_RENDER_STATE_IMAGE_DATA_IMAGE_GENERATION, &to.generation);
    ghostty_render_state_image_get(from, GHOSTTY_RENDER_STATE_IMAGE_DATA_Z, &to.z);
    ghostty_render_state_image_get(from, GHOSTTY_RENDER_STATE_IMAGE_DATA_VIEWPORT_COL, &col);
    ghostty_render_state_image_get(from, GHOSTTY_RENDER_STATE_IMAGE_DATA_VIEWPORT_ROW, &row);
    ghostty_render_state_image_get(from, GHOSTTY_RENDER_STATE_IMAGE_DATA_CELL_OFFSET_X, &offsetX);
    ghostty_render_state_image_get(from, GHOSTTY_RENDER_STATE_IMAGE_DATA_CELL_OFFSET_Y, &offsetY);
    ghostty_render_state_image_get(from, GHOSTTY_RENDER_STATE_IMAGE_DATA_PIXEL_WIDTH, &width);
    ghostty_render_state_image_get(from, GHOSTTY_RENDER_STATE_IMAGE_DATA_PIXEL_HEIGHT, &height);
    ghostty_render_state_image_get(from, GHOSTTY_RENDER_STATE_IMAGE_DATA_SOURCE_X, &x);
    ghostty_render_state_image_get(from, GHOSTTY_RENDER_STATE_IMAGE_DATA_SOURCE_Y, &y);
    ghostty_render_state_image_get(from, GHOSTTY_RENDER_STATE_IMAGE_DATA_SOURCE_WIDTH, &sourceWidth);
    ghostty_render_state_image_get(from, GHOSTTY_RENDER_STATE_IMAGE_DATA_SOURCE_HEIGHT, &sourceHeight);

    to.source = QRectF(x, y, sourceWidth, sourceHeight);
    to.target = QRectF(qreal(col) * cellSize.width() + offsetX, qreal(row) * cellSize.height() + offsetY, width, height);
    return to;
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

template<>
QString uni_cast<QString, GhosttyRenderStateRowCells>(const GhosttyRenderStateRowCells &from) {
    uint8_t bytes[64];
    GhosttyBuffer buffer{bytes, sizeof(bytes)};
    const auto result = ghostty_render_state_row_cells_get(from, GHOSTTY_RENDER_STATE_ROW_CELLS_DATA_GRAPHEMES_UTF8, &buffer);
    if (result == GHOSTTY_SUCCESS)
        return QString::fromUtf8(reinterpret_cast<const char *>(bytes), static_cast<qsizetype>(buffer.len));
    if (result != GHOSTTY_OUT_OF_SPACE) return {};
    QByteArray data(static_cast<qsizetype>(buffer.len), Qt::Uninitialized);
    buffer.ptr = reinterpret_cast<uint8_t *>(data.data());
    buffer.cap = buffer.len;
    if (ghostty_render_state_row_cells_get(from, GHOSTTY_RENDER_STATE_ROW_CELLS_DATA_GRAPHEMES_UTF8, &buffer) != GHOSTTY_SUCCESS) return {};
    return QString::fromUtf8(data);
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
    const auto buttons = from.type() == QEvent::MouseMove ? from.buttons() : Qt::MouseButtons(from.button());
    auto button = uni_cast<GhosttyMouseButton>(buttons);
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
GhosttyMouseButton uni_cast<GhosttyMouseButton, Qt::MouseButtons>(const Qt::MouseButtons &from) {
    if (from.testFlag(Qt::LeftButton)) return GHOSTTY_MOUSE_BUTTON_LEFT;
    if (from.testFlag(Qt::RightButton)) return GHOSTTY_MOUSE_BUTTON_RIGHT;
    if (from.testFlag(Qt::MiddleButton)) return GHOSTTY_MOUSE_BUTTON_MIDDLE;
    return GHOSTTY_MOUSE_BUTTON_UNKNOWN;
}

// selection gesture
template<>
GhosttySelectionGestureEvent uni_cast<GhosttySelectionGestureEvent>(const TerminalSelectionEvent &from, const GhosttyTerminal terminal, const GhosttySizeReportSize &size) {
    const bool tick = from.type == GHOSTTY_SELECTION_GESTURE_EVENT_TYPE_AUTOSCROLL_TICK;
    GhosttyGridRef ref{};
    if (!tick) {
        ref = uni_cast<GhosttyGridRef>(from.position, terminal, size);
        if (!ref.node) return nullptr;
    }

    GhosttySelectionGestureEvent to{};
    if (ghostty_selection_gesture_event_new(nullptr, &to, from.type) != GHOSTTY_SUCCESS) return nullptr;
    if (tick) {
        const auto point = uni_cast<GhosttyPoint>(from.position, size);
        ghostty_selection_gesture_event_set(to, GHOSTTY_SELECTION_GESTURE_EVENT_OPT_VIEWPORT, &point.value.coordinate);
    } else {
        ghostty_selection_gesture_event_set(to, GHOSTTY_SELECTION_GESTURE_EVENT_OPT_REF, &ref);
    }

    if (from.type == GHOSTTY_SELECTION_GESTURE_EVENT_TYPE_RELEASE) return to;
    const auto pos = uni_cast<GhosttySurfacePosition>(from.position);
    ghostty_selection_gesture_event_set(to, GHOSTTY_SELECTION_GESTURE_EVENT_OPT_POSITION, &pos);
    if (from.type == GHOSTTY_SELECTION_GESTURE_EVENT_TYPE_PRESS) {
        ghostty_selection_gesture_event_set(to, GHOSTTY_SELECTION_GESTURE_EVENT_OPT_REPEAT_DISTANCE, &from.distance);
        ghostty_selection_gesture_event_set(to, GHOSTTY_SELECTION_GESTURE_EVENT_OPT_TIME_NS, &from.timeNs);
        ghostty_selection_gesture_event_set(to, GHOSTTY_SELECTION_GESTURE_EVENT_OPT_REPEAT_INTERVAL_NS, &from.intervalNs);
    } else {
        const GhosttySelectionGestureGeometry geometry{size.columns, size.cell_width, 0, size.cell_height * size.rows};
        ghostty_selection_gesture_event_set(to, GHOSTTY_SELECTION_GESTURE_EVENT_OPT_GEOMETRY, &geometry);
        ghostty_selection_gesture_event_set(to, GHOSTTY_SELECTION_GESTURE_EVENT_OPT_RECTANGLE, &from.rectangle);
    }
    return to;
}
