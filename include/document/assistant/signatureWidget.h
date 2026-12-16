#ifndef UNICOMM_SIGNATUREWIDGET_H
#define UNICOMM_SIGNATUREWIDGET_H

#include <QFont>
#include <QJsonObject>
#include <QUrl>
#include <QVariantHash>

class SignatureWidget final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QFont font MEMBER m_font NOTIFY fontChanged)
    Q_PROPERTY(QString text READ textGet NOTIFY textChanged)
    Q_PROPERTY(bool visible MEMBER m_visible)

public:
    explicit SignatureWidget(QObject *parent = nullptr);

    ~SignatureWidget() override;

    void propertySet();

    [[nodiscard]] QString textGet() const {
        return m_text;
    }

    void fontSet(const QString &family, qreal pointSize);

    [[nodiscard]] bool isVisible() const {
        return m_visible;
    }

    void signatureShow(const QVariantHash &signatureSession, const QJsonObject &result);

    void signatureHide();

    void signatureNext();

signals:
    void fontChanged();

    void textChanged();

    void showSignature(const QPoint &position);

    void hideSignature();

    void setTextSelected(const QUrl &documentUrl, const QString &text);

    void addChar(const QUrl &documentUrl, QChar character);

private:
    QObject *m_popup{};
    QFont m_font{};
    QString m_text{};
    bool m_visible{};
    QUrl m_documentUrl{};
};

#endif //UNICOMM_SIGNATUREWIDGET_H
