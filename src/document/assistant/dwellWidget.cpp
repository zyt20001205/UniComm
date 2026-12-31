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
    m_hideTimer.setSingleShot(true);
    m_hideTimer.setInterval(200);
    connect(&m_hideTimer, &QTimer::timeout, this, [this] {
        if (m_preview->isMenuActive()) return;
        if (m_preview->frameGeometry().contains(QCursor::pos())) return;
        _hide();
    });
}

void DwellWidget::frontendInit() {
    QQmlComponent component(g_globalManager->engineGet(), QUrl("qrc:/qml/document/assistant/dwellWidget.qml"));
    auto *root = component.createWithInitialProperties({{"dwellWidget", QVariant::fromValue(this)}});
    if (root) root->setParent(this);
    else
        qWarning().noquote() << component.errorString();

    m_actionMenu = root ? root->property("actionMenu").value<QObject *>() : nullptr;
    m_spellingMenu = root ? root->property("spellingMenu").value<QObject *>() : nullptr;
    m_preview = new PreviewWidget(qobject_cast<QWidget *>(parent()));
    m_preview->frontendInit();
    connect(m_preview, &PreviewWidget::handleLink, this, &DwellWidget::linkHandle);
    connect(m_preview, &PreviewWidget::hideRequested, this, &DwellWidget::_hide);
    qApp->installEventFilter(this);
}

void DwellWidget::diagnosticSet(const QUrl &documentUrl, const QPoint &position, const QString &message) {
    if (m_preview->isMenuActive()) return;
    if (documentUrl != m_documentUrl || position != m_position) _hide();
    m_documentUrl = documentUrl;
    m_position = position;
    m_diagnosticHtml = message;
    previewUpdate();
}

void DwellWidget::hoverSet(const QUrl &documentUrl, const QJsonValue &contents) {
    if (m_preview->isMenuActive() || m_hideTimer.isActive() || documentUrl != m_documentUrl) return;
    const auto text = contents.toString(contents["value"].toString());
    if (contents["kind"].toString() == "plaintext")
        m_hoverHtml = text.toHtmlEscaped().replace('\n', "<br>");
    else
        m_hoverHtml = uni_cast<QHtmlFragment>(text);
    previewUpdate();
}

void DwellWidget::hide(const QUrl &documentUrl) {
    if (documentUrl == m_documentUrl && !m_preview->underMouse()) m_hideTimer.start();
}

bool DwellWidget::codeActionEnabled(const QJsonObject &action) const {
    const auto edit = action["edit"].toObject();
    if (action.contains("disabled") || action.contains("command") || edit.contains("documentChanges")) return false;
    const auto changes = edit["changes"].toObject();
    return changes.size() == 1 && changes.begin().value().toArray().size() == 1
        && uni_cast<QUrl>(LspUri(changes.begin().key())) == m_documentUrl;
}

void DwellWidget::codeActionAccept(const QJsonObject &action) {
    const auto changes = action["edit"].toObject()["changes"].toObject();
    const auto change = changes.begin();
    const auto edit = change.value().toArray().first().toObject();
    const auto start = edit["range"]["start"];
    const auto end = edit["range"]["end"];
    const Utf16IndexRange range{
        {start["line"].toInt(), start["character"].toInt()},
        {end["line"].toInt(), end["character"].toInt()}
    };
    emit setText(uni_cast<QUrl>(LspUri(change.key())), {range, edit["newText"].toString()});
}

void DwellWidget::suggestionAccept(const QString &text) {
    emit setText(m_target.documentUrl, {m_target.range, text});
}

bool DwellWidget::eventFilter(QObject *watched, QEvent *event) {
    if (g_terminating || m_preview->isMenuActive()) return QObject::eventFilter(watched, event);
    if (watched == m_preview && m_preview->isVisible()) {
        if (event->type() == QEvent::Enter) m_hideTimer.stop();
        else if (event->type() == QEvent::Leave) m_hideTimer.start();
    }
    if (event->type() == QEvent::MouseButtonPress) {
        const auto position = static_cast<QMouseEvent *>(event)->globalPosition().toPoint();
        if (!m_preview->isVisible() || !m_preview->frameGeometry().contains(position)) _hide();
    } else if (event->type() == QEvent::KeyPress && static_cast<QKeyEvent *>(event)->key() == Qt::Key_Escape) {
        _hide();
    }
    return QObject::eventFilter(watched, event);
}

// private
void DwellWidget::_hide() {
    m_hideTimer.stop();
    m_preview->hide();
    m_documentUrl.clear();
    m_diagnosticHtml.clear();
    m_hoverHtml.clear();
}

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
    m_preview->move(m_position + QPoint(10, 12));
    m_preview->contentSet(content);
    m_preview->show();
}

void DwellWidget::linkHandle(const QUrl &url) {
    const auto host = url.host();
    if (host != "spell.suggestion" && host != "code.action") return;
    auto *menu = host == "spell.suggestion" ? m_spellingMenu : m_actionMenu;
    if (!menu) return;

    const auto parts = url.path().split('/');
    if (m_documentUrl.isEmpty() || parts.size() != 5 || !parts.first().isEmpty()) return;
    std::array<int, 4> coordinates;
    for (int i = 0; i < 4; ++i) {
        bool ok;
        coordinates[i] = parts[i + 1].toInt(&ok);
        if (!ok || coordinates[i] < 0) return;
    }
    const auto [startLine, startCharacter, endLine, endCharacter] = coordinates;
    const Utf16IndexRange range{{startLine, startCharacter}, {endLine, endCharacter}};
    if (range.end < range.start) return;
    auto *documentModule = g_globalManager->documentModuleGet();
    if (host == "spell.suggestion") {
        const auto word = documentModule->textGet(m_documentUrl, range);
        m_target = {m_documentUrl, range};
        menu->setProperty("word", word);
    } else {
        documentModule->codeActionRequest(m_documentUrl, range);
    }
    m_preview->menuPopup(menu, m_preview->mapToGlobal(QPoint(m_preview->width(), 0)));
}
