#ifndef UNICOMM_NAVIGATIONWIDGET_H
#define UNICOMM_NAVIGATIONWIDGET_H

#include <QFont>
#include <QSizeF>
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
    Q_PROPERTY(QString detailText READ detailTextGet NOTIFY detailTextChanged)
    Q_PROPERTY(qreal rowHeight READ rowHeightGet NOTIFY sizesChanged)
    Q_PROPERTY(QSizeF contentSize READ contentSizeGet NOTIFY sizesChanged)

public:
    explicit NavigationWidget(QObject *parent = nullptr);

    ~NavigationWidget() override;

    void frontendInit();

    [[nodiscard]] QVariantList modelGet() const {
        return m_model;
    }

    [[nodiscard]] QString detailTextGet() const {
        return m_detailText;
    }

    [[nodiscard]] qreal rowHeightGet() const {
        return m_rowHeight;
    }

    [[nodiscard]] QSizeF contentSizeGet() const {
        return m_contentSize;
    }

    void fontSet(const QString &family, qreal pointSize);

    [[nodiscard]] bool isVisible() const { return m_visible; }

    void navigationShow(const QPoint &position, const QJsonArray &navigations, bool prepend);

    Q_INVOKABLE void navigationHide();

    void navigationPrev() const { QMetaObject::invokeMethod(m_popup, "selectPrevious"); }

    void navigationNext() const { QMetaObject::invokeMethod(m_popup, "selectNext"); }

    void navigationAccept() const { QMetaObject::invokeMethod(m_popup, "acceptSelection"); }

    Q_INVOKABLE void detailReload(int index);

    Q_INVOKABLE void indicatorInsert(int index);

signals:
    void fontChanged();

    void modelChanged();

    void detailTextChanged();

    void sizesChanged();

    void setIndex(const QUrl &documentUrl, const Utf16Index &index);

    void insertIndicator(const QUrl &documentUrl, ScintillaIndicator::Value type, const Utf16IndexRange &range, int time);

    void recordNavigation(const QUrl &documentUrl, const Utf16Index &index);

private:
    void sizesRefresh();

    QObject *m_popup{};
    bool m_visible{};
    QVariantList m_model{};
    QString m_detailText{};
    QFont m_font{};
    qreal m_rowHeight{28};
    QSizeF m_contentSize{0, 0};
};

#endif //UNICOMM_NAVIGATIONWIDGET_H
