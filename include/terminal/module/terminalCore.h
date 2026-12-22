#ifndef UNICOMM_TERMINALCORE_H
#define UNICOMM_TERMINALCORE_H

#include <QKeyEvent>
#include <QUrl>
#include <ghostty/vt.h>
#include <optional>

class TerminalCore : public QObject {
    Q_OBJECT

public:
    TerminalCore();

    ~TerminalCore() override;

    [[nodiscard]] GhosttyTerminal terminalGet() const { return m_terminal; }

    [[nodiscard]] QSize gridSizeGet() const { return {m_size.columns, m_size.rows}; }

    // public: terminal option
    void colorForegroundSet(const QColor &color) const;

    void colorBackgroundSet(const QColor &color) const;

    void defaultCursorBlinkSet(bool enabled) const;

    void scrollbackMaxBytesSet(size_t bytes) const;

    void modeSet(GhosttyMode mode, bool enabled) const;

    void resizePullScrollbackSet(bool enabled) const;

    // public: terminal data
    [[nodiscard]] GhosttyTerminalScreen activeScreenGet() const;

    [[nodiscard]] GhosttyTerminalScrollbar scrollbarGet() const;

    [[nodiscard]] bool mouseTrackingGet() const;

    [[nodiscard]] QString titleGet() const;

    [[nodiscard]] std::optional<GhosttySelection> selectionGet() const;

    [[nodiscard]] bool modeGet(GhosttyMode mode) const;

    void selectionStart(int row, int col);

    void selectionUpdate(int row, int col);

    void selectionWord(int row, int col);

    [[nodiscard]] QString selectionGet() const;

    [[nodiscard]] QUrl linkGet(int uri) const;

    [[nodiscard]] qreal scrollPositionGet() const;

    void scrollPositionSet(qreal position);

    [[nodiscard]] qreal scrollSizeGet() const;

signals:
    void outputWrite(const QByteArray &bytes);

    void ringBell();

    void setClipboard(const QString &text, QClipboard::Mode mode);

    void setScreen(int rows, int cols, const QList<TerminalCell> &cells, bool atBottom);

    void setScreenDamage(const QRect &rect, const QList<TerminalCell> &cells);

    void setSelection(int startRow, int startCol, int endRow, int endCol);

    void setCursorPosition(const QPoint &position, const QPoint &oldPosition);

    void setCursorVisible(bool visible);

    void setCursorBlink(bool blink);

    void setTitle(const QString &title);

    void setCursorShape(int shape);

    void setCursorMode(int mode);

    void scrollChanged();

private:
    [[nodiscard]] TerminalLine lineGet(qint64 row) const;

    void scrollbackTrim();

    // private: terminal callback
    static void writePtyCallback(GhosttyTerminal terminal, void *user, const uint8_t *data, size_t len);

    static void bellCallback(GhosttyTerminal terminal, void *user);

    static void titleChangedCallback(GhosttyTerminal terminal, void *user);

    static bool sizeCallback(GhosttyTerminal terminal, void *user, GhosttySizeReportSize *size);

    static void clipboardWriteCallback(GhosttyTerminal terminal, void *user, const GhosttyClipboardWrite *write);

    static void renderHoldCallback(GhosttyTerminal terminal, void *user, bool held);

    int linePush(int cols, const VTermScreenCell *cells, bool continuation);

    int clear();

    int selectionSet(VTermSelectionMask mask, VTermStringFragment frag);

    int selectionQuery(VTermSelectionMask mask);

    int m_rows{};
    int m_cols{};
    VTerm *m_vterm{};
    VTermState *m_state{};
    VTermScreen *m_screen{};
    QPoint m_cursorPosition{};
    bool m_cursorVisible{true};
    bool m_altScreen{false};
    QList<TerminalLine> m_scrollback{};
    int m_scrollbackLines{10000};
    qint64 m_scrollbackFirstRow{};
    int m_scrollOffset{};
    TerminalSelection m_selection{};
    QRect m_pendingDamage{};
    // osc52
    QByteArray m_selectionBuffer{};
    QString m_pendingSelection{};
};

#endif //UNICOMM_TERMINALCORE_H
