#ifndef UNICOMM_DWELLWIDGET_H
#define UNICOMM_DWELLWIDGET_H

#include <QUrl>
#include <QPoint>
#include <QObject>

class WebviewWidget;

class DwellWidget final : public QObject {
    Q_OBJECT

public:
    explicit DwellWidget(QObject *parent = nullptr);

    ~DwellWidget() override = default;

    void propertySet();

    void diagnosticShow(const QVariantHash &diagnosticSession, const QString &message);

    void hoverShow(const QVariantHash &hoverSession, const QString &message);

    void dwellHide();

    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void previewUpdate() const;

    void templateLoad() const;

    WebviewWidget *m_preview{};
    QMetaObject::Connection m_hold{};
    QPoint m_hoverPosition{};
    QString m_diagnosticHtml{};
    QString m_hoverHtml{};
    QUrl m_documentUrl{};
};

#endif //UNICOMM_DWELLWIDGET_H
