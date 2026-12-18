#ifndef UNICOMM_SIGNATUREWIDGET_H
#define UNICOMM_SIGNATUREWIDGET_H

#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QPoint>
#include <QUrl>

class PreviewWidget;

class SignatureWidget final : public QObject {
    Q_OBJECT

public:
    explicit SignatureWidget(QObject *parent = nullptr);

    void frontendInit();

    void signatureShow(const QPoint &position, const QJsonObject &result);

    void signatureHide() const;

    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    bool signaturePrev();

    bool signatureNext();

    void previewUpdate() const;

    void linkHandle(const QUrl &url);

    PreviewWidget *m_preview{};
    QPoint m_position{};
    QJsonArray m_signatures{};
    qsizetype m_index{};
    int m_activeParameter{};
};

#endif //UNICOMM_SIGNATUREWIDGET_H
