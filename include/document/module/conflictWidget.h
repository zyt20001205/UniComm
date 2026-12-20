#ifndef UNICOMM_CONFLICTWIDGET_H
#define UNICOMM_CONFLICTWIDGET_H

#include <array>

#include "documentWidget.h"
#include "document/module/diffScroll.h"
#include "document/module/editorWidget.h"

class DiffOverlay;
class ResolveWidget;
struct GitDiffResult;

class ConflictWidget final : public DocumentWidget {
    Q_OBJECT

public:
    ConflictWidget(const QJsonObject &documentConfig, const QUrl &documentUrl, QWidget *parent = nullptr);

    void frontendInit() override;

    [[nodiscard]] ScintillaWidget *handler() const { return m_baseEditor->handler(); }

    [[nodiscard]] QString documentSave() override;

    [[nodiscard]] bool documentModified() const override;

    [[nodiscard]] QVariant actionGet(DocumentAction::Value action) const override;

    void actionSet(DocumentAction::Value action) override;

signals:
    void reloadDocument(const QString &documentPath);

private:
    void diffSet(ScintillaWidget *ours, ScintillaWidget *theirs, const GitDiffResult &oursDiff, const GitDiffResult &theirsDiff);

    void scrollSync(int source);

    void resolveFinish();

    EditorWidget *m_baseEditor{};
    ResolveWidget *m_resolveWidget{};
    DiffOverlay *m_diffOverlay{};
    std::array<ScintillaWidget *, 3> m_editors{};
    std::array<DiffScroll::Anchors, 2> m_scrollAnchors{}; // Ours, Theirs
    bool m_scrolling{};
};

#endif //UNICOMM_CONFLICTWIDGET_H
