#ifndef UNICOMM_TERMINALCORE_H
#define UNICOMM_TERMINALCORE_H

#include <QUrl>
#include <optional>

#include "terminal/module/terminalCast.h"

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

    void selectionSet(const GhosttySelection *selection) const;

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

    // public: grid ref
    [[nodiscard]] QUrl hyperlinkUriGet(const QPointF &position) const;

    // public: encoder
    [[nodiscard]] QByteArray encode(GhosttyFocusEvent event) const;

    [[nodiscard]] QByteArray encode(const QKeyEvent &event) const;

    [[nodiscard]] QByteArray encode(const QSinglePointEvent &event, int wheelLines = 0) const;

    // public: selection
    [[nodiscard]] QString selectionTextGet() const {
        const auto selection = selectionGet();
        return selection ? uni_cast<QString>(*selection, m_terminal) : QString{};
    }

    void selectionGestureEvent(const TerminalSelectionEvent &input) const;

    [[nodiscard]] bool selectionGestureAutoscrollGet() const;

signals:
    void writePty(const QByteArray &data) const;

    void bell() const;

    void titleChanged(const QString &title) const;

    void clipboardWrite(const QString &text, bool primary) const;

    void renderHold(bool held) const;

private:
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
