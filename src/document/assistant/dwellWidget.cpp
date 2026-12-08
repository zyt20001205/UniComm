#include "document/assistant/dwellWidget.h"

#include <QFile>
#include <QJsonArray>
#include <QLayout>
#include <QMouseEvent>
#include <QQmlContext>
#include <QSizeGrip>

#include "globals.h"
#include "core/globalManager.h"
#include "analysis/nuspellModule.h"
#include "document/module/webviewWidget.h"
#include "util/uniCast.h"

#ifndef UNICOMM_DWELL_WEBVIEW
#define UNICOMM_DWELL_WEBVIEW 1
#endif

// public
DwellWidget::DwellWidget(QObject *parent)
    : QObject(parent) {
}

void DwellWidget::propertySet(const QVariantHash &objects) {
#if UNICOMM_DWELL_WEBVIEW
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
    connect(m_preview, &WebviewWidget::controllerCreated, m_preview, &WebviewWidget::navigationIntercept);
    connect(m_preview, &WebviewWidget::controllerCreated, this, &DwellWidget::templateLoad);
    auto *linkMenu = g_globalManager->engineGet()->rootContext()->contextProperty("mainLinkMenu").value<QObject *>();
    connect(m_preview, &WebviewWidget::navigationIntercepted, this, [this, linkMenu](const QUrl &url) {
        dwellHide();
        linkMenu->setProperty("url", url);
        QMetaObject::invokeMethod(linkMenu, "popup");
    });
    connect(m_preview, &WebviewWidget::navigationCompleted, this, [this](const bool success) {
        if (success && m_preview->isVisible()) previewUpdate();
    });
    connect(m_preview, &WebviewWidget::webMessageReceived, this, [this, sizeGrip](const QJsonObject &message) {
        const int height = message["height"].toInt();
        if (height <= 0 || !m_preview->isVisible()) return;
        const auto margins = m_preview->layout()->contentsMargins();
        m_preview->resize(m_preview->width(), qMin(height, QWIDGETSIZE_MAX) + margins.top() + margins.bottom() + sizeGrip->height());
    });
    qApp->installEventFilter(this);
#endif
    m_tooltip = qvariant_cast<QObject *>(objects["documentModuleDwellToolTip"]);
    m_tooltip->setProperty("dwellWidget", QVariant::fromValue(this));
    m_diagnosticTextArea = qvariant_cast<QObject *>(objects["documentModuleDwellDiagnosticTextArea"]);
    m_hoverTextArea = qvariant_cast<QObject *>(objects["documentModuleDwellHoverTextArea"]);
    m_codeActionMenu = qvariant_cast<QObject *>(objects["documentModuleDwellCodeActionMenu"]);
    m_suggestionMenu = qvariant_cast<QObject *>(objects["documentModuleDwellSuggestionMenu"]);
}

void DwellWidget::diagnosticShow(const QVariantHash &diagnosticSession, const QString &message) {
    if (m_preview) {
        const auto position = diagnosticSession["position"].toPoint();
        if (m_preview->isVisible() && m_preview->frameGeometry().contains(position)) return;
        const auto url = diagnosticSession["documentUrl"].toUrl();
        if (url != m_documentUrl || position != m_hoverPosition) dwellHide();
        m_documentUrl = url;
        m_hoverPosition = position;
        m_diagnosticHtml = message;
        previewUpdate();
        return;
    }
    m_documentUrl = diagnosticSession["documentUrl"].toUrl();
    m_diagnosticTextArea->setProperty("text", message);
    if (message.isEmpty()) {
        m_diagnosticTextArea->setProperty("visible", false);
    } else {
        m_diagnosticTextArea->setProperty("visible", true);
        const auto position = diagnosticSession["position"].toPoint();
        m_tooltip->setProperty("position", position);
        QMetaObject::invokeMethod(m_tooltip, "open");
    }
}

void DwellWidget::hoverShow(const QVariantHash &hoverSession, const QString &message) {
    if (m_preview) {
        if (m_documentUrl.isEmpty() || hoverSession["documentUrl"].toUrl() != m_documentUrl ||
            QCursor::pos() != m_hoverPosition || qApp->applicationState() != Qt::ApplicationActive)
            return;
        m_hoverHtml = uni_cast<QHtmlFragment>(message);
        previewUpdate();
        return;
    }
    m_hoverTextArea->setProperty("text", message);
    if (message.isEmpty()) {
        m_hoverTextArea->setProperty("visible", false);
    } else {
        m_hoverTextArea->setProperty("visible", true);
        const auto position = hoverSession["position"].toPoint();
        m_tooltip->setProperty("position", position);
        QMetaObject::invokeMethod(m_tooltip, "open");
    }
}

void DwellWidget::codeActionShow(const QUrl &documentUrl, const QJsonArray &result) const {
    if (m_preview) return;
    QVariantList codeActions{};
    for (const auto &value: result) {
        const QJsonObject action = value.toObject();
        if (action.contains("edit")) {
            codeActions.append(QVariantMap{
                {"title", action["title"]},
                {"edit", action["edit"]}
            });
        }
    }
    m_tooltip->setProperty("codeActions", codeActions);
    QMetaObject::invokeMethod(m_codeActionMenu, "open");
}

void DwellWidget::dwellHide() {
    if (m_preview) {
        m_preview->hide();
        m_documentUrl.clear();
        m_diagnosticHtml.clear();
        m_hoverHtml.clear();
        return;
    }
    QMetaObject::invokeMethod(m_tooltip, "close");
    m_diagnosticTextArea->setProperty("text", "");
    m_hoverTextArea->setProperty("text", "");
}

void DwellWidget::linkClick(const QUrl &customUrl) {
    // qDebug() << customUrl;
    const QString scheme = customUrl.scheme();
    if (scheme == "request.code.action") {
        const QStringList arguments = customUrl.path().split('/');
        m_diagnosticStartLine = arguments[1].toInt();
        m_diagnosticStartCharacter = arguments[2].toInt();
        m_diagnosticEndLine = arguments[3].toInt();
        m_diagnosticEndCharacter = arguments[4].toInt();
        emit requestCodeAction(m_documentUrl, m_diagnosticStartLine, m_diagnosticStartCharacter, m_diagnosticEndLine, m_diagnosticEndCharacter);
    } else if (scheme == "request.spell.suggestion") {
        const QString host = customUrl.host();
        const QStringList arguments = customUrl.path().split('/');
        m_typoStartLine = arguments[1].toInt();
        m_typoStartCharacter = arguments[2].toInt();
        m_typoEndLine = arguments[3].toInt();
        m_typoEndCharacter = arguments[4].toInt();
        const QStringList suggestions = g_globalManager->nuspellModuleGet()->spellSuggestRequest(host);
        m_tooltip->setProperty("suggestions", suggestions);
        QMetaObject::invokeMethod(m_suggestionMenu, "open");
    }
}

void DwellWidget::suggestionAccept(const QString &text) {
    emit textSet(m_documentUrl, text, m_typoStartLine, m_typoStartCharacter, m_typoEndLine, m_typoEndCharacter);
}

void DwellWidget::codeActionAccept(const QJsonObject &codeAction) {
    const auto changes = codeAction["changes"].toObject();
    for (auto it = changes.begin(); it != changes.end(); ++it) {
        const LUrl uri = it.key();
        const auto documentUrl = uni_cast<QUrl>(uri);
        const QJsonArray changeArray = it.value().toArray();
        for (const auto &value: changeArray) {
            const auto change = value.toObject();
            const auto newText = change["newText"].toString();
            const QJsonObject range = change["range"].toObject();
            const QJsonObject start = range["start"].toObject();
            const QJsonObject end = range["end"].toObject();
            const int startLine = start["line"].toInt();
            const int startCharacter = start["character"].toInt();
            const int endLine = end["line"].toInt();
            const int endCharacter = end["character"].toInt();
            emit textSet(documentUrl, newText, startLine, startCharacter, endLine, endCharacter);
        }
    }
}

bool DwellWidget::eventFilter(QObject *watched, QEvent *event) {
    if (g_terminating) return QObject::eventFilter(watched, event);
    if (event->type() == QEvent::MouseButtonPress) {
        const auto position = static_cast<QMouseEvent *>(event)->globalPosition().toPoint();
        if (!m_preview->isVisible() || !m_preview->frameGeometry().contains(position)) dwellHide();
    } else if ((event->type() == QEvent::KeyPress && static_cast<QKeyEvent *>(event)->key() == Qt::Key_Escape) ||
               (event->type() == QEvent::ApplicationStateChange && qApp->applicationState() != Qt::ApplicationActive)) {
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
