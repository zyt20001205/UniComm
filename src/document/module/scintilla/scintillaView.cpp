#include "document/module/scintilla/scintillaWidget.h"

#include <QMouseEvent>
#include <QPainter>
#include <QScrollBar>
#include <QTimer>
#include <ranges>
#include <utility>

class ScintillaWidget::ScrollBar final : public QScrollBar {
public:
    explicit ScrollBar(ScintillaWidget *editor)
        : QScrollBar(Qt::Vertical, editor), m_editor(editor) {
        setMouseTracking(true);
        m_timer.setSingleShot(true);
        m_timer.setInterval(200);
        connect(&m_timer, &QTimer::timeout, this, &ScrollBar::previewShow);
    }

protected:
    void mouseMoveEvent(QMouseEvent *event) override {
        QScrollBar::mouseMoveEvent(event);
        if (event->buttons()) return;
        m_hoverY = event->pos().y();
        if (m_preview && m_preview->isVisible()) previewShow();
        else m_timer.start();
    }

    void mousePressEvent(QMouseEvent *event) override {
        previewHide();
        QScrollBar::mousePressEvent(event);
    }

    void leaveEvent(QEvent *event) override {
        previewHide();
        QScrollBar::leaveEvent(event);
    }

    void hideEvent(QHideEvent *event) override {
        previewHide();
        QScrollBar::hideEvent(event);
    }

    void paintEvent(QPaintEvent *event) override {
        QScrollBar::paintEvent(event);
        if (!m_editor->m_stripes.isEmpty() && maximum() > 0 && height() >= 2) {
            QPainter painter(this);
            const auto length = m_editor->lengthGet();
            const qint64 lines = maximum() + pageStep();
            for (const auto type: std::as_const(m_editor->m_stripes)) {
                const auto fore = m_editor->send(SCI_INDICGETFORE, type);
                const QColor color(fore & 0xff, (fore >> 8) & 0xff, (fore >> 16) & 0xff);
                for (Scintilla::Position pos = 0; pos < length;) {
                    const auto end = m_editor->send(SCI_INDICATOREND, type, pos);
                    if (end <= pos) break;
                    if (!m_editor->send(SCI_INDICATORVALUEAT, type, pos)) {
                        pos = end;
                        continue;
                    }
                    const auto line = m_editor->lineGet(pos);
                    const auto visible = m_editor->send(SCI_VISIBLEFROMDOCLINE, line);
                    const int y = qMin(height() - 2, static_cast<int>(visible * height() / lines));
                    painter.fillRect(0, y, width(), 2, color);
                    if (y == height() - 2) break;

                    // Skip matches that would paint the same pixel row.
                    const auto nextVisible = ((y + 1) * lines + height() - 1) / height();
                    const auto nextLine = qMax(line + 1, m_editor->send(SCI_DOCLINEFROMVISIBLE, nextVisible));
                    pos = qMax(end, m_editor->send(SCI_POSITIONFROMLINE, nextLine));
                }
            }
        }
    }

private:
    void previewShow() {
        if (!m_preview) {
            m_preview = new ScintillaWidget(m_editor);
            m_preview->setObjectName("scrollPreview");
            m_preview->setFocusPolicy(Qt::NoFocus);
            m_preview->setAttribute(Qt::WA_TransparentForMouseEvents);
            m_preview->setFrameShape(StyledPanel);
            m_preview->setHScrollBar(false);
            m_preview->setVScrollBar(false);
            m_preview->setWrapMode(SC_WRAP_NONE);
            m_preview->annotationSetVisible(ANNOTATION_HIDDEN);
            m_editor->documentShare(m_preview);
            m_preview->ensurePolished();
            auto *viewport = m_preview->viewport();
            auto palette = viewport->palette();
            const auto back = m_preview->styleBack(ScintillaStyle::Default);
            palette.setColor(viewport->backgroundRole(), QColor(back & 0xff, (back >> 8) & 0xff, (back >> 16) & 0xff));
            viewport->setPalette(palette);
            viewport->setAutoFillBackground(true);
        } else if (!m_preview->isVisible()) {
            m_preview->setZoom(m_editor->zoom());
            m_preview->m_marginColors = m_editor->m_marginColors;
        }

        const int lines = m_preview->lineCountGet();
        // Map the scrollbar to display lines before resolving folds and wrapped lines.
        const qint64 last = maximum() + pageStep() - 1;
        const auto visible = last * m_hoverY / qMax(1, height() - 1);
        const int line = static_cast<int>(m_editor->docLineFromVisible(visible));
        const auto area = m_editor->viewport()->geometry();
        const int lineHeight = m_preview->lineHeightGet();
        const auto margins = m_preview->contentsMargins();
        const int border = margins.top() + margins.bottom();
        const int rows = qBound(1, (area.height() - border) / lineHeight, qMin(11, lines));
        const int h = qMin(area.height(), rows * lineHeight + border);
        const int y = qBound(area.top(), mapTo(m_editor, QPoint(0, m_hoverY)).y() - h / 2, area.bottom() - h + 1);
        m_preview->setGeometry(area.left(), y, area.width(), h);
        if (!m_preview->isVisible()) {
            m_preview->show();
            m_preview->raise();
        }
        m_preview->firstVisibleLineSet(qBound(0, line - rows / 2, lines - rows));
    }

    void previewHide() {
        m_timer.stop();
        if (m_preview) m_preview->hide();
    }

    ScintillaWidget *m_editor;
    ScintillaWidget *m_preview{};
    QTimer m_timer;
    int m_hoverY{};
};

// public: eol
bool ScintillaWidget::eolViewGet() const {
    return send(SCI_GETVIEWEOL);
}

void ScintillaWidget::eolViewSet(const bool status) const {
    send(SCI_SETVIEWEOL, status); // NOLINT
}

// public: white space
ScintillaWhiteSpace::Value ScintillaWidget::whiteSpaceViewGet() const {
    return static_cast<ScintillaWhiteSpace::Value>(send(SCI_GETVIEWWS));
}

void ScintillaWidget::whiteSpaceViewSet(const ScintillaWhiteSpace::Value mode) const {
    send(SCI_SETVIEWWS, mode); // NOLINT
}

// public: first visible line
int ScintillaWidget::firstVisibleLineGet() const {
    return static_cast<int>(send(SCI_GETFIRSTVISIBLELINE));
}

void ScintillaWidget::firstVisibleLineSet(const int line) const {
    send(SCI_SETFIRSTVISIBLELINE, line); // NOLINT
}

// public: focus
void ScintillaWidget::focusSet(const bool status) const {
    send(SCI_SETFOCUS, status); // NOLINT
}

// public: fold
void ScintillaWidget::foldDefine(const QVariantHash &session) {
    m_documentStyle.fold.insert(session);
    const auto end = session.cend();
    if (const auto it = session.constFind("automatic"); it != end) send(SCI_SETAUTOMATICFOLD, it->toInt()); // NOLINT
    // if (const auto it = session.constFind("flags"); it != end) send(SCI_SETFOLDFLAGS, it->toInt()); // NOLINT
    if (const auto it = session.constFind("displayTextStyle"); it != end) send(SCI_FOLDDISPLAYTEXTSETSTYLE, it->toInt()); // NOLINT
    if (const auto it = session.constFind("defaultDisplayText"); it != end) send(SCI_SETDEFAULTFOLDDISPLAYTEXT, 0, reinterpret_cast<sptr_t>(it->toString().toUtf8().constData())); // NOLINT
    if (const auto it = session.constFind("marginColour"); it != end) send(SCI_SETFOLDMARGINCOLOUR, true, colorGet(it->toString())); // NOLINT
    if (const auto it = session.constFind("marginHiColour"); it != end) send(SCI_SETFOLDMARGINHICOLOUR, true, colorGet(it->toString())); // NOLINT
}

void ScintillaWidget::foldLevelSet(const int line, const int level) const {
    send(SCI_SETFOLDLEVEL, line, level); // NOLINT
}

QList<int> ScintillaWidget::foldedLinesGet() const {
    QList<int> lines;
    for (auto line = send(SCI_CONTRACTEDFOLDNEXT, 0); line >= 0; line = send(SCI_CONTRACTEDFOLDNEXT, line + 1)) {
        lines.append(static_cast<int>(line));
    }
    return lines;
}

void ScintillaWidget::foldedLinesSet(const QList<int> &lines) const {
    // Restore nested folds before hiding them inside their parents.
    for (const int line: std::views::reverse(lines)) {
        if (send(SCI_GETFOLDLEVEL, line) & SC_FOLDLEVELHEADERFLAG)
            send(SCI_FOLDLINE, line, ScintillaFoldAction::Contract); // NOLINT
    }
}

void ScintillaWidget::foldCurrent(const ScintillaFoldAction::Value action) const {
    if (const int line = foldHeaderGet(); line >= 0) send(SCI_FOLDLINE, line, action); // NOLINT
}

void ScintillaWidget::foldRecursively(const ScintillaFoldAction::Value action) const {
    if (const int line = foldHeaderGet(); line >= 0) send(SCI_FOLDCHILDREN, line, action); // NOLINT
}

void ScintillaWidget::foldAll(const ScintillaFoldAction::Value action) const {
    send(SCI_FOLDALL, action | SC_FOLDACTION_CONTRACT_EVERY_LEVEL); // NOLINT
}

// public: line height
int ScintillaWidget::lineHeightGet() const {
    return static_cast<int>(send(SCI_TEXTHEIGHT, 0));
}

void ScintillaWidget::lineHeightSet(const qreal ratio) {
    m_documentStyle.lineHeight = ratio;
    const int height = lineHeightGet() - static_cast<int>(extraAscent() + extraDescent());
    const int extra = qRound(height * ratio) - height;
    setExtraAscent(extra / 2);
    setExtraDescent(extra - extra / 2);
    emit lineHeightChanged(ratio);
}

// private: fold
int ScintillaWidget::foldHeaderGet() const {
    const int line = lineGet(positionGet());
    if (send(SCI_GETFOLDLEVEL, line) & SC_FOLDLEVELHEADERFLAG) return line;
    return static_cast<int>(send(SCI_GETFOLDPARENT, line));
}

// private: scrollbar
void ScintillaWidget::scrollBarInit() {
    auto *bar = new ScrollBar(this);
    setVerticalScrollBar(bar);
    connect(bar, &QScrollBar::valueChanged, this, &ScintillaEditBase::scrollVertical);
    connect(this, &ScintillaEdit::modified, bar, [this, bar](const Scintilla::ModificationFlags type) {
        using Scintilla::ModificationFlags;
        if (m_stripes.isEmpty()) return;
        if (Scintilla::FlagSet(type, ModificationFlags::ChangeIndicator | ModificationFlags::InsertText | ModificationFlags::DeleteText)) bar->update();
    });
}
