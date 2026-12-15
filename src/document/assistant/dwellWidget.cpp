#include "document/assistant/dwellWidget.h"

#include <QFile>
#include <QJsonArray>
#include <QLayout>
#include <QMouseEvent>
#include <QQmlContext>
#include <QQuickItem>
#include <QSizeGrip>
#include <array>

#include "globals.h"
#include "core/globalManager.h"
#include "document/documentModule.h"
#include "document/module/webviewWidget.h"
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

    m_preview = new WebviewWidget(qobject_cast<QWidget *>(parent()));
    m_preview->setWindowFlags(Qt::Tool | Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus);
    m_preview->setAttribute(Qt::WA_ShowWithoutActivating);
    m_preview->setFocusPolicy(Qt::NoFocus);
    m_preview->setObjectName("dwellPreview");
    m_preview->setAttribute(Qt::WA_StyledBackground);
    const auto general = g_globalManager->themeGet()["general"].toObject();
    m_preview->setStyleSheet(QString("#dwellPreview { background-color: %1; border: 1px solid %2; border-radius: 4px; }")
        .arg(general["back"].toString(), general["stroke"].toString()));
    auto *layout = m_preview->layout();
    layout->setContentsMargins(1, 1, 1, 1);
    layout->setSpacing(0);
    auto *sizeGrip = new QSizeGrip(m_preview);
    sizeGrip->setFixedSize(sizeGrip->sizeHint());
    layout->addWidget(sizeGrip);
    layout->setAlignment(sizeGrip, Qt::AlignRight);
    m_preview->resize(500, 200);
    connect(m_preview, &WebviewWidget::controllerCreated, this, &DwellWidget::templateLoad);
    connect(m_preview, &WebviewWidget::navigationCompleted, this, [this](const bool success) {
        if (success && m_preview->isVisible()) previewUpdate();
    });
    auto *linkMenu = g_globalManager->engineGet()->rootContext()->contextProperty("mainLinkMenu").value<QObject *>();
    auto *actionMenu = root ? root->property("actionMenu").value<QObject *>() : nullptr;
    auto *spellingMenu = root ? root->property("spellingMenu").value<QObject *>() : nullptr;
    connect(m_preview, &WebviewWidget::webMessageReceived, this, [this, sizeGrip, linkMenu, actionMenu, spellingMenu](const QJsonObject &message) {
        if (!m_preview->isVisible()) return;
        if (message.contains("height")) {
            const int height = message["height"].toInt();
            if (height <= 0) return;
            const auto margins = m_preview->layout()->contentsMargins();
            m_preview->resize(m_preview->width(), height + margins.top() + margins.bottom() + sizeGrip->height());
            return;
        }
        const auto href = message["url"].toString();
        if (href.isEmpty() || m_hold) return;
        const auto url = href.startsWith("file:") ? uni_cast<QUrl>(LUrl(href)) : QUrl(href);
        const auto scheme = url.scheme();
        QObject *menu;
        if (scheme == "request.spell.suggestion" || scheme == "request.code.action") {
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
                menu = spellingMenu;
                menu->setProperty("word", word);
            } else {
                menu = actionMenu;
                documentModule->codeActionRequest(m_documentUrl, startLine, startCharacter, endLine, endCharacter);
            }
        } else {
            menu = linkMenu;
            menu->setProperty("url", url);
        }
        const auto *meta = menu->metaObject();
        const auto closed = meta->method(meta->indexOfSignal("closed()"));
        m_hold = QMetaObject::connect(menu, closed, this, [this] {
            if (m_preview->frameGeometry().contains(QCursor::pos())) disconnect(m_hold);
            else dwellHide();
        });
        const auto position = menu == linkMenu ? QCursor::pos() : m_preview->mapToGlobal(QPoint(m_preview->width(), 0));
        const auto *parentItem = menu->property("parent").value<QQuickItem *>();
        QMetaObject::invokeMethod(menu, "popup", parentItem->mapFromGlobal(position));
    });
    qApp->installEventFilter(this);
}

void DwellWidget::diagnosticShow(const QVariantHash &diagnosticSession, const QString &message) {
    if (m_hold) return;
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
    if (m_hold || m_documentUrl.isEmpty() || hoverSession["documentUrl"].toUrl() != m_documentUrl || QCursor::pos() != m_hoverPosition) return;
    m_hoverHtml = uni_cast<QHtmlFragment>(message);
    previewUpdate();
}

void DwellWidget::dwellHide() {
    disconnect(m_hold);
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
    if (g_terminating || m_hold) return QObject::eventFilter(watched, event);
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
    m_preview->postWebMessageAsString(content);
    m_preview->show();
}

void DwellWidget::templateLoad() const {
    QFile file(":/html/dwell.html");
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "Cannot open dwell template:" << file.errorString();
        return;
    }
    QString html = QString::fromUtf8(file.readAll());
    const auto theme = g_globalManager->themeGet();
    const auto colors = theme["general"].toObject();
    const bool light = theme["mode"].toInt() == Theme::Light;
    html.replace("@fore", colors["fore"].toString());
    html.replace("@back", colors["back"].toString());
    html.replace("@link", colors["brandLink"].toString());
    html.replace("@hover", colors["backHover"].toString());
    html.replace("@stroke", colors["stroke"].toString());
    html.replace("@highlightTheme", light ? "highlight-light.min.css" : "highlight-dark.min.css");
    m_preview->navigateToString(html);
}
