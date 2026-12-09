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
        auto item = value.toObject();
        const auto label = item["label"].toString();
        const auto insertText = item["insertText"].toString(label);
        if (insertText == "_ENV" && item["insertTextFormat"].toInt() != 2) {
            completionMode = Simple;
            break;
        }
    }
    for (const auto &value: items) {
        auto item = value.toObject();
        // TODO: enable snippet completions once placeholder editing and Tab navigation work.
        if (item["insertTextFormat"].toInt() == 2) continue;
        const int kind = item["kind"].toInt();
        if (completionMode == Simple && kind != LspCompletionKind::EnumMember) continue;
        const auto label = item["label"].toString();
        const auto insertText = item["insertText"].toString(label);
        // placeholder check
        if (insertText == "\"__PLACEHOLDER__PASSWORD__\"") continue;
        if (insertText == "\"__PLACEHOLDER__PORTNAME__\"") {
            const auto &ports = g_globalManager->portModuleGet()->portsGet();
            for (const auto &port: ports) {
                const auto name = port.toHash().value("name").toString();
                candidateAppend(model, QJsonObject{{"label", name}, {"insertText", "\"" + name + "\""}, {"kind", static_cast<int>(LspCompletionKind::EnumMember)}}, name, prefix);
            }
            continue;
        }
        candidateAppend(model, item, insertText, prefix);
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

void CompletionWidget::textReplace(const int index) {
    if (index < 0 || index >= m_model.size()) return;
    const auto item = m_model[index].toHash();
    const int kind = item["kind"].toInt();
    QString insertText = item["text"].toString();
    if (kind == LspCompletionKind::Method || kind == LspCompletionKind::Function) {
        insertText += "()";
    } else if (kind == LspCompletionKind::Field) {
        insertText += ".";
    } else if (kind == LspCompletionKind::EnumMember) {
        if (insertText == "\"__PLACEHOLDER__GETPOSITION__\"") {
            const QVariantMap gotoSession = {
                {"documentUrl", m_completionSession["documentUrl"].toUrl()},
                {"line", m_completionSession["startLine"].toInt()},
                {"character", m_completionSession["startCharacter"].toInt()}
            };
            emit showPosition(gotoSession);
            completionHide();
            return;
        }
        insertText.replace("\\", "\\\\");
    }
    emit setText(
        m_completionSession["documentUrl"].toUrl(),
        insertText,
        m_completionSession["startLine"].toInt(),
        m_completionSession["startCharacter"].toInt(),
        m_completionSession["endLine"].toInt(),
        m_completionSession["endCharacter"].toInt());
    int cursorPosition = 0;
    if (kind == LspCompletionKind::Method || kind == LspCompletionKind::Function) {
        cursorPosition = m_completionSession["startCharacter"].toInt() + insertText.size() - 1;
    } else {
        cursorPosition = m_completionSession["startCharacter"].toInt() + insertText.size();
    }
    emit setIndex(
        m_completionSession["documentUrl"].toUrl(),
        m_completionSession["startLine"].toInt(),
        cursorPosition);
    if (kind == LspCompletionKind::Method || kind == LspCompletionKind::Function) {
        emit addChar(m_completionSession["documentUrl"].toUrl(), '(');
    } else if (kind == LspCompletionKind::Field) {
        emit addChar(m_completionSession["documentUrl"].toUrl(), '.');
    }
    completionHide();
}

// private
void CompletionWidget::candidateAppend(QVariantList &model, const QJsonObject &item, const QString &displayText, const QString &prefix) {
    const auto label = item["label"].toString();
    if (!item["filterText"].toString(label).startsWith(prefix, Qt::CaseInsensitive)) return;
    const auto insertText = item["insertText"].toString(label);
    // duplicate check
    if (!model.isEmpty()) {
        auto &last = get<QVariantHash>(model.last());
        if (last.value("text").toString() == insertText) {
            get<QStringList>(last["labels"]).append(label);
            return;
        }
    }
    const auto color = g_globalManager->themeGet()["general"].toObject()["foreDisabled"].toString();
    const auto matched = displayText.startsWith(prefix, Qt::CaseInsensitive) ? prefix.size() : 0;
    model.append(QVariantHash{
        {"text", insertText},
        {"displayText", QString("<span style='color: %1;'>%2</span>%3").arg(color, displayText.left(matched).toHtmlEscaped(), displayText.mid(matched).toHtmlEscaped())},
        {"kind", item["kind"].toInt()},
        {"labels", QStringList{label}}
    });
}

void CompletionWidget::sizesRefresh() {
    const QFontMetricsF metrics(m_font);
    const qreal rowHeight = qMax<qreal>(28, qCeil(metrics.height()) + 4);
    qreal width = 0;
    for (auto &value: m_model) {
        auto &item = get<QVariantHash>(value);
        width = qMax(width, metrics.horizontalAdvance(item.value("text").toString()));
        qreal detailWidth = 0;
        const auto labels = item.value("labels").toStringList();
        for (const auto &label: labels) detailWidth = qMax(detailWidth, metrics.horizontalAdvance(label));
        item.insert("detailWidth", qCeil(detailWidth));
    }
    const QSizeF contentSize(qCeil(width), m_model.size() * rowHeight);
    if (m_rowHeight == rowHeight && m_contentSize == contentSize) return;
    m_rowHeight = rowHeight;
    m_contentSize = contentSize;
    emit sizesChanged();
}
