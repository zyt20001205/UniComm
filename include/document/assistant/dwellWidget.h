#ifndef UNICOMM_DWELLWIDGET_H
#define UNICOMM_DWELLWIDGET_H

#include <QJsonObject>
#include <QObject>
#include <QTimer>
#include <QUrl>

#include "types/scintillaType.h"

class PreviewWidget;

class DwellWidget final : public QObject {
    Q_OBJECT

public:
    explicit DwellWidget(QObject *parent = nullptr);

    ~DwellWidget() override = default;

    void frontendInit();

    void diagnosticSet(const QUrl &documentUrl, const QPoint &position, const QString &message);

    void hoverSet(const QUrl &documentUrl, const QJsonValue &contents);

    void hide(const QUrl &documentUrl);

    Q_INVOKABLE bool codeActionEnabled(const QJsonObject &action) const;

    Q_INVOKABLE void codeActionAccept(const QJsonObject &action);

    Q_INVOKABLE void suggestionAccept(const QString &text);

    bool eventFilter(QObject *watched, QEvent *event) override;

signals:
    void setText(const QUrl &documentUrl, const Utf16TextEdit &edit);

private:
    struct Target {
        QUrl documentUrl;
        Utf16IndexRange range;
    };

    void _hide();

    void previewUpdate() const;

    void linkHandle(const QUrl &url);

    PreviewWidget *m_preview{};
    QTimer m_hideTimer;
    QObject *m_actionMenu{};
    QObject *m_spellingMenu{};
    Target m_target{};
    QPoint m_position{};
    QString m_diagnosticHtml{};
    QString m_hoverHtml{};
    QUrl m_documentUrl{};
};

#endif //UNICOMM_DWELLWIDGET_H
