#include "document/assistant/completionWidget.h"

#include <QApplication>
#include <QJsonArray>
#include <QMouseEvent>
#include <QQmlComponent>
#include <QQuickItem>
#include <QtMath>

#include "globals.h"
#include "core/globalManager.h"
#include "document/module/previewWidget.h"
#include "port/portModule.h"
#include "types/lspTypes.h"
#include "util/uniCast.h"

// public
CompletionWidget::CompletionWidget(QObject *parent)
    : QObject(parent) {
}

CompletionWidget::~CompletionWidget() {
    delete m_popup;
}

void CompletionWidget::frontendInit() {
    QQmlComponent component(g_globalManager->engineGet(), QUrl("qrc:/qml/document/assistant/completionWidget.qml"));
    m_popup = component.createWithInitialProperties({{"completionWidget", QVariant::fromValue(this)}});
    if (m_popup) m_popup->setParent(this);
    else
        qWarning().noquote() << component.errorString();

    m_preview = new PreviewWidget(qobject_cast<QWidget *>(parent()));
    m_preview->frontendInit();
    connect(m_preview, &PreviewWidget::hideRequested, this, &CompletionWidget::completionHide);
    qApp->installEventFilter(this);
}

void CompletionWidget::fontSet(const QString &family, const qreal pointSize) {
    m_font.setFamily(family);
    m_font.setPointSizeF(pointSize);
    emit fontChanged();
    sizesRefresh();
    if (!m_model.isEmpty()) emit modelChanged();
}

void CompletionWidget::completionShow(const QUrl &documentUrl, const QPoint &position, const Utf16IndexRange &range,
                                      const QString &prefix, const QJsonArray &items) {
    previewHide();
    m_documentUrl = documentUrl;
    m_range = range;
    QVariantList model{};
    int completionMode = Full;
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
    QMetaObject::invokeMethod(m_popup, "popupShow", QPointF(position));
}

void CompletionWidget::completionHide() {
    if (!m_model.isEmpty()) {
        previewHide();
        m_model.clear();
        sizesRefresh();
        emit modelChanged();
    }
    if (m_visible) QMetaObject::invokeMethod(m_popup, "close");
}

void CompletionWidget::previewHide() {
    ++m_resolveId;
    m_preview->hide();
}

void CompletionWidget::completionResolveRequest(const int index, const QPointF &position) {
    if (index < 0 || index >= m_model.size()) return;
    const auto &candidate = get<QVariantHash>(m_model.at(index));
    const auto item = candidate.value("item").toJsonObject();
    if (item.isEmpty()) return;
    if (candidate.contains("resolved")) return completionResolveResponse(candidate.value("resolved").toJsonObject(), position);
    completionResolveResponse(item, position);
    if (item.contains("documentation") && item.contains("additionalTextEdits")) return;

    const auto id = m_resolveId;
    auto future = emit requestCompletionResolve(m_documentUrl, item);
    if (!future.isValid()) return;
    future.then(this, [this, id, index, position](const QJsonObject &response) {
        if (!m_visible || id != m_resolveId || !response["result"].isObject()) return;
        const auto result = response["result"].toObject();
        get<QVariantHash>(m_model[index]).insert("resolved", result);
        completionResolveResponse(result, position);
    });
}

void CompletionWidget::completionResolveResponse(const QJsonObject &result, const QPointF &position) const {
    if (m_preview->isMenuActive()) return;
    const auto detail = result["detail"].toString();
    const auto documentation = result["documentation"];
    const auto text = documentation.toString(documentation["value"].toString());
    QString content;
    if (!detail.isEmpty())
        content += QStringLiteral("<pre><code>%1</code></pre>").arg(detail.toHtmlEscaped());
    if (!text.isEmpty()) {
        if (documentation["kind"].toString() == "markdown")
            content += uni_cast<QHtmlFragment>(text);
        else
            content += QStringLiteral("<p>%1</p>").arg(text.toHtmlEscaped().replace('\n', "<br>"));
    }
    if (content.isEmpty()) return;
    m_preview->move(position.toPoint());
    m_preview->contentSet(QStringLiteral("<section class=\"hover\">%1</section>").arg(content));
    m_preview->show();
}

void CompletionWidget::textReplace(const int index) {
    if (index < 0 || index >= m_model.size()) return;
    const auto item = m_model[index].toHash();
    auto text = item["text"].toString();
    const auto range = item["range"].toJsonObject();
    if (item["snippet"].toBool()) {
        emit hideSignature();
    } else {
        if (item["kind"].toInt() == LspCompletionKind::EnumMember) {
            if (text == "\"__PLACEHOLDER__GETPOSITION__\"") {
                emit showPosition(m_documentUrl, m_range.start);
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
    const Utf16IndexRange editRange{
        {start["line"].toInt(m_range.start.line), start["character"].toInt(m_range.start.character)},
        {end["line"].toInt(m_range.end.line), end["character"].toInt(m_range.end.character)}
    };
    const Utf16TextEdit snippetEdit{editRange, text};
    const auto original = item["item"].toJsonObject();
    if (original.isEmpty() || original["additionalTextEdits"].isArray())
        return snippetInsert(snippetEdit, original["additionalTextEdits"].toArray());
    if (item.contains("resolved"))
        return snippetInsert(snippetEdit, item["resolved"].toJsonObject()["additionalTextEdits"].toArray());

    // Accepting a candidate must not wait for the preview debounce.
    const auto id = ++m_resolveId;
    auto future = emit requestCompletionResolve(m_documentUrl, original);
    if (!future.isValid()) return snippetInsert(snippetEdit, {});
    future.then(this, [this, id, snippetEdit](const QJsonObject &response) {
        if (id != m_resolveId) return;
        snippetInsert(snippetEdit, response["result"]["additionalTextEdits"].toArray());
    }).onCanceled(this, [this, id, snippetEdit] {
        if (id == m_resolveId) snippetInsert(snippetEdit, {});
    });
}

bool CompletionWidget::eventFilter(QObject *watched, QEvent *event) {
    if (g_terminating || !m_visible || event->type() != QEvent::MouseButtonPress || m_preview->isMenuActive())
        return QObject::eventFilter(watched, event);

    const auto position = static_cast<QMouseEvent *>(event)->globalPosition();
    if (m_preview->isVisible() && m_preview->frameGeometry().contains(position.toPoint())) return false;
    const auto *content = m_popup->property("contentItem").value<QQuickItem *>();
    const auto *popup = content ? content->parentItem() : nullptr;
    if (!popup || !popup->contains(popup->mapFromGlobal(position))) completionHide();
    return QObject::eventFilter(watched, event);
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

void CompletionWidget::snippetInsert(const Utf16TextEdit &snippetEdit, const QJsonArray &additionalEdits) {
    QList<Utf16TextEdit> edits;
    edits.reserve(additionalEdits.size());
    for (const auto &value: additionalEdits) {
        const auto edit = value.toObject();
        const auto start = edit["range"]["start"];
        const auto end = edit["range"]["end"];
        const Utf16IndexRange range{
            {start["line"].toInt(-1), start["character"].toInt(-1)},
            {end["line"].toInt(-1), end["character"].toInt(-1)}
        };
        if (!edit["newText"].isString() || range.start.line < 0 || range.start.character < 0 ||
            range.end.character < 0 || range.end < range.start) {
            edits.clear();
            break;
        }
        edits.append({range, edit["newText"].toString()});
    }
    emit insertSnippet(m_documentUrl, snippetEdit, edits);
    completionHide();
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
