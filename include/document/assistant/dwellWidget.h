#ifndef UNICOMM_DWELLWIDGET_H
#define UNICOMM_DWELLWIDGET_H

#include <QJsonObject>
#include <QUrl>

#include "document/module/scintilla/scintillaWidget.h"

class PreviewWidget;

class DwellWidget final : public QObject {
    Q_OBJECT

public:
    explicit DwellWidget(QObject *parent = nullptr);

    ~DwellWidget() override = default;

    void propertySet();

    void diagnosticShow(const QVariantHash &diagnosticSession, const QString &message);

    void hoverShow(const QVariantHash &hoverSession, const QString &message);

    void dwellHide();

    Q_INVOKABLE bool codeActionEnabled(const QJsonObject &action) const;

    Q_INVOKABLE void codeActionAccept(const QJsonObject &action);

    Q_INVOKABLE void suggestionAccept(const QString &text);

    bool eventFilter(QObject *watched, QEvent *event) override;

signals:
    void setText(const QUrl &documentUrl, const QString &text, int startLine, int startCharacter, int endLine, int endCharacter);

private:
    struct Target {
        QUrl documentUrl;
        ScintillaWidget::Utf16IndexRange range;
    };

    void previewUpdate() const;

    void linkActivate(const QUrl &url);

    PreviewWidget *m_preview{};
    QObject *m_actionMenu{};
    QObject *m_spellingMenu{};
    Target m_target{};
    QPoint m_hoverPosition{};
    QString m_diagnosticHtml{};
    QString m_hoverHtml{};
    QUrl m_documentUrl{};
};

#endif //UNICOMM_DWELLWIDGET_H
