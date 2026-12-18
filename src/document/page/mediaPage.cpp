#include "document/page/mediaPage.h"

#include <QQuickWidget>

#include "core/globalManager.h"

// public
MediaPage::MediaPage(const QUrl &documentUrl)
    : DocumentPage(documentUrl),
      m_mediaWidget(new QQuickWidget(g_globalManager->engineGet(), nullptr)) {
    setWidget(m_mediaWidget);
}

void MediaPage::frontendInit() {
    m_mediaWidget->setInitialProperties({{"source", m_documentUrl}});
    m_mediaWidget->setResizeMode(QQuickWidget::SizeRootObjectToView);
    m_mediaWidget->setSource(QUrl("qrc:/qml/quick/MediaViewer.qml"));
}
