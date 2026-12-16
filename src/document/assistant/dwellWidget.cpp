#include "document/assistant/dwellWidget.h"

#include <QJsonArray>
#include <QMouseEvent>
#include <QQmlComponent>
#include <array>

#include "globals.h"
#include "core/globalManager.h"
#include "document/documentModule.h"
#include "document/module/previewWidget.h"
#include "util/uniCast.h"

// public
DwellWidget::DwellWidget(QObject *parent)
    : QObject(parent) {
}

void DwellWidget::propertySet() {
    QQmlComponent component(g_globalManager->engineGet(), QUrl("qrc:/qml/document/assistant/dwellWidget.qml"));
    auto *root = component.createWithInitialProperties({{"dwellWidget", QVariant::fromValue(this)}});
    if (root) root->setParent(this);
    else
        qWarning().noquote() << component.errorString();

    m_actionMenu = root ? root->property("actionMenu").value<QObject *>() : nullptr;
    m_spellingMenu = root ? root->property("spellingMenu").value<QObject *>() : nullptr;
    m_preview = new PreviewWidget(qobject_cast<QWidget *>(parent()));
    m_preview->propertySet();
    connect(m_preview, &PreviewWidget::linkActivated, this, &DwellWidget::linkActivate);
    connect(m_preview, &PreviewWidget::hideRequested, this, &DwellWidget::dwellHide);
    qApp->installEventFilter(this);
}

void DwellWidget::diagnosticShow(const QVariantHash &diagnosticSession, const QString &message) {
    if (m_preview->isMenuActive()) return;
    const auto position = diagnosticSession["position"].toPoint();
    if (m_preview->isVisible() && m_preview->frameGeometry().contains(position)) return;
    const auto url = diagnosticSession["documentUrl"].toUrl();
    if (url != m_documentUrl || position != m_hoverPosition) dwellHide();
    m_documentUrl = url;
    m_hoverPosition = position;
    m_diagnosticHtml = message;
    previewUpdate();
}

void DwellWidget::hoverShow(const QVariantHash &hoverSession, const QString &message) {
    if (m_preview->isMenuActive() || m_documentUrl.isEmpty() || hoverSession["documentUrl"].toUrl() != m_documentUrl || QCursor::pos() != m_hoverPosition) return;
    m_hoverHtml = uni_cast<QHtmlFragment>(message);
    previewUpdate();
}

void DwellWidget::dwellHide() {
    m_preview->hide();
    m_documentUrl.clear();
    m_diagnosticHtml.clear();
    m_hoverHtml.clear();
}

bool DwellWidget::codeActionEnabled(const QJsonObject &action) const {
    const auto edit = action["edit"].toObject();
    if (action.contains("disabled") || action.contains("command") || edit.contains("documentChanges")) return false;
    const auto changes = edit["changes"].toObject();
    return changes.size() == 1 && changes.begin().value().toArray().size() == 1
        && uni_cast<QUrl>(LUrl(changes.begin().key())) == m_documentUrl;
}

void DwellWidget::codeActionAccept(const QJsonObject &action) {
    const auto changes = action["edit"].toObject()["changes"].toObject();
    const auto change = changes.begin();
    const auto edit = change.value().toArray().first().toObject();
    const auto range = edit["range"].toObject();
    const auto start = range["start"].toObject();
    const auto end = range["end"].toObject();
    emit setText(uni_cast<QUrl>(LUrl(change.key())), edit["newText"].toString(),
                 start["line"].toInt(), start["character"].toInt(), end["line"].toInt(), end["character"].toInt());
}

void DwellWidget::suggestionAccept(const QString &text) {
    const auto &[start, end] = m_target.range;
    emit setText(m_target.documentUrl, text, start.line, start.character, end.line, end.character);
}

bool DwellWidget::eventFilter(QObject *watched, QEvent *event) {
    if (g_terminating || m_preview->isMenuActive()) return QObject::eventFilter(watched, event);
    if (event->type() == QEvent::MouseButtonPress) {
        const auto position = static_cast<QMouseEvent *>(event)->globalPosition().toPoint();
        if (!m_preview->isVisible() || !m_preview->frameGeometry().contains(position)) dwellHide();
    } else if (event->type() == QEvent::KeyPress && static_cast<QKeyEvent *>(event)->key() == Qt::Key_Escape) {
        dwellHide();
    }
    return QObject::eventFilter(watched, event);
}

// private
void DwellWidget::previewUpdate() const {
    QString content;
    if (!m_diagnosticHtml.isEmpty())
        content += QStringLiteral("<section class=\"diagnostic\">%1</section>").arg(m_diagnosticHtml);
    if (!m_hoverHtml.isEmpty())
        content += QStringLiteral("<section class=\"hover\">%1</section>").arg(m_hoverHtml);
    if (content.isEmpty()) {
        m_preview->hide();
        return;
    }
    m_preview->move(m_hoverPosition + QPoint(10, 12));
    m_preview->contentSet(content);
    m_preview->show();
}

void DwellWidget::linkActivate(const QUrl &url) {
    const auto scheme = url.scheme();
    if (scheme != "request.spell.suggestion" && scheme != "request.code.action") return;
    auto *menu = scheme == "request.spell.suggestion" ? m_spellingMenu : m_actionMenu;
    if (!menu) return;

    const auto parts = url.path().split('/');
    if (m_documentUrl.isEmpty() || parts.size() != 5 || !parts.first().isEmpty()) return;
    std::array<int, 4> range;
    for (int i = 0; i < 4; ++i) {
        bool ok;
        range[i] = parts[i + 1].toInt(&ok);
        if (!ok || range[i] < 0) return;
    }
    const auto [startLine, startCharacter, endLine, endCharacter] = range;
    if (endLine < startLine || (endLine == startLine && endCharacter < startCharacter)) return;
    auto *documentModule = g_globalManager->documentModuleGet();
    if (scheme == "request.spell.suggestion") {
        const auto word = documentModule->textGet(m_documentUrl, startLine, startCharacter, endLine, endCharacter);
        m_target = {m_documentUrl, {{startLine, startCharacter}, {endLine, endCharacter}}};
        menu->setProperty("word", word);
    } else {
        documentModule->codeActionRequest(m_documentUrl, startLine, startCharacter, endLine, endCharacter);
    }
    m_preview->menuPopup(menu, m_preview->mapToGlobal(QPoint(m_preview->width(), 0)));
}
