#ifndef UNICOMM_TEXTPAGE_H
#define UNICOMM_TEXTPAGE_H

#include "documentPage.h"
#include "document/module/editorWidget.h"

class WebviewWidget;

class TextPage : public DocumentPage {
    Q_OBJECT

public:
    explicit TextPage(const QJsonObject &documentConfig = QJsonObject(), const QUrl &documentUrl = QUrl());

    ~TextPage() override = default;

    virtual void propertySet() const;

    [[nodiscard]] ScintillaWidget *handler() const { return m_editorWidget->handler(); }

    [[nodiscard]] QString documentSave() override;

    [[nodiscard]] bool documentModified() const override;

signals:
    void changeSelection(const QHash<QString, int> &selection);

protected:
    TextPage(const QUrl &documentUrl, EditorWidget *editorWidget);

    EditorWidget *const m_editorWidget;

private:
    void savepointChange(bool status);

    void templateLoad() const;

    WebviewWidget *m_webviewWidget{};
};

#endif //UNICOMM_TEXTPAGE_H
