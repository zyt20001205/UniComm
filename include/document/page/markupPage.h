#ifndef UNICOMM_MARKUPPAGE_H
#define UNICOMM_MARKUPPAGE_H

#include "documentPage.h"
#include "document/module/editorWidget.h"

class WebviewWidget;

class MarkupPage final : public DocumentPage {
    Q_OBJECT

public:
    explicit MarkupPage(const QJsonObject &documentConfig = QJsonObject(), const QUrl &documentUrl = QUrl());

    ~MarkupPage() override = default;

    void propertySet() const;

    [[nodiscard]] ScintillaWidget *handler() const { return m_editorWidget->handler(); }

    [[nodiscard]] QString documentSave() override;

    [[nodiscard]] bool documentModified() const override;

signals:
    void changeSelection(const QHash<QString, int> &selection);

    void notificationJson(const QString &method, const QJsonObject &params);

    void requestCompletion(const QUrl &documentUrl, int line, int character);

private:
    void savepointChange(bool status);

    void templateLoad() const;

    EditorWidget *m_editorWidget{};
    WebviewWidget *m_webviewWidget{};
};

#endif //UNICOMM_MARKUPPAGE_H
