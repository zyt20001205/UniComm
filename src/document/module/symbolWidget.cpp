#include "document/module/symbolWidget.h"

#include <QJsonObject>

#include "globals.h"
#include "core/globalManager.h"

// public
SymbolWidget::SymbolWidget(QWidget *parent)
    : QQuickWidget(g_globalManager->engineGet(), parent) {
    setFixedHeight(24);
}

void SymbolWidget::frontendInit() {
    setInitialProperties({
        {"symbolWidget", QVariant::fromValue(this)}
    });

    setResizeMode(SizeRootObjectToView);
    setSource(QUrl("qrc:/qml/document/module/symbolWidget.qml"));
}

void SymbolWidget::documentSymbolSet(const QJsonArray &result) {
    m_symbol = result;
}

void SymbolWidget::documentSymbolShow(const Utf16Index &index) {
    const auto symbolList = symbolParse(m_symbol, index);
    if (m_model == symbolList) return;
    m_model = symbolList;
    emit modelChanged();
}

void SymbolWidget::indicatorFill(const Utf16IndexRange &range) {
    emit setFocus(true);
    emit setIndex(range.start);
    emit fillIndicator(ScintillaIndicator::Current, range, 1000);
}

QVariantList SymbolWidget::symbolParse(const QJsonArray &result, const Utf16Index &index) {
    QVariantList symbolList{};
    for (const auto &value: result) {
        const auto symbol = value.toObject();
        const auto start = symbol["range"]["start"];
        const auto end = symbol["range"]["end"];
        const Utf16IndexRange range{
            {start["line"].toInt(), start["character"].toInt()},
            {end["line"].toInt(), end["character"].toInt()}
        };
        if (!range.contains(index)) continue;
        symbolList.append(QVariantHash{
            {"kind", symbol["kind"].toInt()},
            {"text", symbol["name"].toString()},
            {"detail", symbol["detail"].toString().trimmed()},
            {"range", QVariant::fromValue(range)}
        });
        if (symbol.contains("children")) {
            const auto children = symbol["children"].toArray();
            symbolList.append(symbolParse(children, index));
        }
        return symbolList;
    }
    return {};
}
