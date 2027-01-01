#include "terminal/module/terminalCore.h"

#include <QMimeData>

// public
TerminalCore::TerminalCore() {
    if (ghostty_terminal_new(nullptr, &m_terminal, m_size.columns, m_size.rows) != GHOSTTY_SUCCESS ||
        ghostty_key_encoder_new(nullptr, &m_keyEncoder) != GHOSTTY_SUCCESS ||
        ghostty_mouse_encoder_new(nullptr, &m_mouseEncoder) != GHOSTTY_SUCCESS ||
        ghostty_selection_gesture_new(nullptr, &m_gesture) != GHOSTTY_SUCCESS)
        qFatal("Failed to allocate Ghostty terminal");

    defaultCursorBlinkSet(true);
    scrollbackMaxBytesSet(10'000'000);
    modeSet(GHOSTTY_MODE_CURSOR_BLINKING, true);

    ghostty_terminal_set(m_terminal, GHOSTTY_TERMINAL_OPT_USERDATA, this);
    ghostty_terminal_set(m_terminal, GHOSTTY_TERMINAL_OPT_WRITE_PTY, reinterpret_cast<const void *>(writePtyCallback));
    ghostty_terminal_set(m_terminal, GHOSTTY_TERMINAL_OPT_BELL, reinterpret_cast<const void *>(bellCallback));
    ghostty_terminal_set(m_terminal, GHOSTTY_TERMINAL_OPT_TITLE_CHANGED, reinterpret_cast<const void *>(titleChangedCallback));
    ghostty_terminal_set(m_terminal, GHOSTTY_TERMINAL_OPT_SIZE, reinterpret_cast<const void *>(sizeCallback));
    ghostty_terminal_set(m_terminal, GHOSTTY_TERMINAL_OPT_CLIPBOARD_WRITE, reinterpret_cast<const void *>(clipboardWriteCallback));
    ghostty_terminal_set(m_terminal, GHOSTTY_TERMINAL_OPT_RENDER_HOLD, reinterpret_cast<const void *>(renderHoldCallback));
}

TerminalCore::~TerminalCore() {
    ghostty_selection_gesture_free(m_gesture, m_terminal);
    ghostty_mouse_encoder_free(m_mouseEncoder);
    ghostty_key_encoder_free(m_keyEncoder);
    ghostty_terminal_free(m_terminal);
}

// public: terminal option
void TerminalCore::colorForegroundSet(const QColor &color) const {
    const auto fg = uni_cast<GhosttyColorRgb>(color);
    ghostty_terminal_set(m_terminal, GHOSTTY_TERMINAL_OPT_COLOR_FOREGROUND, &fg);
}

void TerminalCore::colorBackgroundSet(const QColor &color) const {
    const auto bg = uni_cast<GhosttyColorRgb>(color);
    ghostty_terminal_set(m_terminal, GHOSTTY_TERMINAL_OPT_COLOR_BACKGROUND, &bg);
}

void TerminalCore::selectionSet(const GhosttySelection *selection) const {
    ghostty_terminal_set(m_terminal, GHOSTTY_TERMINAL_OPT_SELECTION, selection);
}

void TerminalCore::defaultCursorBlinkSet(const bool enabled) const {
    ghostty_terminal_set(m_terminal, GHOSTTY_TERMINAL_OPT_DEFAULT_CURSOR_BLINK, &enabled);
}

void TerminalCore::scrollbackMaxBytesSet(const size_t bytes) const {
    ghostty_terminal_set(m_terminal, GHOSTTY_TERMINAL_OPT_SCROLLBACK_MAX_BYTES, &bytes);
}

void TerminalCore::modeSet(const GhosttyMode mode, const bool enabled) const {
    const GhosttyTerminalModeConfig config{mode, enabled};
    ghostty_terminal_set(m_terminal, GHOSTTY_TERMINAL_OPT_MODE, &config);
}

void TerminalCore::resizePullScrollbackSet(const bool enabled) const {
    ghostty_terminal_set(m_terminal, GHOSTTY_TERMINAL_OPT_RESIZE_PULL_SCROLLBACK, &enabled);
}

// public: terminal data
GhosttyTerminalScreen TerminalCore::activeScreenGet() const {
    GhosttyTerminalScreen screen{};
    ghostty_terminal_get(m_terminal, GHOSTTY_TERMINAL_DATA_ACTIVE_SCREEN, &screen);
    return screen;
}

GhosttyTerminalScrollbar TerminalCore::scrollbarGet() const {
    GhosttyTerminalScrollbar bar{};
    ghostty_terminal_get(m_terminal, GHOSTTY_TERMINAL_DATA_SCROLLBAR, &bar);
    return bar;
}

bool TerminalCore::mouseTrackingGet() const {
    bool enabled = false;
    ghostty_terminal_get(m_terminal, GHOSTTY_TERMINAL_DATA_MOUSE_TRACKING, &enabled);
    return enabled;
}

QString TerminalCore::titleGet() const {
    GhosttyString title{};
    ghostty_terminal_get(m_terminal, GHOSTTY_TERMINAL_DATA_TITLE, &title);
    return uni_cast<QString>(title);
}

GhosttySelection TerminalCore::selectionGet() const {
    GhosttySelection selection{};
    if (ghostty_terminal_get(m_terminal, GHOSTTY_TERMINAL_DATA_SELECTION, &selection) != GHOSTTY_SUCCESS) return {};
    return selection;
}

bool TerminalCore::modeGet(const GhosttyMode mode) const {
    GhosttyTerminalModeConfig config{mode};
    ghostty_terminal_get(m_terminal, GHOSTTY_TERMINAL_DATA_MODE, &config);
    return config.value;
}

// public: terminal
void TerminalCore::resize(const QSize &grid, const QSize &cell) {
    const auto rows = static_cast<uint16_t>(grid.height());
    const auto cols = static_cast<uint16_t>(grid.width());
    const auto width = static_cast<uint32_t>(cell.width());
    const auto height = static_cast<uint32_t>(cell.height());
    if (m_size.rows == rows && m_size.columns == cols && m_size.cell_width == width && m_size.cell_height == height) return;
    if (ghostty_terminal_resize(m_terminal, cols, rows, width, height) != GHOSTTY_SUCCESS) return;
    m_size = {rows, cols, width, height};
    const GhosttyMouseEncoderSize size{sizeof(size), cols * width, rows * height, width, height};
    ghostty_mouse_encoder_set(m_mouseEncoder, GHOSTTY_MOUSE_ENCODER_OPT_SIZE, &size);
}

void TerminalCore::vtWrite(const QByteArray &data) const {
    const auto bytes = uni_cast<GhosttyString>(data);
    ghostty_terminal_vt_write(m_terminal, bytes.ptr, bytes.len);
}

void TerminalCore::scrollViewport(const GhosttyTerminalScrollViewport behavior) const {
    ghostty_terminal_scroll_viewport(m_terminal, behavior);
}

void TerminalCore::paste(const QMimeData &mime) const {
    auto formats = mime.formats();
    // Qt can expose a URL list as text without advertising text/plain.
    if (!formats.contains(QStringLiteral("text/plain")) && mime.hasText()) formats.append(QStringLiteral("text/plain"));
    if (formats.isEmpty()) return;

    // Ghostty borrows the UTF-8 names until ghostty_terminal_paste returns.
    QList<QByteArray> names;
    QList<GhosttyString> mimes;
    names.reserve(formats.size());
    mimes.reserve(formats.size());
    for (const auto &format : formats) {
        names.append(format.toUtf8());
        mimes.append(uni_cast<GhosttyString>(names.constLast()));
    }

    GhosttyPaste paste{sizeof(paste)};
    paste.source = GHOSTTY_PASTE_SOURCE_CLIPBOARD;
    paste.mimes = mimes.constData();
    paste.mimes_len = static_cast<size_t>(mimes.size());
    paste.reader = {
        [](void *user, const GhosttyString requested, const GhosttyWriter writer) {
            const auto *clipboard = static_cast<const QMimeData *>(user);
            const auto bytes = clipboard->data(uni_cast<QString>(requested));
            const auto data = uni_cast<GhosttyString>(bytes);
            return writer.write(writer.userdata, data.ptr, data.len);
        },
        const_cast<QMimeData *>(&mime)
    };
    // Invoked only from an explicit paste action, including multiline input.
    paste.allow_unsafe = true;
    ghostty_terminal_paste(m_terminal, &paste, nullptr);
}

// public: grid ref
QUrl TerminalCore::hyperlinkUriGet(const QPointF &position) const {
    if (position.x() < 0 || position.y() < 0 || position.x() >= m_size.columns * m_size.cell_width || position.y() >= m_size.rows * m_size.cell_height) return {};
    const auto ref = uni_cast<GhosttyGridRef>(position, m_terminal, m_size);
    size_t len = 0;
    if (ghostty_grid_ref_hyperlink_uri(&ref, nullptr, 0, &len) != GHOSTTY_OUT_OF_SPACE) return {};
    QByteArray uri(static_cast<qsizetype>(len), Qt::Uninitialized);
    if (ghostty_grid_ref_hyperlink_uri(&ref, reinterpret_cast<uint8_t *>(uri.data()), len, &len) != GHOSTTY_SUCCESS) return {};
    return QUrl::fromEncoded(uri);
}

// public: encoder
QByteArray TerminalCore::encode(const GhosttyFocusEvent event) const {
    if (!modeGet(GHOSTTY_MODE_FOCUS_EVENT)) return {};
    uint8_t bytes[16];
    size_t len = 0;
    if (ghostty_focus_encode(event, bytes, sizeof(bytes), &len) != GHOSTTY_SUCCESS || !len) return {};
    return QByteArray(reinterpret_cast<const char *>(bytes), static_cast<qsizetype>(len));
}

QByteArray TerminalCore::encode(const QKeyEvent &event) const {
    QByteArray text;
    const auto key = uni_cast<GhosttyKeyEvent>(event, text);
    if (!key) return {};
    ghostty_key_encoder_set_from_terminal(m_keyEncoder, m_terminal);
    QByteArray bytes(qMax<qsizetype>(256, text.size() * 16), Qt::Uninitialized);
    size_t len = 0;
    const auto result = ghostty_key_encoder_encode(m_keyEncoder, key, reinterpret_cast<uint8_t *>(bytes.data()), bytes.size(), &len);
    ghostty_key_event_free(key);
    if (result != GHOSTTY_SUCCESS || !len) return {};
    bytes.truncate(static_cast<qsizetype>(len));
    return bytes;
}

QByteArray TerminalCore::encode(const QSinglePointEvent &event, const int wheelLines) const {
    const auto mouse = uni_cast<GhosttyMouseEvent>(event, wheelLines);
    if (!mouse) return {};
    ghostty_mouse_encoder_set_from_terminal(m_mouseEncoder, m_terminal);
    const bool pressed = event.buttons() != Qt::NoButton || wheelLines != 0;
    ghostty_mouse_encoder_set(m_mouseEncoder, GHOSTTY_MOUSE_ENCODER_OPT_ANY_BUTTON_PRESSED, &pressed);
    uint8_t bytes[128];
    size_t len = 0;
    const auto result = ghostty_mouse_encoder_encode(m_mouseEncoder, mouse, bytes, sizeof(bytes), &len);
    ghostty_mouse_event_free(mouse);
    if (result != GHOSTTY_SUCCESS || !len) return {};
    return QByteArray(reinterpret_cast<const char *>(bytes), static_cast<qsizetype>(len));
}

// public: selection
void TerminalCore::selectionGestureEvent(const TerminalSelectionEvent &input) const {
    const auto event = uni_cast<GhosttySelectionGestureEvent>(input, m_terminal, m_size);
    if (!event) return;

    GhosttySelection selection{};
    const auto result = ghostty_selection_gesture_event(m_gesture, m_terminal, event, &selection);
    ghostty_selection_gesture_event_free(event);
    if (result == GHOSTTY_SUCCESS)
        selectionSet(&selection);
    else if (result == GHOSTTY_NO_VALUE && input.type == GHOSTTY_SELECTION_GESTURE_EVENT_TYPE_PRESS)
        selectionSet(nullptr);
}

bool TerminalCore::selectionGestureAutoscrollGet() const {
    GhosttySelectionGestureAutoscroll direction{};
    ghostty_selection_gesture_get(m_gesture, m_terminal, GHOSTTY_SELECTION_GESTURE_DATA_AUTOSCROLL, &direction);
    return direction != GHOSTTY_SELECTION_GESTURE_AUTOSCROLL_NONE;
}

// private: terminal callback
void TerminalCore::writePtyCallback(GhosttyTerminal, void *user, const uint8_t *data, const size_t len) {
    emit static_cast<const TerminalCore *>(user)->writePty(QByteArray(reinterpret_cast<const char *>(data), static_cast<qsizetype>(len)));
}

void TerminalCore::bellCallback(GhosttyTerminal, void *user) {
    emit static_cast<const TerminalCore *>(user)->bell();
}

void TerminalCore::titleChangedCallback(GhosttyTerminal, void *user) {
    const auto *core = static_cast<const TerminalCore *>(user);
    emit core->titleChanged(core->titleGet());
}

bool TerminalCore::sizeCallback(GhosttyTerminal, void *user, GhosttySizeReportSize *size) {
    *size = static_cast<const TerminalCore *>(user)->m_size;
    return true;
}

void TerminalCore::clipboardWriteCallback(GhosttyTerminal, void *user, const GhosttyClipboardWrite *write) {
    GhosttyClipboardWriteReply reply{sizeof(reply), GHOSTTY_CLIPBOARD_WRITE_RESULT_UNSUPPORTED};
    for (size_t i = 0; i < write->contents_len; ++i) {
        const auto &content = write->contents[i];
        if (!uni_cast<QString>(content.mime).startsWith("text/plain")) continue;
        emit static_cast<const TerminalCore *>(user)->clipboardWrite(uni_cast<QString>(content.data), write->location != GHOSTTY_CLIPBOARD_LOCATION_STANDARD);
        reply.result = GHOSTTY_CLIPBOARD_WRITE_RESULT_SUCCESS;
        break;
    }
    write->reply(write, &reply);
}

void TerminalCore::renderHoldCallback(GhosttyTerminal, void *user, const bool held) {
    emit static_cast<const TerminalCore *>(user)->renderHold(held);
}
