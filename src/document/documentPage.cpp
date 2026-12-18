#include "document/documentPage.h"

#include <QCloseEvent>
#include <QDir>

#include "globals.h"
#include "core/globalManager.h"
#include "util/uniCast.h"

// public
DocumentPage::DocumentPage(DocumentWidget *documentWidget)
    : DockWidget(documentWidget->documentUrl().toString()),
      m_documentWidget(documentWidget) {
    setTitle(m_documentWidget->windowTitle());
    iconUpdate();
    setWidget(m_documentWidget);
    connect(m_documentWidget, &DocumentWidget::changeSavepoint, this, [this](bool modified) {
        setTitle(modified ? title() + "*" : title().chopped(1));
    });
}

void DocumentPage::pathDisambiguation() {
    const QString documentPath = documentUrl().toLocalFile();
    const QString workspacePath = g_workspaceUrl.toLocalFile();
    const QString relatedPath = QDir(workspacePath).relativeFilePath(documentPath);
    setTitle(m_documentWidget->documentModified() ? relatedPath + "*" : relatedPath);
}

void DocumentPage::closeApprove() {
    m_closeApproved = true;
    close();
}

void DocumentPage::iconUpdate() {
    if (m_documentWidget->testAttribute(Qt::WA_SetWindowIcon)) {
        setIcon(m_documentWidget->windowIcon());
        return;
    }
    const auto url = documentUrl();
    if (!url.isLocalFile()) return;
    const QFileInfo documentInfo(url.toLocalFile());
    documentInfo.isWritable() ? setIcon(uni_cast<QIcon>(url)) :
    g_globalManager->themeGet()["mode"].toInt() == Theme::Light ? setIcon(QIcon(":/icon/lockLight.svg")) :
    setIcon(QIcon(":/icon/lockDark.svg"));
}

// protected
void DocumentPage::closeEvent(QCloseEvent *event) {
    if (!m_closeApproved && m_documentWidget->documentModified()) {
        event->ignore();
        emit closeRequest(documentUrl());
        return;
    }

    event->accept();
    emit closeDocument(documentUrl());
    deleteLater();
}
