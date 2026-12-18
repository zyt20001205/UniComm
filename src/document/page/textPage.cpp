#include "document/page/textPage.h"

#include <QFile>
#include <QSplitter>
#include <QUuid>

#include "globals.h"
#include "core/globalManager.h"
#include "document/documentModule.h"
#include "document/module/scintilla/scintillaWidget.h"
#include "document/module/webviewWidget.h"
#include "service/lsp/lspManager.h"
#include "util/uniCast.h"

// public
TextPage::TextPage(const QJsonObject &documentConfig, const QUrl &documentUrl)
    : TextPage(documentUrl, new EditorWidget(documentConfig, documentUrl)) {}

void TextPage::frontendInit() const {
    m_editorWidget->frontendInit();
}

QString TextPage::documentSave() {
    return m_editorWidget->documentSave();
}

bool TextPage::documentModified() const {
    return handler()->modifyGet();
}

// protected
TextPage::TextPage(const QUrl &documentUrl, EditorWidget *editorWidget)
    : DocumentPage(documentUrl),
      m_editorWidget(editorWidget) {
    connect(m_editorWidget, &EditorWidget::appendLog, this, &TextPage::appendLog);
    connect(m_editorWidget, &EditorWidget::changeSavepoint, this, &TextPage::savepointChange);
    connect(m_editorWidget, &EditorWidget::changeSelection, this, &TextPage::changeSelection);
    connect(m_editorWidget, &EditorWidget::gotoDocument, this, &DocumentPage::gotoDocument);
    connect(m_editorWidget, &EditorWidget::showPermissionDialog, this, &DocumentPage::showPermissionDialog);

    const auto languageId = LspManager::languageIdGet(documentUrl);
    if (languageId != "markdown" && languageId != "html") {
        setWidget(m_editorWidget);
        return;
    }

    auto *splitter = new QSplitter(Qt::Horizontal); // NOLINT
    m_webviewWidget = new WebviewWidget();
    splitter->addWidget(m_editorWidget);
    splitter->addWidget(m_webviewWidget);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes({600, 600});
    setWidget(splitter);

    if (languageId == "markdown") {
        connect(m_webviewWidget, &WebviewWidget::controllerCreated, this, &TextPage::templateLoad);
        connect(m_webviewWidget, &WebviewWidget::navigationCompleted, this, [this](bool success) {
            if (success) m_webviewWidget->postWebMessageAsString(uni_cast<QHtmlFragment>(handler()->textGet()));
        });
        connect(m_editorWidget, &EditorWidget::changeContent, this, [this] {
            m_webviewWidget->postWebMessageAsString(uni_cast<QHtmlFragment>(handler()->textGet()));
        });
    } else {
        const auto directory = documentUrl.adjusted(QUrl::RemoveFilename);
        connect(m_webviewWidget, &WebviewWidget::controllerCreated, this, [this, directory] {
            const auto host = QUuid::createUuid().toString(QUuid::WithoutBraces) + ".example";
            m_webviewWidget->virtualHostSet(host, directory.toLocalFile());
            QUrl url("https://" + host);
            url.setPath("/" + m_documentUrl.fileName());
            m_webviewWidget->navigate(url);
        });
        connect(g_globalManager->documentModuleGet(), &DocumentModule::documentSaved, this, [this, directory](const QUrl &url) {
            if (directory.isParentOf(url)) m_webviewWidget->reload();
        });
    }
}

// private
void TextPage::savepointChange(const bool status) {
    const QString pageName = title();
    if (status) {
        setTitle(pageName + "*");
    } else {
        setTitle(pageName.chopped(1));
    }
}

void TextPage::templateLoad() const {
    QFile file(":/html/markup.html");
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "Cannot open markup template:" << file.errorString();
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
    html.replace("@selected", colors["backSelected"].toString());
    html.replace("@mermaidTheme", light ? "default" : "dark");
    html.replace("@highlightTheme", light ? "highlight-light.min.css" : "highlight-dark.min.css");
    m_webviewWidget->navigateToString(html);
}
