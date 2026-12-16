#ifndef UNICOMM_SIGNATUREWIDGET_H
#define UNICOMM_SIGNATUREWIDGET_H

#include <QFont>
#include <QJsonObject>
#include <QObject>
#include <QPoint>

class SignatureWidget final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QFont font MEMBER m_font NOTIFY fontChanged)
    Q_PROPERTY(QString text READ textGet NOTIFY textChanged)

public:
    explicit SignatureWidget(QObject *parent = nullptr);

    ~SignatureWidget() override;

    void propertySet();

    [[nodiscard]] QString textGet() const {
        return m_text;
    }

    void fontSet(const QString &family, qreal pointSize);

    void signatureShow(const QPoint &position, const QJsonObject &result);

    void signatureHide();

signals:
    void fontChanged();

    void textChanged();

    void showSignature(const QPoint &position);

    void hideSignature();

private:
    QObject *m_popup{};
    QFont m_font{};
    QString m_text{};
};

#endif //UNICOMM_SIGNATUREWIDGET_H
