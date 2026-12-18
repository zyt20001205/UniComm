#ifndef UNICOMM_SYMBOLWIDGET_H
#define UNICOMM_SYMBOLWIDGET_H

#include <QJsonArray>
#include <QQuickWidget>
#include <QtQmlIntegration/qqmlintegration.h>

#include "types/scintillaType.h"

class SymbolWidget : public QQuickWidget {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("SymbolWidget is created by C++.")
    Q_PROPERTY(QVariantList model READ modelGet NOTIFY modelChanged)

public:
    explicit SymbolWidget(QWidget *parent = nullptr);

    void frontendInit();

    [[nodiscard]] QVariantList modelGet() const {
        return m_model;
    }

    void documentSymbolSet(const QJsonArray &result);

    void documentSymbolShow(const Utf16Index &index);

    Q_INVOKABLE void indicatorFill(const Utf16IndexRange &range);

signals:
    void modelChanged();

    void setFocus(bool status);

    void setIndex(const Utf16Index &index);

    void fillIndicator(ScintillaIndicator::Value type, const Utf16IndexRange &range, int time);

private:
    static QVariantList symbolParse(const QJsonArray &result, const Utf16Index &index);

    QVariantList m_model{};
    QJsonArray m_symbol{};
};

#endif //UNICOMM_SYMBOLWIDGET_H
