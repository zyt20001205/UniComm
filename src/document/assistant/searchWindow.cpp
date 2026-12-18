#include "document/assistant/searchWindow.h"

#include <QDir>
#include <QQuickWidget>
#include <QSplitter>
#include <QVBoxLayout>

#include "globals.h"
#include "core/globalManager.h"
#include "document/documentModule.h"
#include "service/grepService.h"
#include "service/serviceModule.h"

// public
SearchWindow::SearchWindow(QWidget *parent)
    : QWidget(parent, Qt::Window),
      m_splitter(new QSplitter(Qt::Vertical, this)),
      m_widget(new QQuickWidget(g_globalManager->engineGet(), this)) {
    setAttribute(Qt::WA_StyledBackground);
    setWindowTitle(tr("Search"));
    setWindowModality(Qt::WindowModal);
    resize(900, 720);
    auto *layout = new QVBoxLayout(this); // NOLINT
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_splitter);
    m_splitter->setChildrenCollapsible(false);
    m_splitter->addWidget(m_widget);

    connect(this, &SearchWindow::searchChanged, this, [this] {
        ++m_id;
        if (m_model.isEmpty()) return;
        m_model.clear();
        emit modelChanged();
    });
}

void SearchWindow::frontendInit() {
    m_widget->setInitialProperties({{"searchWindow", QVariant::fromValue(this)}});
    m_widget->setResizeMode(QQuickWidget::SizeRootObjectToView);
    m_widget->setSource(QUrl("qrc:/qml/document/assistant/searchWindow.qml"));
}

void SearchWindow::open() {
    show();
    raise();
    activateWindow();
    m_widget->setFocus();
    searchPreview(m_previewUrl);
}

void SearchWindow::search() {
    if (m_pattern.isEmpty()) return;
    QString pattern = m_pattern;
    QStringList args{};
    if (!m_matchCase) args << "--ignore-case";
    if (m_wholeWord) args << "--word-regexp";
    if (m_wordStart) {
        if (!m_regExp) pattern = QRegularExpression::escape(pattern);
        pattern = "\\b" + pattern;
    } else if (!m_regExp) {
        args << "--fixed-strings";
    }
    args << "--" << pattern;

    const QDir workspace(g_workspaceUrl.toLocalFile());
    const auto color = g_globalManager->themeGet()["general"].toObject()["warningBack2"].toString();
    auto future = g_globalManager->serviceModuleGet()->grepServiceGet()->grep(args);
    future.then(QtFuture::Launch::Async, [workspace, color](const QJsonObject &response) {
        const auto results = response["result"].toArray();
        QVariantList model{};
        model.reserve(results.size());
        for (const auto &result: results) {
            const auto data = result.toObject();
            const QUrl documentUrl(data["url"].toString());
            const int line = data["line_number"].toInt() - 1;
            auto bytes = data["lines"].toObject()["text"].toString().toUtf8();
            if (bytes.endsWith('\n')) bytes.chop(1);
            if (bytes.endsWith('\r')) bytes.chop(1);

            // ripgrep offsets are UTF-8 bytes; editor columns are UTF-16 code units.
            const auto submatches = data["submatches"].toArray();
            QVariantList ranges{};
            QString text{};
            int offset = 0;
            int character = 0;
            for (const auto &value: submatches) {
                const auto submatch = value.toObject();
                const int start = submatch["start"].toInt();
                const int end = submatch["end"].toInt();
                if (start < offset || end < start || end > bytes.size()) continue;
                const auto before = QString::fromUtf8(bytes.constData() + offset, start - offset);
                const auto match = QString::fromUtf8(bytes.constData() + start, end - start);
                character += static_cast<int>(before.size());
                const int last = character + static_cast<int>(match.size());
                ranges.append(QVariant::fromValue(Utf16IndexRange{{line, character}, {line, last}}));
                text += before.toHtmlEscaped();
                text += QString("<span style=\"background-color:%1;\">%2</span>").arg(color, match.toHtmlEscaped());
                offset = end;
                character = last;
            }
            if (ranges.isEmpty()) continue;
            text += QString::fromUtf8(bytes.constData() + offset, bytes.size() - offset).toHtmlEscaped();
            model.append(QVariantHash{
                {"documentUrl", documentUrl},
                {"relativePath", workspace.relativeFilePath(documentUrl.toLocalFile())},
                {"line", line},
                {"text", text},
                {"ranges", ranges}
            });
        }
        return model;
    }).then(this, [this, id = m_id](QVariantList model) {
        if (id != m_id) return;
        m_model = std::move(model);
        emit modelChanged();
    });
}

void SearchWindow::searchPreview(const QUrl &documentUrl) {
    if (m_preview && documentUrl == m_previewUrl) return;
    m_previewUrl = documentUrl;
    if (!isVisible()) return;

    auto *module = g_globalManager->documentModuleGet();
    const auto sizes = m_splitter->sizes();
    if (m_preview) module->documentRelease(m_preview);
    m_preview = documentUrl.isEmpty() ? nullptr : module->documentPreview(documentUrl);
    if (!m_preview) return;
    m_splitter->addWidget(m_preview);
    m_splitter->setSizes(sizes.size() == 2 ? sizes : QList{360, 360});
}

void SearchWindow::searchNavigate(const int index) {
    if (index < 0 || index >= m_model.size()) return;
    const auto item = m_model.at(index).toHash();
    const auto documentUrl = item["documentUrl"].toUrl();
    const auto range = item["ranges"].toList().first().value<Utf16IndexRange>();
    emit setIndex(documentUrl, range.start);
    hide();
    emit addMarker(documentUrl, ScintillaMarker::Hint, range.start.line, 1000);
}

// protected
void SearchWindow::hideEvent(QHideEvent *event) {
    if (m_preview) {
        g_globalManager->documentModuleGet()->documentRelease(m_preview);
        m_preview = nullptr;
    }
    QWidget::hideEvent(event);
}
