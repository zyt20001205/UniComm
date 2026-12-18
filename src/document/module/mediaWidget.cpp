#include "document/module/mediaWidget.h"

#include <QQuickWidget>
#include <QVBoxLayout>

#include "core/globalManager.h"

// public
MediaWidget::MediaWidget(const QUrl &documentUrl, QWidget *parent)
    : DocumentWidget(documentUrl, parent),
      m_mediaWidget(new QQuickWidget(g_globalManager->engineGet(), this)) {
    auto *layout = new QVBoxLayout(this); // NOLINT
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_mediaWidget);
}

void MediaWidget::frontendInit() {
    m_mediaWidget->setInitialProperties({{"source", m_documentUrl}});
    m_mediaWidget->setResizeMode(QQuickWidget::SizeRootObjectToView);
    m_mediaWidget->setSource(QUrl("qrc:/qml/quick/MediaViewer.qml"));
}
