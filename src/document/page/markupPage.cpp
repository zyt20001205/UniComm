#include "document/page/markupPage.h"

#include <QFile>
#include <QSplitter>

#include "globals.h"
#include "core/globalManager.h"
#include "document/module/codeWidget.h"
#include "document/module/scintilla/scintillaWidget.h"
#include "document/module/webviewWidget.h"
#include "service/lsp/lspManager.h"
#include "util/uniCast.h"

// public
MarkupPage::MarkupPage(const QJsonObject &documentConfig, const QUrl &documentUrl)
    : DocumentPage(documentUrl),
      m_webviewWidget(new WebviewWidget()) {
    const auto languageId = LspManager::languageIdGet(documentUrl);
    if (languageId == "html") {
        auto *codeWidget = new CodeWidget(documentConfig, documentUrl);
        m_editorWidget = codeWidget;
        connect(codeWidget, &CodeWidget::notificationJson, this, &MarkupPage::notificationJson);
        connect(codeWidget, &CodeWidget::requestCompletion, this, &MarkupPage::requestCompletion);
        connect(this, &DocumentPage::closeDocument, codeWidget, &CodeWidget::didCloseNotification);
    } else {
        m_editorWidget = new EditorWidget(documentConfig, documentUrl);
    }

    auto *splitter = new QSplitter(Qt::Horizontal); // NOLINT
    splitter->addWidget(m_editorWidget);
    splitter->addWidget(m_webviewWidget);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes({600, 600});
    setWidget(splitter);
    connect(m_editorWidget, &EditorWidget::appendLog, this, &MarkupPage::appendLog);
    connect(m_editorWidget, &EditorWidget::changeSavepoint, this, &MarkupPage::savepointChange);
    connect(m_editorWidget, &EditorWidget::changeSelection, this, &MarkupPage::changeSelection);
    connect(m_editorWidget, &EditorWidget::gotoDocument, this, &DocumentPage::gotoDocument);
    connect(m_editorWidget, &EditorWidget::showPermissionDialog, this, &DocumentPage::showPermissionDialog);
    if (languageId == "markdown") {
        connect(m_webviewWidget, &WebviewWidget::controllerCreated, this, &MarkupPage::templateLoad);
        connect(m_webviewWidget, &WebviewWidget::navigationCompleted, this, [this](bool success) {
            if (success) m_webviewWidget->postWebMessageAsString(uni_cast<QHtmlFragment>(handler()->textGet()));
        });
        connect(m_editorWidget, &EditorWidget::changeContent, this, [this] {
            m_webviewWidget->postWebMessageAsString(uni_cast<QHtmlFragment>(handler()->textGet()));
        });
    } else {
        connect(m_webviewWidget, &WebviewWidget::controllerCreated, this, [this] {
            m_webviewWidget->navigateToString(handler()->textGet());
        });
        connect(m_editorWidget, &EditorWidget::changeContent, this, [this] {
            m_webviewWidget->navigateToString(handler()->textGet());
        });
    }
}

void MarkupPage::propertySet() const {
    m_editorWidget->propertySet();
}

QString MarkupPage::documentSave() {
    return m_editorWidget->documentSave();
}

bool MarkupPage::documentModified() const {
    return handler()->modifyGet();
}

// private
void MarkupPage::savepointChange(const bool status) {
    const QString pageName = title();
    if (status) {
        setTitle(pageName + "*");
    } else {
        setTitle(pageName.chopped(1));
    }
}

void MarkupPage::templateLoad() const {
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
