#include "document/module/scintilla/scintillaWidget.h"

#include <QScrollBar>
#include <QTimer>

// public: annotation
void ScintillaWidget::annotationClear() const {
    send(SCI_ANNOTATIONCLEARALL); // NOLINT
}

void ScintillaWidget::annotationSet(const int line, const QString &annotation) const {
    send(SCI_ANNOTATIONSETTEXT, line, reinterpret_cast<sptr_t>(annotation.toUtf8().constData()));
    send(SCI_ANNOTATIONSETSTYLE, line, ScintillaStyle::Annotation); // NOLINT
}

void ScintillaWidget::eolAnnotationClear() const {
    send(SCI_EOLANNOTATIONCLEARALL); // NOLINT
}

void ScintillaWidget::eolAnnotationSet(const int line, const QString &annotation) const {
    send(SCI_EOLANNOTATIONSETTEXT, line, reinterpret_cast<sptr_t>(annotation.toUtf8().constData()));
    send(SCI_EOLANNOTATIONSETSTYLE, line, ScintillaStyle::EolAnnotation); // NOLINT
}

// public: brace
void ScintillaWidget::braceHighlight(const QSet<QChar> &braces) const {
    const Scintilla::Position position = positionGet();
    const Scintilla::Position previous = send(SCI_POSITIONBEFORE, position);
    for (const Scintilla::Position brace: {previous, position}) {
        const auto ch = QChar::fromLatin1(static_cast<char>(send(SCI_GETCHARAT, brace)));
        if (!braces.contains(ch)) continue;
        const Scintilla::Position match = send(SCI_BRACEMATCH, brace, 0);
        if (match == -1) {
            send(SCI_BRACEBADLIGHT, brace); // NOLINT
            send(SCI_SETHIGHLIGHTGUIDE, 0); // NOLINT
        } else {
            send(SCI_BRACEHIGHLIGHT, brace, match); // NOLINT
            const auto column = qMin(send(SCI_GETCOLUMN, brace), send(SCI_GETCOLUMN, match));
            send(SCI_SETHIGHLIGHTGUIDE, column); // NOLINT
        }
        return;
    }
    send(SCI_BRACEHIGHLIGHT, -1, -1); // NOLINT
    send(SCI_SETHIGHLIGHTGUIDE, 0); // NOLINT
}

// public: indicator
void ScintillaWidget::indicatorDefine(const ScintillaIndicator::Value type, const QVariantHash &session) {
    m_documentStyle.indicators[type].insert(session);
    const auto end = session.cend();
    if (const auto it = session.constFind("style"); it != end) send(SCI_INDICSETSTYLE, type, it->toInt()); // NOLINT
    if (const auto it = session.constFind("fore"); it != end) send(SCI_INDICSETFORE, type, colorGet(it->toString())); // NOLINT
    if (const auto it = session.constFind("strokeWidth"); it != end) send(SCI_INDICSETSTROKEWIDTH, type, qRound(it->toDouble() * 100)); // NOLINT
    if (const auto it = session.constFind("alpha"); it != end) send(SCI_INDICSETALPHA, type, it->toInt()); // NOLINT
    if (const auto it = session.constFind("outlineAlpha"); it != end) send(SCI_INDICSETOUTLINEALPHA, type, it->toInt()); // NOLINT
    if (const auto it = session.constFind("under"); it != end) send(SCI_INDICSETUNDER, type, it->toBool()); // NOLINT
    if (const auto it = session.constFind("hoverStyle"); it != end) send(SCI_INDICSETHOVERSTYLE, type, it->toInt()); // NOLINT
    // if (const auto it = session.constFind("hoverFore"); it != end) send(SCI_INDICSETHOVERFORE, type, colorGet(it->toString())); // NOLINT
    // if (const auto it = session.constFind("flags"); it != end) send(SCI_INDICSETFLAGS, type, it->toInt()); // NOLINT
    if (const auto it = session.constFind("stripe"); it != end) {
        m_stripes.removeOne(type);
        if (it->toBool()) m_stripes.append(type);
    }
    verticalScrollBar()->update();
}

void ScintillaWidget::indicatorFill(const ScintillaIndicator::Value type, const Utf16IndexRange &range, const int time) const {
    const PositionRange positions{positionGet(range.start), positionGet(range.end)};
    indicatorFillRange(type, positions);
    if (time == -1 || positions.start >= positions.end) return;
    QTimer::singleShot(time, this, [this, type, range] { indicatorClear(type, range); });
}

void ScintillaWidget::indicatorClear(const ScintillaIndicator::Value type, const Utf16IndexRange &range) const {
    Scintilla::Position start{};
    Scintilla::Position length;
    if (range.start.line != -1) {
        start = positionGet(range.start);
        length = positionGet(range.end) - start;
    } else {
        length = lengthGet();
    }
    send(SCI_SETINDICATORCURRENT, type); // NOLINT
    send(SCI_INDICATORCLEARRANGE, start, length); // NOLINT
}

int ScintillaWidget::indicatorGet(const Scintilla::Position position) const {
    return static_cast<int>(send(SCI_INDICATORALLONFOR, position));
}

// private: indicator
void ScintillaWidget::indicatorFillRange(const ScintillaIndicator::Value type, const PositionRange &range) const {
    const auto length = range.end - range.start;
    if (length <= 0) return;
    send(SCI_SETINDICATORCURRENT, type); // NOLINT
    send(SCI_INDICATORFILLRANGE, range.start, length); // NOLINT
}
