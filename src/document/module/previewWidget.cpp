#include "document/module/previewWidget.h"

#include <QFile>
#include <QQmlContext>
#include <QQmlProperty>
#include <QQuickItem>
#include <QSizeGrip>
#include <QVBoxLayout>

#include "globals.h"
#include "core/globalManager.h"
#include "document/module/webviewWidget.h"
#include "util/uniCast.h"

// public
PreviewWidget::PreviewWidget(QWidget *parent)
    : QWidget(parent, Qt::Tool | Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus | Qt::WindowStaysOnTopHint),
      m_webview(new WebviewWidget(this)) {
    setAttribute(Qt::WA_ShowWithoutActivating);
    setFocusPolicy(Qt::NoFocus);
    m_webview->setFocusPolicy(Qt::NoFocus);
    setObjectName("previewWidget");
    setAttribute(Qt::WA_StyledBackground);
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(1, 1, 1, 1);
    layout->setSpacing(0);
    layout->addWidget(m_webview);
    auto *sizeGrip = new QSizeGrip(this);
    sizeGrip->setFixedSize(sizeGrip->sizeHint());
    layout->addWidget(sizeGrip, 0, Qt::AlignRight);
    resize(500, 200);

    connect(m_webview, &WebviewWidget::controllerCreated, this, &PreviewWidget::templateLoad);
    connect(m_webview, &WebviewWidget::navigationCompleted, this, [this](const bool success) {
        if (success && isVisible()) m_webview->postWebMessageAsString(m_content);
    });
    connect(m_webview, &WebviewWidget::webMessageReceived, this, [this, sizeGrip, layout](const QJsonObject &message) {
        if (!isVisible()) return;
        if (message.contains("height")) {
            const int height = message["height"].toInt();
            if (height <= 0) return;
            const auto margins = layout->contentsMargins();
            resize(width(), height + margins.top() + margins.bottom() + sizeGrip->height());
            return;
        }
        const auto href = message["url"].toString();
        if (href.isEmpty() || m_hold) return;
        const auto url = href.startsWith("file:") ? uni_cast<QUrl>(LUrl(href)) : QUrl(href);
        if (url.scheme().startsWith("request.")) {
            emit linkActivated(url);
            return;
        }
        auto *menu = g_globalManager->engineGet()->rootContext()->contextProperty("mainLinkMenu").value<QObject *>();
        if (!menu) return;
        menu->setProperty("url", url);
        menuPopup(menu, QCursor::pos());
    });
}

void PreviewWidget::propertySet() {
    auto *tooltip = g_globalManager->engineGet()->rootContext()->contextProperty("mainTooltip").value<QObject *>();
    const bool light = g_globalManager->themeGet()["mode"].toInt() == Theme::Light;
    m_background = QQmlProperty::read(tooltip, "palette.toolTipBase").value<QColor>().name();
    auto border = QQmlProperty::read(tooltip, light ? "palette.midlight" : "palette.shadow").value<QColor>();
    if (!light) border.setAlphaF(0.2f);
    setStyleSheet(QString("#previewWidget { background-color: %1; border: 1px solid %2; border-radius: 4px; }")
        .arg(m_background, border.name(QColor::HexArgb)));
}

void PreviewWidget::contentSet(const QString &html) {
    m_content = html;
    m_webview->postWebMessageAsString(m_content);
}

void PreviewWidget::menuPopup(QObject *menu, const QPoint &position) {
    if (!menu || m_hold) return;
    const auto *parentItem = menu->property("parent").value<QQuickItem *>();
    if (!parentItem) return;
    const auto *meta = menu->metaObject();
    const auto closed = meta->method(meta->indexOfSignal("closed()"));
    m_hold = QMetaObject::connect(menu, closed, this, [this] {
        disconnect(m_hold);
        if (!frameGeometry().contains(QCursor::pos())) emit hideRequested();
    });
    if (!QMetaObject::invokeMethod(menu, "popup", parentItem->mapFromGlobal(position))) disconnect(m_hold);
}

// protected
void PreviewWidget::hideEvent(QHideEvent *event) {
    disconnect(m_hold);
    QWidget::hideEvent(event);
}

// private
void PreviewWidget::templateLoad() const {
    QFile file(":/html/preview.html");
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "Cannot open preview template:" << file.errorString();
        return;
    }
    QString html = QString::fromUtf8(file.readAll());
    const auto theme = g_globalManager->themeGet();
    const auto colors = theme["general"].toObject();
    const bool light = theme["mode"].toInt() == Theme::Light;
    html.replace("@fore", colors["fore"].toString());
    html.replace("@back", m_background);
    html.replace("@link", colors["brandLink"].toString());
    html.replace("@hover", colors["backHover"].toString());
    html.replace("@stroke", colors["stroke"].toString());
    html.replace("@highlightTheme", light ? "highlight-light.min.css" : "highlight-dark.min.css");
    m_webview->navigateToString(html);
}
