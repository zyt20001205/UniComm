#include "document/assistant/dwellWidget.h"

#include <QFile>
#include <QLayout>
#include <QMouseEvent>
#include <QQmlComponent>
#include <QQmlContext>
#include <QSizeGrip>

#include "globals.h"
#include "core/globalManager.h"
#include "document/module/webviewWidget.h"
#include "util/uniCast.h"

// public
DwellWidget::DwellWidget(QObject *parent)
    : QObject(parent) {
}

void DwellWidget::propertySet() {
    QQmlComponent component(g_globalManager->engineGet(), QUrl("qrc:/qml/document/assistant/dwellWidget.qml"));
    if (auto *root = component.create()) root->setParent(this);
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
    connect(m_preview, &WebviewWidget::controllerCreated, m_preview, &WebviewWidget::navigationIntercept);
    connect(m_preview, &WebviewWidget::controllerCreated, this, &DwellWidget::templateLoad);
    auto *linkMenu = g_globalManager->engineGet()->rootContext()->contextProperty("mainLinkMenu").value<QObject *>();
    connect(m_preview, &WebviewWidget::navigationIntercepted, this, [this, linkMenu](const QUrl &url) {
        if (m_hold) return;
        const auto *meta = linkMenu->metaObject();
        const auto closed = meta->method(meta->indexOfSignal("closed()"));
        m_hold = QMetaObject::connect(linkMenu, closed, this, &DwellWidget::dwellHide);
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
        m_preview->resize(m_preview->width(), height + margins.top() + margins.bottom() + sizeGrip->height());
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
