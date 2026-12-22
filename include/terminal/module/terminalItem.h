#ifndef UNICOMM_TERMINALITEM_H
#define UNICOMM_TERMINALITEM_H

#include <QQuickPaintedItem>
#include <QTimer>

#include "terminal/module/terminalCore.h"
#include "terminal/module/terminalRenderer.h"

class TerminalItem : public QQuickPaintedItem {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QVariantHash preedit MEMBER m_preedit NOTIFY preeditChanged)
    Q_PROPERTY(QRect cursorRect READ cursorRect NOTIFY cursorRectChanged)
    Q_PROPERTY(QFont font READ font WRITE fontSet NOTIFY fontChanged)
    Q_PROPERTY(qreal scrollSize READ scrollSize NOTIFY scrollChanged)
    Q_PROPERTY(qreal scrollPosition READ scrollPosition WRITE scrollPositionSet NOTIFY scrollChanged)

public:
    explicit TerminalItem(QQuickItem *parent = nullptr);

    // public: terminal
    Q_INVOKABLE void inputWrite(const QByteArray &data);

    Q_INVOKABLE void paste();

    void conptySet(bool enabled) { m_core.resizePullScrollbackSet(!enabled); }

    void colorsSet(const QPalette &colors);

    [[nodiscard]] QSize grid() const { return m_core.gridSizeGet(); }

    // public: font
    void fontSet(const QFont &font);

    [[nodiscard]] QFont font() const { return m_renderer.fontGet(); }

    // public: cursor
    [[nodiscard]] QRect cursorRect() const { return m_renderer.cursorRectGet(); }

    // public: scroll
    [[nodiscard]] qreal scrollSize() const;

    [[nodiscard]] qreal scrollPosition() const;

    void scrollPositionSet(qreal position);

    // public: Qt Quick
    void paint(QPainter *painter) override;

    void keyPressEvent(QKeyEvent *event) override;

    QVariant inputMethodQuery(Qt::InputMethodQuery query) const override;

signals:
    void outputWrite(const QByteArray &data);

    void resize(int rows, int cols);

    void setTitle(const QString &title);

    void ringBell();

    void setClipboard(const QString &text, bool primary);

    void scrollChanged();

    void preeditChanged();

    void cursorRectChanged();

    void fontChanged();

    void showContextMenu(const QString &selection, const QUrl &link, bool pastable);

    void setToolTip(const QPoint &position, const QString &text);

protected:
    // protected: render
    void updatePolish() override;

    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;

    // protected: focus
    void focusInEvent(QFocusEvent *event) override;

    void focusOutEvent(QFocusEvent *event) override;

    // protected: key
    void keyReleaseEvent(QKeyEvent *event) override;

    // protected: input method
    void inputMethodEvent(QInputMethodEvent *event) override;

    // protected: mouse
    void mousePressEvent(QMouseEvent *event) override;

    void mouseMoveEvent(QMouseEvent *event) override;

    void mouseReleaseEvent(QMouseEvent *event) override;

    void mouseUngrabEvent() override;

    void hoverMoveEvent(QHoverEvent *event) override;

    void hoverLeaveEvent(QHoverEvent *event) override;

    void wheelEvent(QWheelEvent *event) override;

private:
    // private: render
    void metricsUpdate();

    void capture();

    void cursorUpdate();

    // private: input
    void write(const QByteArray &bytes);

    void keyWrite(const QKeyEvent &event);

    void preeditSet(const QString &text, int cursor, const QColor &color = {});

    // private: selection
    void selectionEvent(GhosttySelectionGestureEventType type);

    TerminalCore m_core;
    TerminalRenderer m_renderer;

    QPalette m_colors;
    GhosttyTerminalScrollbar m_scroll{};
    QVariantHash m_preedit{{"text", QString{}}, {"cursor", -1}, {"color", QColor{}}};

    QTimer m_blinkTimer;
    QTimer m_holdTimer;
    QTimer m_scrollTimer;

    TerminalSelectionEvent m_selectionEvent;
    qreal m_wheelRemainder{};
    bool m_selecting{};
    bool m_blinkPhase{true};
};

#endif //UNICOMM_TERMINALITEM_H
