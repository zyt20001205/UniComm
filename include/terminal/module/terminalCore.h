#ifndef UNICOMM_TERMINALCORE_H
#define UNICOMM_TERMINALCORE_H

#include <QByteArray>
#include <QClipboard>
#include <QObject>
#include <QRect>
#include <QUrl>
#include <QtQmlIntegration/qqmlintegration.h>
#include <vterm.h>

#include "terminal/module/terminalCoreTypes.h"

class TerminalCore : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("TerminalCore is created by C++.")
    Q_PROPERTY(qreal scrollPosition READ scrollPositionGet WRITE scrollPositionSet NOTIFY scrollChanged)
    Q_PROPERTY(qreal scrollSize READ scrollSizeGet NOTIFY scrollChanged)

public:
    explicit TerminalCore(int rows, int cols, const QColor &foreground, const QColor &background, QObject *parent = nullptr);

    ~TerminalCore() override;

    void defaultColorsSet(const QColor &foreground, const QColor &background) const;

    void scrollbackLinesSet(int lines);

    void resize(int rows, int cols);

    void reset(bool hard = true);

    void renderScreen();

    void inputWrite(const QByteArray &bytes);

    void keyPressed(int key, int modifiers, const QString &text) const;

    void textPaste(const QString &text) const;

    void mousePressed(int row, int col, int button, int modifiers) const;

    void mouseReleased(int row, int col, int button, int modifiers) const;

    void mouseMoved(int row, int col, int button, int modifiers) const;

    void mouseWheeled(int row, int col, int lines, int modifiers) const;

    void mouseScrolled(int lines);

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

    void renderDamage(const QRect &rect);

    void renderSelection();

    int damage(VTermRect rect);

    int cursorMove(VTermPos pos, VTermPos oldPos, int visible);

    int termPropSet(VTermProp prop, const VTermValue *value);

    int bell();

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
