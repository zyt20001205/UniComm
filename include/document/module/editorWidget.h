#ifndef UNICOMM_EDITORWIDGET_H
#define UNICOMM_EDITORWIDGET_H

#include <QJsonObject>

#include "documentWidget.h"
#include "types/scintillaType.h"

class QVBoxLayout;
class ScintillaWidget;
class SearchWidget;
class WebviewWidget;

class EditorWidget : public DocumentWidget {
    Q_OBJECT

public:
    explicit EditorWidget(const QJsonObject &documentConfig, const QUrl &documentUrl, QWidget *parent = nullptr);

    ~EditorWidget() override;

    void frontendInit() override;

    [[nodiscard]] ScintillaWidget *handler() const { return m_scintillaWidget; }

    void fontSet(const QJsonObject &font);

    void indentSet(const QJsonObject &indent);

    void languageSet(const QString &languageId);

    [[nodiscard]] QString documentSave() override;

    [[nodiscard]] bool documentModified() const override;

    [[nodiscard]] QVariant actionGet(DocumentAction::Value action) const override;

    void actionSet(DocumentAction::Value action) override;

    bool eventFilter(QObject *watched, QEvent *event) override;

protected:
    virtual void selectionChange();

    virtual void charAdd(int) {}

    bool symbolPair(QChar ch);

    virtual void indicatorInit() const;

    virtual void marginInit() const;

    virtual void markerInit() const;

    virtual void styleInit() const;

    QString m_languageId;
    QVBoxLayout *m_editorLayout{};
    ScintillaWidget *m_scintillaWidget{};
    SearchWidget *m_searchWidget{};
    QVariantHash m_selection{};

    QTimer *m_selectionTimer{};

private:
    void documentOpen() const;

    void previewInit();

    void templateLoad() const;

    WebviewWidget *m_webviewWidget{};
    QJsonObject m_config{};
};

#endif //UNICOMM_EDITORWIDGET_H
