#include "document/module/pdfWidget.h"

#include <QPdfDocument>
#include <QQuickWidget>
#include <QVBoxLayout>

#include "core/globalManager.h"

// public
PdfWidget::PdfWidget(const QUrl &documentUrl, QWidget *parent)
    : DocumentWidget(documentUrl, parent),
      m_pdfWidget(new QQuickWidget(g_globalManager->engineGet(), this)),
      m_doc(new QPdfDocument(this)) {
    auto *layout = new QVBoxLayout(this); // NOLINT
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_pdfWidget);
    m_doc->load(m_documentUrl.toLocalFile());
}

void PdfWidget::frontendInit() {
    m_pdfWidget->setInitialProperties({{"source", m_documentUrl}});
    m_pdfWidget->setResizeMode(QQuickWidget::SizeRootObjectToView);
    m_pdfWidget->setSource(QUrl("qrc:/qml/document/module/pdfWidget.qml"));
}

QString PdfWidget::textGet(const int page) const {
    if (page < 0 || page >= m_doc->pageCount()) return {"out of range"};
    return m_doc->getAllText(page).text();
}
