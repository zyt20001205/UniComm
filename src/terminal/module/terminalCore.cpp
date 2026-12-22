#include "terminal/module/terminalCore.h"

#include "terminal/module/terminalCast.h"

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

std::optional<GhosttySelection> TerminalCore::selectionGet() const {
    GhosttySelection selection{};
    if (ghostty_terminal_get(m_terminal, GHOSTTY_TERMINAL_DATA_SELECTION, &selection) != GHOSTTY_SUCCESS) return std::nullopt;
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

void TerminalCore::paste(const QString &text) const {
    auto bytes = text.toUtf8();
    const QByteArray plain = QByteArrayLiteral("text/plain");
    const auto mime = uni_cast<GhosttyString>(plain);
    GhosttyPaste paste{sizeof(paste)};
    paste.source = GHOSTTY_PASTE_SOURCE_CLIPBOARD;
    paste.mimes = &mime;
    paste.mimes_len = 1;
    paste.reader = {
        [](void *user, GhosttyString, GhosttyWriter writer) {
            const auto data = uni_cast<GhosttyString>(*static_cast<QByteArray *>(user));
            return writer.write(writer.userdata, data.ptr, data.len);
        },
        &bytes
    };
    // Invoked only from an explicit paste action, including multiline input.
    paste.allow_unsafe = true;
    bool pasted = false;
    ghostty_terminal_paste(m_terminal, &paste, &pasted);
}

    const qint64 firstRow = m_altScreen ? 0 : m_scrollbackFirstRow + m_scrollback.size() - m_scrollOffset;
    m_selection.extentRow = firstRow + qBound(0, row, m_rows - 1);
    m_selection.extentCol = qBound(0, col, m_cols);
    renderSelection();
}

void TerminalCore::selectionWord(const int row, const int col) {
    if (row < 0 || row >= m_rows || col < 0 || col >= m_cols) return;
    // get line
    const qint64 firstRow = m_altScreen ? 0 : m_scrollbackFirstRow + m_scrollback.size() - m_scrollOffset;
    const qint64 lineRow = firstRow + row;
    const auto line = lineGet(lineRow);
    const auto &cells = line.cells;
    const int cellCount = qMin(m_cols, cells.size());
    if (col >= cellCount) return;

    int startCol = 0;
    int endCol = 0;
    while (endCol < cellCount) {
        const auto &cell = cells.at(endCol);
        const int nextCol = endCol + qMax(1, cell.width);
        if (cell.text.trimmed().isEmpty()) {
            if (endCol > col) break;
            if (nextCol > col) return;
            startCol = nextCol;
        }
        endCol = nextCol;
    }

    m_selection = {.anchorRow = lineRow, .anchorCol = startCol, .extentRow = lineRow, .extentCol = qMin(endCol, cellCount)};
    renderSelection();
}

QString TerminalCore::selectionGet() const {
    if (m_selection.anchorRow < 0) return {};
    QString text{};

    qint64 startRow = m_selection.anchorRow;
    int startCol = m_selection.anchorCol;
    qint64 endRow = m_selection.extentRow;
    int endCol = m_selection.extentCol;
    if (startRow > endRow || (startRow == endRow && startCol > endCol)) {
        qSwap(startRow, endRow);
        qSwap(startCol, endCol);
    }

    for (qint64 row = startRow; row <= endRow; ++row) {
        const auto line = lineGet(row);
        if (row > startRow && !line.continuation) text += '\n';
        const int firstCol = row == startRow ? startCol : 0;
        const int lastCol = row == endRow ? endCol : m_cols;
        if (firstCol < lastCol) {
            const int cellCount = qMin(lastCol, line.cells.size());
            for (int col = 0; col < cellCount; ++col) {
                const auto &cell = line.cells.at(col);
                if (cell.width > 0 && col + cell.width > firstCol) text += cell.text;
            }
        }
    }
    return text;
}

QUrl TerminalCore::linkGet(const int uri) const {
    const char *value = vterm_screen_get_uri(m_screen, uri);
    return value ? QUrl(QString::fromUtf8(value)) : QUrl{};
}

qreal TerminalCore::scrollPositionGet() const {
    if (m_altScreen) return 0;
    const int totalRows = m_scrollback.size() + m_rows;
    if (totalRows < 1) return 0;
    return static_cast<qreal>(m_scrollback.size() - m_scrollOffset) / totalRows;
}

void TerminalCore::scrollPositionSet(const qreal position) {
    if (m_altScreen) return;
    const int totalRows = m_scrollback.size() + m_rows;
    if (totalRows < 1) return;
    const int scrollOffset = qBound(
        0,
        m_scrollback.size() - qRound(qBound<qreal>(0, position, 1) * totalRows),
        m_scrollback.size()
    );
    if (m_scrollOffset == scrollOffset) return;
    m_scrollOffset = scrollOffset;
    renderScreen();
    renderSelection();
    emit scrollChanged();
}

qreal TerminalCore::scrollSizeGet() const {
    if (m_altScreen) return 1;
    const int totalRows = m_scrollback.size() + m_rows;
    if (totalRows < 1) return 1;
    return qMin<qreal>(1, static_cast<qreal>(m_rows) / totalRows);
}

// private
TerminalLine TerminalCore::lineGet(const qint64 row) const {
    const qint64 screenFirstRow = m_altScreen ? 0 : m_scrollbackFirstRow + m_scrollback.size();
    if (row < screenFirstRow) return m_scrollback.at(row - m_scrollbackFirstRow);

    const int screenRow = static_cast<int>(row - screenFirstRow);
    TerminalLine line{};
    line.continuation = vterm_state_get_lineinfo(m_state, screenRow)->continuation;
    line.cells.reserve(m_cols);
    for (int col = 0; col < m_cols; ++col) {
        VTermScreenCell cell{};
        vterm_screen_get_cell(m_screen, VTermPos{screenRow, col}, &cell);
        line.cells.append(uni_cast<TerminalCell>(m_screen, cell));
    }
    return line;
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
