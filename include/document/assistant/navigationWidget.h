#ifndef UNICOMM_NAVIGATIONWIDGET_H
#define UNICOMM_NAVIGATIONWIDGET_H

#include <QFont>
#include <QSizeF>
#include <QUrl>
#include <QVariant>
#include <QtQmlIntegration/qqmlintegration.h>

#include "types/scintillaType.h"

class NavigationWidget final : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("NavigationWidget is created by C++.")
    Q_PROPERTY(QVariantList model READ modelGet NOTIFY modelChanged)
    Q_PROPERTY(QFont font MEMBER m_font NOTIFY fontChanged)
    Q_PROPERTY(bool visible MEMBER m_visible)
    Q_PROPERTY(QString previewText READ previewTextGet NOTIFY previewTextChanged)
    Q_PROPERTY(qreal rowHeight READ rowHeightGet NOTIFY sizesChanged)
    Q_PROPERTY(QSizeF contentSize READ contentSizeGet NOTIFY sizesChanged)

public:
    explicit NavigationWidget(QObject *parent = nullptr);

    ~NavigationWidget() override;

    void frontendInit();

    [[nodiscard]] QVariantList modelGet() const {
        return m_model;
    }

    [[nodiscard]] QString previewTextGet() const {
        return m_previewText;
    }

    [[nodiscard]] qreal rowHeightGet() const {
        return m_rowHeight;
    }

    [[nodiscard]] QSizeF contentSizeGet() const {
        return m_contentSize;
    }

    void fontSet(const QString &family, qreal pointSize);

    [[nodiscard]] bool isVisible() const { return m_visible; }

    void show(const QPoint &position, const QJsonArray &navigations);

    Q_INVOKABLE void hide();

    void prev() const { QMetaObject::invokeMethod(m_popup, "prev"); }

    void next() const { QMetaObject::invokeMethod(m_popup, "next"); }

    void accept() const { QMetaObject::invokeMethod(m_popup, "accept"); }

    Q_INVOKABLE void accept(int index);

    Q_INVOKABLE void previewRequest(int index);

signals:
    void fontChanged();

    void modelChanged();

    void previewTextChanged();

    void sizesChanged();

    void navigate(const QUrl &documentUrl, const Utf16IndexRange &range);

private:
    void sizesRefresh();

    QObject *m_popup{};
    bool m_visible{};
    QVariantList m_model{};
    QString m_previewText{};
    QFont m_font{};
    qreal m_rowHeight{28};
    QSizeF m_contentSize{0, 0};
};

#endif //UNICOMM_NAVIGATIONWIDGET_H
