#include "document/assistant/navigationWidget.h"

#include <QJsonArray>
#include <QQmlComponent>
#include <QtMath>

#include "globals.h"
#include "core/globalManager.h"
#include "document/documentModule.h"
#include "types/scintillaType.h"
#include "util/uniCast.h"

// public
NavigationWidget::NavigationWidget(QObject *parent)
    : QObject(parent) {
}

NavigationWidget::~NavigationWidget() {
    delete m_popup;
}

void NavigationWidget::frontendInit() {
    QQmlComponent component(g_globalManager->engineGet(), QUrl("qrc:/qml/document/assistant/navigationWidget.qml"));
    m_popup = component.createWithInitialProperties({{"navigationWidget", QVariant::fromValue(this)}});
    if (m_popup) m_popup->setParent(this);
    else qWarning().noquote() << component.errorString();
}

void NavigationWidget::fontSet(const QString &family, const qreal pointSize) {
    m_font.setFamily(family);
    m_font.setPointSizeF(pointSize);
    emit fontChanged();
    sizesRefresh();
}

void NavigationWidget::navigationShow(const QPoint &position, const QJsonArray &navigations, const bool prepend) {
    auto model = m_model;
    for (const auto &value: navigations) {
        const QJsonObject navigation = value.toObject();
        const LspUri uri = navigation["uri"].toString();
        const auto documentUrl = uni_cast<QUrl>(uri);
        const auto start = navigation["range"]["start"];
        const auto end = navigation["range"]["end"];
        const Utf16IndexRange range{
            {start["line"].toInt(), start["character"].toInt()},
            {end["line"].toInt(), end["character"].toInt()}
        };
        const QVariantHash item = {
            {"text", documentUrl.fileName()},
            {"documentUrl", documentUrl},
            {"range", QVariant::fromValue(range)}
        };
        if (prepend) model.prepend(item);
        else model.append(item);
    }
    if (m_model != model) {
        m_model = model;
        sizesRefresh();
        emit modelChanged();
    }
    if (!m_model.isEmpty()) QMetaObject::invokeMethod(m_popup, "popupShow", QPointF(position));
    else navigationHide();
}

void NavigationWidget::navigationHide() {
    if (!m_model.isEmpty()) {
        m_model.clear();
        sizesRefresh();
        emit modelChanged();
    }
    if (!m_detailText.isEmpty()) {
        m_detailText.clear();
        emit detailTextChanged();
    }
    if (m_visible) QMetaObject::invokeMethod(m_popup, "close");
}

void NavigationWidget::detailReload(const int index) {
    if (index < 0 || index >= m_model.size()) return;
    const auto item = m_model[index].toHash();
    const auto range = item["range"].value<Utf16IndexRange>();
    const int firstLine = qMax(0, range.start.line - 2);
    auto text = g_globalManager->documentModuleGet()->textGet(item["documentUrl"].toUrl(), {{firstLine, 0}, {range.start.line + 2, -1}});
    QString hintText{};
    if (!text.isNull()) {
        const auto general = g_globalManager->themeGet()["general"].toObject();
        text.replace("\r\n", "\n");
        text.replace('\r', '\n');
        auto lines = text.split('\n', Qt::KeepEmptyParts);
        const auto numberWidth = QString::number(firstLine + lines.size()).size();
        for (qsizetype i = 0; i < lines.size(); ++i) {
            const auto lineNumber = firstLine + i;
            const auto line = lines[i];
            QString content{};
            if (lineNumber >= range.start.line && lineNumber <= range.end.line) {
                const auto startCharacter = lineNumber == range.start.line ? range.start.character : 0;
                const auto endCharacter = lineNumber == range.end.line ? range.end.character : line.size();
                content = QString("%1<span style='color: %2;'>%3</span>%4").arg(
                    line.left(startCharacter).toHtmlEscaped(),
                    general["warningFore3"].toString(),
                    line.mid(startCharacter, endCharacter - startCharacter).toHtmlEscaped(),
                    line.mid(endCharacter).toHtmlEscaped());
            } else {
                content = line.toHtmlEscaped();
            }
            lines[i] = QString::number(lineNumber + 1).rightJustified(numberWidth) + "|" + content;
        }
        hintText = QString("<span style='white-space: pre;'>%1</span>").arg(lines.join("<br>"));
    }
    if (m_detailText == hintText) return;
    m_detailText = hintText;
    emit detailTextChanged();
}

void NavigationWidget::indicatorInsert(const int index) {
    if (index < 0 || index >= m_model.size()) return;
    const auto item = m_model[index].toHash();
    const auto documentUrl = item["documentUrl"].toUrl();
    const auto range = item["range"].value<Utf16IndexRange>();
    emit recordNavigation({}, {});
    emit recordNavigation(documentUrl, range.start);
    emit setIndex(documentUrl, range.start);
    emit insertIndicator(documentUrl, ScintillaIndicator::Current, range, 1000);
    navigationHide();
}

void NavigationWidget::sizesRefresh() {
    const QFontMetricsF metrics(m_font);
    const qreal rowHeight = qMax<qreal>(28, qCeil(metrics.height()) + 4);
    qreal width = 0;
    for (const auto &value: m_model) {
        width = qMax(width, metrics.horizontalAdvance(value.toHash()["text"].toString()));
    }
    const QSizeF contentSize(qCeil(width), m_model.size() * rowHeight);
    if (m_rowHeight == rowHeight && m_contentSize == contentSize) return;
    m_rowHeight = rowHeight;
    m_contentSize = contentSize;
    emit sizesChanged();
}
