#include "document/assistant/completionWidget.h"

#include <QJsonArray>
#include <QQmlComponent>
#include <QtMath>

#include "globals.h"
#include "core/globalManager.h"
#include "port/portModule.h"
#include "types/lspTypes.h"

// public
CompletionWidget::CompletionWidget(QObject *parent)
    : QObject(parent) {
}

CompletionWidget::~CompletionWidget() {
    delete m_popup;
}

void CompletionWidget::propertySet() {
    QQmlComponent component(g_globalManager->engineGet(), QUrl("qrc:/qml/document/assistant/completionWidget.qml"));
    m_popup = component.createWithInitialProperties({{"completionWidget", QVariant::fromValue(this)}});
    if (m_popup) m_popup->setParent(this);
    else
        qWarning().noquote() << component.errorString();
}

void CompletionWidget::fontSet(const QString &family, const qreal pointSize) {
    m_font.setFamily(family);
    m_font.setPointSizeF(pointSize);
    emit fontChanged();
    sizesRefresh();
    if (!m_model.isEmpty()) emit modelChanged();
}

void CompletionWidget::completionShow(const QVariantHash &completionSession, const QJsonArray &items) {
    m_completionSession = completionSession;
    QVariantList model{};
    int completionMode = Full;
    const auto prefix = completionSession["prefix"].toString();
    // _ENV check
    for (const auto &value: items) {
        const auto item = value.toObject();
        const auto label = item["label"].toString();
        const auto insertText = item["insertText"].toString(label);
        if (insertText == "_ENV" && item["insertTextFormat"].toInt() != LspInsertTextFormat::Snippet) {
            completionMode = Simple;
            break;
        }
    }
    for (const auto &value: items) {
        const auto item = value.toObject();
        if (completionMode == Simple && item["kind"].toInt() != LspCompletionKind::EnumMember) continue;
        // placeholder check
        const auto insertText = item["insertText"].toString(item["label"].toString());
        if (insertText == "\"__PLACEHOLDER__PASSWORD__\"") continue;
        if (insertText == "\"__PLACEHOLDER__PORTNAME__\"") {
            const auto &ports = g_globalManager->portModuleGet()->portsGet();
            for (const auto &port: ports) {
                const auto name = port.toHash().value("name").toString();
                candidateAppend(model, QJsonObject{{"label", name}, {"insertText", "\"" + name + "\""}, {"kind", static_cast<int>(LspCompletionKind::EnumMember)}}, prefix, false);
            }
            continue;
        }
        candidateAppend(model, item, prefix);
    }
    if (model.isEmpty()) {
        completionHide();
        return;
    }
    m_model = model;
    sizesRefresh();
    emit modelChanged();
    emit showCompletion(completionSession["position"].toPoint());
}

void CompletionWidget::completionHide() {
    if (!m_model.isEmpty()) {
        m_model.clear();
        sizesRefresh();
        emit modelChanged();
    }
    if (m_visible) emit hideCompletion();
}

void CompletionWidget::completionResolveRequest(const int index) {
    if (index < 0 || index >= m_model.size()) return;
    const auto id = ++m_resolveId;
    const auto item = m_model[index].toHash()["item"].toJsonObject();
    if (item.isEmpty()) return;
    if (item.contains("documentation")) {
        completionResolveResponse(item);
        return;
    }

    const auto documentUrl = m_completionSession["documentUrl"].toUrl();
    auto future = emit requestCompletionResolve(documentUrl, item);
    future.then(this, [this, id](const QJsonObject &response) {
        if (!m_visible || id != m_resolveId || response.contains("error")) return;
        completionResolveResponse(response["result"].toObject());
    });
}

void CompletionWidget::completionResolveResponse(const QJsonObject &result) const {
    qDebug() << result["detail"];
    qDebug() << result["documentation"];
}

void CompletionWidget::textReplace(const int index) {
    if (index < 0 || index >= m_model.size()) return;
    const auto item = m_model[index].toHash();
    const auto documentUrl = m_completionSession["documentUrl"].toUrl();
    auto text = item["text"].toString();
    const auto range = item["range"].toJsonObject();
    if (item["snippet"].toBool()) {
        emit hideSignature();
    } else {
        if (item["kind"].toInt() == LspCompletionKind::EnumMember) {
            if (text == "\"__PLACEHOLDER__GETPOSITION__\"") {
                emit showPosition(QVariantMap{
                    {"documentUrl", documentUrl},
                    {"line", m_completionSession["startLine"].toInt()},
                    {"character", m_completionSession["startCharacter"].toInt()}
                });
                completionHide();
                return;
            }
            // Escape Lua string literals only when the server supplied no edit.
            if (range.isEmpty()) text.replace("\\", "\\\\");
        }
        // Escape special characters for the snippet parser.
        text.replace("\\", "\\\\").replace("$", "\\$");
    }
    const auto start = range["start"].toObject();
    const auto end = range["end"].toObject();
    emit insertSnippet(documentUrl, text,
                       start["line"].toInt(m_completionSession["startLine"].toInt()),
                       start["character"].toInt(m_completionSession["startCharacter"].toInt()),
                       end["line"].toInt(m_completionSession["endLine"].toInt()),
                       end["character"].toInt(m_completionSession["endCharacter"].toInt()));
    completionHide();
}

// private
void CompletionWidget::candidateAppend(QVariantList &model, const QJsonObject &item, const QString &prefix, const bool resolve) {
    const auto label = item["label"].toString();
    if (!item["filterText"].toString(label).startsWith(prefix, Qt::CaseInsensitive)) return;
    const bool snippet = item["insertTextFormat"].toInt() == LspInsertTextFormat::Snippet;
    const auto edit = item["textEdit"].toObject();
    const auto range = edit["range"].toObject(edit["replace"].toObject());
    const auto insertText = edit["newText"].toString(item["insertText"].toString(label));
    const auto color = g_globalManager->themeGet()["general"].toObject()["foreDisabled"].toString();
    const auto matched = label.startsWith(prefix, Qt::CaseInsensitive) ? prefix.size() : 0;
    model.append(QVariantHash{
        {"item", resolve ? item : QJsonObject{}},
        {"text", insertText},
        {"snippet", snippet},
        {"range", range},
        {"displayText", QString("<span style='color: %1;'>%2</span>%3").arg(color, label.left(matched).toHtmlEscaped(), label.mid(matched).toHtmlEscaped())},
        {"kind", item["kind"].toInt()},
        {"label", label}
    });
}

void CompletionWidget::sizesRefresh() {
    const QFontMetricsF metrics(m_font);
    const qreal rowHeight = qMax<qreal>(28, qCeil(metrics.height()) + 4);
    qreal width = 0;
    for (const auto &value: m_model) {
        const auto &item = get<QVariantHash>(value);
        width = qMax(width, metrics.horizontalAdvance(item.value("label").toString()));
    }
    const QSizeF contentSize(qCeil(width), m_model.size() * rowHeight);
    if (m_rowHeight == rowHeight && m_contentSize == contentSize) return;
    m_rowHeight = rowHeight;
    m_contentSize = contentSize;
    emit sizesChanged();
}
