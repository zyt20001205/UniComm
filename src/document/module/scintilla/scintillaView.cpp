#include "document/module/scintilla/scintillaWidget.h"

#include <QPainter>
#include <QScrollBar>
#include <utility>

class ScintillaWidget::ScrollBar final : public QScrollBar {
public:
    explicit ScrollBar(ScintillaWidget *editor)
        : QScrollBar(Qt::Vertical, editor), m_editor(editor) {
    }

protected:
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
    ScintillaWidget *m_editor;
};

// public: eol
bool ScintillaWidget::eolViewGet() const {
    return send(SCI_GETVIEWEOL);
}

void ScintillaWidget::eolViewSet(const bool status) const {
    send(SCI_SETVIEWEOL, status); // NOLINT
}

// public: focus
void ScintillaWidget::focusSet(const bool status) const {
    send(SCI_SETFOCUS, status); // NOLINT
}

// public: fold
void ScintillaWidget::foldDefine(const QVariantHash &session) const {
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
