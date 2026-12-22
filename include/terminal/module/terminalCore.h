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

    // public: terminal
    void resize(const QSize &grid, const QSize &cell);

    void vtWrite(const QByteArray &data) const;

    void scrollViewport(GhosttyTerminalScrollViewport behavior) const;

    void paste(const QString &text) const;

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

    GhosttyTerminal m_terminal{};
    GhosttySizeReportSize m_size{24, 80, 1, 1};
    GhosttyKeyEncoder m_keyEncoder{};
    GhosttyMouseEncoder m_mouseEncoder{};
    GhosttySelectionGesture m_gesture{};
};

#endif //UNICOMM_TERMINALCORE_H
