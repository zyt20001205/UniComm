#include "terminal/module/terminalItem.h"

#include <QClipboard>
#include <QCursor>
#include <QDesktopServices>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QPainter>
#include <QStyleHints>

// public
TerminalItem::TerminalItem(QQuickItem *parent) : QQuickPaintedItem(parent) {
    setFlag(ItemAcceptsInputMethod, true);
    setAcceptHoverEvents(true);
    setAcceptedMouseButtons(Qt::AllButtons);
    setCursor(Qt::IBeamCursor);

    connect(&m_core, &TerminalCore::writePty, this, &TerminalItem::outputWrite);
    connect(&m_core, &TerminalCore::titleChanged, this, &TerminalItem::setTitle, Qt::QueuedConnection);
    connect(&m_core, &TerminalCore::clipboardWrite, this, &TerminalItem::setClipboard, Qt::QueuedConnection);
    connect(&m_core, &TerminalCore::bell, this, &TerminalItem::ringBell, Qt::QueuedConnection);
    connect(this, &TerminalItem::cursorRectChanged, this, [this] { updateInputMethod(Qt::ImCursorRectangle); });

    m_holdTimer.setSingleShot(true);
    connect(&m_holdTimer, &QTimer::timeout, this, [this] {
        m_core.modeSet(GHOSTTY_MODE_SYNCHRONIZED_OUTPUT, false);
        polish();
    });
    connect(&m_core, &TerminalCore::renderHold, this, [this](bool held) {
        // The same vt_write may already contain the next frame after DECSET 2026.
        if (held) {
            capture();
            m_holdTimer.start(1000);
        } else {
            m_holdTimer.stop();
            polish();
        }
    });
    m_blinkTimer.setInterval(500);
    connect(&m_blinkTimer, &QTimer::timeout, this, [this] {
        m_blinkPhase = !m_blinkPhase;
        cursorUpdate();
    });
    m_scrollTimer.setInterval(40);
    connect(&m_scrollTimer, &QTimer::timeout, this, [this] {
        selectionEvent(GHOSTTY_SELECTION_GESTURE_EVENT_TYPE_AUTOSCROLL_TICK);
    });

    colorsSet(QGuiApplication::palette());
    fontSet(QFontDatabase::systemFont(QFontDatabase::FixedFont));
}

// public: terminal
void TerminalItem::inputWrite(const QByteArray &data) {
    if (data.isEmpty()) return;
    m_core.vtWrite(data);
    polish();
}

void TerminalItem::paste() {
    const auto *mime = QGuiApplication::clipboard()->mimeData();
    if (!mime) return;
    m_core.paste(*mime);
    polish();
}

void TerminalItem::colorsSet(const QPalette &colors) {
    m_colors = colors;
    m_core.colorForegroundSet(colors.text().color());
    m_core.colorBackgroundSet(colors.base().color());
    polish();
    update(boundingRect().toAlignedRect());
}

// public: font
void TerminalItem::fontSet(const QFont &font) {
    m_renderer.fontSet(font);
    metricsUpdate();
    emit fontChanged();
    emit cursorRectChanged();
}

// public: scroll
qreal TerminalItem::scrollSize() const {
    return m_scroll.total ? static_cast<qreal>(m_scroll.len) / m_scroll.total : 1;
}

qreal TerminalItem::scrollPosition() const {
    return m_scroll.total ? static_cast<qreal>(m_scroll.offset) / m_scroll.total : 0;
}

void TerminalItem::scrollPositionSet(const qreal position) {
    const auto row = static_cast<size_t>(qRound64(qBound(0., position, 1.) * m_scroll.total));
    m_core.scrollViewport({GHOSTTY_TERMINAL_SCROLL_VIEWPORT_ROW, {.row = row}});
    polish();
}

// public: Qt Quick
void TerminalItem::paint(QPainter *painter) {
    const auto clip = painter->hasClipping() ? painter->clipBoundingRect().intersected(boundingRect()) : boundingRect();
    if (clip.isEmpty()) return;
    m_renderer.paint(painter, clip, m_colors, hasActiveFocus(), m_blinkPhase);
}

void TerminalItem::keyPressEvent(QKeyEvent *event) {
    keyWrite(*event);
    if (m_blinkTimer.isActive()) {
        m_blinkTimer.start();
        m_blinkPhase = true;
        cursorUpdate();
    }
    polish();
    event->accept();
}

QVariant TerminalItem::inputMethodQuery(const Qt::InputMethodQuery query) const {
    if (query == Qt::ImCursorRectangle) return cursorRect();
    if (query == Qt::ImFont) return font();
    return QQuickPaintedItem::inputMethodQuery(query);
}

// protected: render
void TerminalItem::updatePolish() {
    if (!m_holdTimer.isActive()) capture();
}

void TerminalItem::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) {
    QQuickPaintedItem::geometryChange(newGeometry, oldGeometry);
    if (newGeometry.size() != oldGeometry.size()) metricsUpdate();
}

// protected: focus
void TerminalItem::focusInEvent(QFocusEvent *event) {
    QQuickPaintedItem::focusInEvent(event);
    write(m_core.encode(GHOSTTY_FOCUS_GAINED));
    if (m_renderer.cursorBlinkingGet()) m_blinkTimer.start();
    cursorUpdate();
}

void TerminalItem::focusOutEvent(QFocusEvent *event) {
    QQuickPaintedItem::focusOutEvent(event);
    write(m_core.encode(GHOSTTY_FOCUS_LOST));
    preeditSet({}, -1);
    m_blinkTimer.stop();
    m_blinkPhase = true;
    cursorUpdate();
}

// protected: key
void TerminalItem::keyReleaseEvent(QKeyEvent *event) {
    if (!event->isAutoRepeat()) keyWrite(*event);
    event->accept();
}

// protected: input method
void TerminalItem::inputMethodEvent(QInputMethodEvent *event) {
    const auto text = event->preeditString();
    int cursor = text.size();
    QColor color;
    for (const auto &attribute: event->attributes()) {
        if (attribute.type != QInputMethodEvent::Cursor) continue;
        cursor = attribute.length ? attribute.start : -1;
        color = attribute.value.value<QColor>();
        break;
    }
    preeditSet(text, text.isEmpty() ? -1 : cursor, color);
    write(event->commitString().toUtf8());
    event->accept();
}

// protected: mouse
void TerminalItem::mousePressEvent(QMouseEvent *event) {
    forceActiveFocus();
    const auto pos = event->position();
    if (m_core.mouseTrackingGet()) {
        write(m_core.encode(*event));
    } else if (event->button() == Qt::LeftButton && !(event->modifiers() & Qt::ControlModifier)) {
        m_selecting = true;
        const auto *hints = QGuiApplication::styleHints();
        m_selectionEvent = {
            .position = pos,
            .rectangle = event->modifiers().testFlag(Qt::AltModifier),
            .timeNs = event->timestamp() * 1'000'000ULL,
            .intervalNs = hints->mouseDoubleClickInterval() * 1'000'000ULL,
            .distance = static_cast<double>(hints->mouseDoubleClickDistance())
        };
        selectionEvent(GHOSTTY_SELECTION_GESTURE_EVENT_TYPE_PRESS);
    } else if (event->button() == Qt::MiddleButton) {
        paste();
    } else if (event->button() == Qt::RightButton) {
        emit setToolTip({});
        emit showContextMenu(m_core.selectionTextGet(), m_core.hyperlinkUriGet(pos), !QGuiApplication::clipboard()->text().isEmpty());
    }
    event->accept();
}

void TerminalItem::mouseMoveEvent(QMouseEvent *event) {
    if (m_selecting) {
        m_selectionEvent.position = event->position();
        selectionEvent(GHOSTTY_SELECTION_GESTURE_EVENT_TYPE_DRAG);
    } else if (m_core.mouseTrackingGet()) {
        write(m_core.encode(*event));
    }
    event->accept();
}

void TerminalItem::mouseReleaseEvent(QMouseEvent *event) {
    if (m_selecting && event->button() == Qt::LeftButton) {
        m_selecting = false;
        m_selectionEvent.position = event->position();
        selectionEvent(GHOSTTY_SELECTION_GESTURE_EVENT_TYPE_RELEASE);
    } else if (m_core.mouseTrackingGet()) {
        write(m_core.encode(*event));
    } else if (event->button() == Qt::LeftButton && event->modifiers() & Qt::ControlModifier) {
        const auto link = m_core.hyperlinkUriGet(event->position());
        if (!link.isEmpty()) QDesktopServices::openUrl(link);
    }
    event->accept();
}

void TerminalItem::mouseUngrabEvent() {
    m_selecting = false;
    m_scrollTimer.stop();
    QQuickPaintedItem::mouseUngrabEvent();
}

void TerminalItem::hoverMoveEvent(QHoverEvent *event) {
    const bool tracking = m_core.mouseTrackingGet();
    if (tracking) write(m_core.encode(*event));
    const auto link = tracking ? QUrl{} : m_core.hyperlinkUriGet(event->position());
    const bool control = event->modifiers().testFlag(Qt::ControlModifier);
    setCursor(!link.isEmpty() && control ? Qt::PointingHandCursor : Qt::IBeamCursor);
    emit setToolTip(link.isEmpty() ? QString{} : control ? link.toString() : tr("Ctrl + Click"));
    QQuickPaintedItem::hoverMoveEvent(event);
}

void TerminalItem::hoverLeaveEvent(QHoverEvent *event) {
    setCursor(Qt::IBeamCursor);
    emit setToolTip({});
    QQuickPaintedItem::hoverLeaveEvent(event);
}

void TerminalItem::wheelEvent(QWheelEvent *event) {
    m_wheelRemainder += event->pixelDelta().y()
                            ? qreal(event->pixelDelta().y()) / m_renderer.cellSizeGet().height()
                            : event->angleDelta().y() / 40.;
    const int lines = static_cast<int>(m_wheelRemainder);
    m_wheelRemainder -= lines;
    event->accept();
    if (!lines) return;

    if (m_core.mouseTrackingGet()) {
        for (int i = 0; i < qAbs(lines); ++i) write(m_core.encode(*event, lines));
        return;
    }

    if (m_core.activeScreenGet() == GHOSTTY_TERMINAL_SCREEN_ALTERNATE) {
        const QKeyEvent key(QEvent::KeyPress, lines > 0 ? Qt::Key_Up : Qt::Key_Down, Qt::NoModifier);
        for (int i = 0; i < qAbs(lines); ++i) keyWrite(key);
    } else {
        m_core.scrollViewport({GHOSTTY_TERMINAL_SCROLL_VIEWPORT_DELTA, {.delta = -lines}});
    }
    if (m_selecting) selectionEvent(GHOSTTY_SELECTION_GESTURE_EVENT_TYPE_DRAG);
    polish();
}

// private: render
void TerminalItem::metricsUpdate() {
    const auto cell = m_renderer.cellSizeGet();
    if (cell.isEmpty()) return;
    const QSize size(qFloor(width() / cell.width()), qFloor(height() / cell.height()));
    const auto previous = grid();
    m_core.resize(size.isEmpty() ? previous : size, cell);
    if (previous != grid()) emit resize(grid().height(), grid().width());
    polish();
    update(boundingRect().toAlignedRect());
}

void TerminalItem::capture() {
    const auto previous = cursorRect();
    const auto damage = m_renderer.renderStateUpdate(m_core.terminalGet());
    if (!damage.isEmpty()) update(damage);
    if (previous != cursorRect()) emit cursorRectChanged();
    if (m_renderer.cursorBlinkingGet() && hasActiveFocus()) {
        if (!m_blinkTimer.isActive()) m_blinkTimer.start();
    } else {
        m_blinkTimer.stop();
        m_blinkPhase = true;
    }

    const auto bar = m_core.scrollbarGet();
    if (m_scroll.total != bar.total || m_scroll.len != bar.len || m_scroll.offset != bar.offset) {
        m_scroll = bar;
        emit scrollChanged();
    }
}

void TerminalItem::cursorUpdate() {
    const auto rect = cursorRect();
    if (!rect.isEmpty()) update(rect.adjusted(-1, -1, rect.width() + 1, 1));
}

// private: input
void TerminalItem::write(const QByteArray &bytes) {
    if (!bytes.isEmpty()) emit outputWrite(bytes);
}

void TerminalItem::keyWrite(const QKeyEvent &event) {
    const auto bytes = m_core.encode(event);
    if (bytes.isEmpty()) return;
    if (event.type() == QEvent::KeyPress) {
        m_core.selectionSet(nullptr);
        m_core.scrollViewport({GHOSTTY_TERMINAL_SCROLL_VIEWPORT_BOTTOM});
    }
    emit outputWrite(bytes);
}

void TerminalItem::preeditSet(const QString &text, const int cursor, const QColor &color) {
    const QVariantHash preedit{{"text", text}, {"cursor", cursor}, {"color", color}};
    if (m_preedit == preedit) return;
    m_preedit = preedit;
    emit preeditChanged();
}

// private: selection
void TerminalItem::selectionEvent(const GhosttySelectionGestureEventType type) {
    m_selectionEvent.type = type;
    m_core.selectionGestureEvent(m_selectionEvent);
    if (m_selecting && m_core.selectionGestureAutoscrollGet()) {
        if (!m_scrollTimer.isActive()) m_scrollTimer.start();
    } else {
        m_scrollTimer.stop();
    }
    polish();
}
