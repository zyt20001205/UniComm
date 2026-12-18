#include "document/module/scintilla/scintillaWidget.h"

#include <QPaintEvent>
#include <QPainter>
#include <QTimer>
#include <algorithm>

// public: margin
void ScintillaWidget::marginDefine(const int col, const QVariantHash &session) {
    if (col < 0 || col >= marginCountGet()) return;
    m_documentStyle.margins[col].insert(session);
    const auto end = session.cend();
    if (const auto it = session.constFind("type"); it != end) {
        int type = it->toInt();
        if (type == ScintillaMargin::Breakpoint) {
            type = ScintillaMargin::Number;
            m_marginPainters.insert(col, breakpointPainter(session));
        } else if (type == ScintillaMargin::Color) {
            type = ScintillaMargin::Symbol;
            m_marginPainters.insert(col, colorPainter(session));
        } else {
            m_marginPainters.remove(col);
        }
        send(SCI_SETMARGINTYPEN, col, type); // NOLINT
    }
    if (const auto it = session.constFind("width"); it != end) send(SCI_SETMARGINWIDTHN, col, it->toInt()); // NOLINT
    if (const auto it = session.constFind("mask"); it != end) send(SCI_SETMARGINMASKN, col, it->toInt()); // NOLINT
    if (const auto it = session.constFind("sensitive"); it != end) send(SCI_SETMARGINSENSITIVEN, col, it->toBool()); // NOLINT
    // if (const auto it = session.constFind("cursor"); it != end) send(SCI_SETMARGINCURSORN, col, it->toInt()); // NOLINT
    if (const auto it = session.constFind("back"); it != end) send(SCI_SETMARGINBACKN, col, colorGet(it->toString())); // NOLINT

    // Per-line settings require a line number.
    // if (const auto it = session.constFind("text"); it != end) send(SCI_MARGINSETTEXT, line, reinterpret_cast<sptr_t>(it->toString().toUtf8().constData())); // NOLINT
    // if (const auto it = session.constFind("style"); it != end) send(SCI_MARGINSETSTYLE, line, it->toInt()); // NOLINT
}

void ScintillaWidget::marginColorSet(const QList<MarginColor> &colors) {
    if (colors.isEmpty() && m_marginColors.isEmpty()) return;
    m_marginColors.clear();
    for (const auto &color: colors) m_marginColors[color.range.start.line].append(color);
    for (auto &line: m_marginColors) {
        std::ranges::sort(line, {}, [](const MarginColor &color) { return color.range.start.character; });
    }
    viewport()->update(0, 0, marginWidthGet(), viewport()->height());
}

void ScintillaWidget::marginTextSet(const int line, const QString &text) const {
    send(SCI_MARGINSETTEXT, line, reinterpret_cast<sptr_t>(text.toUtf8().constData())); // NOLINT
}

int ScintillaWidget::marginCountGet() const {
    return send(SCI_GETMARGINS); // NOLINT
}

int ScintillaWidget::marginWidthGet(const int col) const {
    if (col == -1) {
        const int count = marginCountGet();
        int width = 0;
        for (int current = 0; current < count; ++current) {
            width += send(SCI_GETMARGINWIDTHN, current);
        }
        return width;
    }
    return static_cast<int>(send(SCI_GETMARGINWIDTHN, col));
}

// public: marker
void ScintillaWidget::markerDefine(const ScintillaMarker::Value type, const QVariantHash &session) {
    m_documentStyle.markers[type].insert(session);
    const auto end = session.cend();
    if (const auto it = session.constFind("symbol"); it != end) send(SCI_MARKERDEFINE, type, it->toInt()); // NOLINT
    if (const auto it = session.constFind("fore"); it != end) send(SCI_MARKERSETFORE, type, colorGet(it->toString())); // NOLINT
    // if (const auto it = session.constFind("foreTranslucent"); it != end) send(SCI_MARKERSETFORETRANSLUCENT, type, it->toInt()); // NOLINT
    if (const auto it = session.constFind("back"); it != end) send(SCI_MARKERSETBACK, type, colorGet(it->toString())); // NOLINT
    // if (const auto it = session.constFind("backTranslucent"); it != end) send(SCI_MARKERSETBACKTRANSLUCENT, type, it->toInt()); // NOLINT
    if (const auto it = session.constFind("backSelected"); it != end) send(SCI_MARKERSETBACKSELECTED, type, colorGet(it->toString())); // NOLINT
    // if (const auto it = session.constFind("backSelectedTranslucent"); it != end) send(SCI_MARKERSETBACKSELECTEDTRANSLUCENT, type, it->toInt()); // NOLINT
    // if (const auto it = session.constFind("strokeWidth"); it != end) send(SCI_MARKERSETSTROKEWIDTH, type, it->toInt()); // NOLINT
    if (const auto it = session.constFind("layer"); it != end) send(SCI_MARKERSETLAYER, type, it->toInt()); // NOLINT
    if (const auto it = session.constFind("alpha"); it != end) send(SCI_MARKERSETALPHA, type, it->toInt()); // NOLINT
}

void ScintillaWidget::markerAdd(const ScintillaMarker::Value type, const int line, const int time) const {
    const auto handle = send(SCI_MARKERADD, line, type); // NOLINT
    if (type != ScintillaMarker::Debug && type != ScintillaMarker::DebugLine) send(SCI_ENSUREVISIBLE, line); // NOLINT
    if (time == -1 || handle == -1) return;
    QTimer::singleShot(time, this, [this, handle] { send(SCI_MARKERDELETEHANDLE, handle); }); // NOLINT
}

void ScintillaWidget::markerDelete(const ScintillaMarker::Value type, const int line) const {
    if (line == -1) send(SCI_MARKERDELETEALL, type); // NOLINT
    else send(SCI_MARKERDELETE, line, type); // NOLINT
}

int ScintillaWidget::markerGet(const int line) const {
    return static_cast<int>(send(SCI_MARKERGET, line));
}

// protected
void ScintillaWidget::paintEvent(QPaintEvent *event) {
    ScintillaEdit::paintEvent(event);
    if (m_marginPainters.isEmpty()) return;

    const int height = lineHeightGet();
    if (height <= 0) return;
    const int first = static_cast<int>(send(SCI_GETFIRSTVISIBLELINE));
    const int lineCount = lineCountGet();
    const QRect dirty = event->rect();
    int right = 0;
    for (int col = 0; col <= m_marginPainters.lastKey() && right <= dirty.right(); ++col) {
        const int left = right;
        const int width = marginWidthGet(col);
        right += width;
        if (width <= 0 || right <= dirty.left()) continue;
        const auto it = m_marginPainters.constFind(col);
        if (it == m_marginPainters.cend()) continue;

        QPainter painter(viewport());
        painter.setClipRect(left, dirty.top(), width, dirty.height());
        painter.setRenderHint(QPainter::Antialiasing);
        for (int row = dirty.top() / height; row <= dirty.bottom() / height; ++row) {
            const int displayLine = first + row;
            const int line = static_cast<int>(send(SCI_DOCLINEFROMVISIBLE, displayLine));
            if (line >= lineCount) break;
            // draw once per document line, even when wrapped.
            if (send(SCI_VISIBLEFROMDOCLINE, line) != displayLine) continue;
            it.value()(painter, QRect(left, row * height, width, height), line);
        }
    }
}

// private
ScintillaWidget::MarginPainter ScintillaWidget::breakpointPainter(const QVariantHash &session) const {
    send(SCI_MARKERDEFINE, ScintillaMarker::BreakpointEnabled, SC_MARK_EMPTY); // NOLINT
    send(SCI_MARKERDEFINE, ScintillaMarker::BreakpointDisabled, SC_MARK_EMPTY); // NOLINT
    const auto outline = QColor::fromString(session.value("fore").toString());
    const auto fill = QColor::fromString(session.value("fill").toString());
    const auto background = QColor::fromString(session.value("back").toString());
    return [this, outline, fill, background](QPainter &painter, const QRect &cell, int line) {
        constexpr int enabled = 1 << ScintillaMarker::BreakpointEnabled;
        constexpr int disabled = 1 << ScintillaMarker::BreakpointDisabled;
        const int markers = markerGet(line);
        if (!(markers & (enabled | disabled)) || !outline.isValid()) return;

        const int diameter = qMin(14, cell.height() - 2);
        if (diameter <= 0) return;
        painter.fillRect(cell, background);
        painter.setPen(outline);
        painter.setBrush(markers & enabled ? fill : background);
        const int x = cell.x() + cell.width() - diameter - 3;
        const double y = cell.y() + (cell.height() - diameter) / 2.0;
        painter.drawEllipse(QRectF(x, y, diameter, diameter));
    };
}

ScintillaWidget::MarginPainter ScintillaWidget::colorPainter(const QVariantHash &session) const {
    const auto outline = QColor::fromString(session.value("fore").toString());
    const auto background = QColor::fromString(session.value("back").toString());
    return [this, outline, background](QPainter &painter, const QRect &cell, int line) {
        const auto it = m_marginColors.constFind(line);
        if (it == m_marginColors.cend() || (markerGet(line) & (1 << ScintillaMarker::Debug))) return;

        const auto &colors = it.value();
        const int size = qMin(12, cell.height());
        const int offset = colors.size() > 1 ? 2 : 0;
        const int side = size - offset;
        const int x = cell.x() + (cell.width() - size) / 2;
        const int y = cell.y() + (cell.height() - size) / 2;
        const auto draw = [&](const QRect &rect, const QColor &color) {
            painter.fillRect(rect, outline);
            const auto inner = rect.adjusted(1, 1, -1, -1);
            if (color.alpha() < 255) painter.fillRect(inner, background);
            painter.fillRect(inner, color);
        };
        if (offset) draw(QRect(x + offset, y, side, side), colors.at(1).color);
        draw(QRect(x, y + offset, side, side), colors.first().color);
    };
}
