#include "document/module/imageWidget.h"

#include <QQuickWidget>
#include <QVBoxLayout>

#include "core/globalManager.h"

// public
ImageWidget::ImageWidget(const QUrl &documentUrl, QWidget *parent)
    : DocumentWidget(documentUrl, parent),
      m_imageWidget(new QQuickWidget(g_globalManager->engineGet(), this)) {
    auto *layout = new QVBoxLayout(this); // NOLINT
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_imageWidget);
}

void ImageWidget::frontendInit() {
    m_imageWidget->setInitialProperties({{"source", m_documentUrl}});
    m_imageWidget->setResizeMode(QQuickWidget::SizeRootObjectToView);
    m_imageWidget->setSource(QUrl("qrc:/qml/quick/ImageViewer.qml"));
}
