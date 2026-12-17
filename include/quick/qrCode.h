#ifndef UNICOMM_QRCODE_H
#define UNICOMM_QRCODE_H

#include <QImage>
#include <QQuickPaintedItem>
#include <QtQmlIntegration/qqmlintegration.h>

class QrCode : public QQuickPaintedItem {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString text READ textGet WRITE textSet NOTIFY textChanged)
    Q_PROPERTY(QColor foreground MEMBER m_foreground NOTIFY foregroundChanged)
    Q_PROPERTY(QColor background MEMBER m_background NOTIFY backgroundChanged)

public:
    explicit QrCode(QQuickItem *parent = nullptr);

    [[nodiscard]] QString textGet() const { return m_text; }

    void textSet(const QString &text);

    void paint(QPainter *painter) override;

signals:
    void textChanged();

    void foregroundChanged();

    void backgroundChanged();

private:
    QString m_text{};
    QImage m_image{};
    QColor m_foreground{Qt::black};
    QColor m_background{Qt::white};
};

#endif //UNICOMM_QRCODE_H
