#include "document/assistant/signatureWidget.h"

#include <QMouseEvent>

#include "globals.h"
#include "core/globalManager.h"
#include "document/module/previewWidget.h"
#include "document/module/scintilla/scintillaWidget.h"
#include "util/uniCast.h"

// public
SignatureWidget::SignatureWidget(QObject *parent)
    : QObject(parent) {
}

void SignatureWidget::frontendInit() {
    m_preview = new PreviewWidget(qobject_cast<QWidget *>(parent()));
    m_preview->frontendInit();
    connect(m_preview, &PreviewWidget::handleLink, this, &SignatureWidget::linkHandle);
    connect(m_preview, &PreviewWidget::hideRequested, this, &SignatureWidget::signatureHide);
    qApp->installEventFilter(this);
}

void SignatureWidget::signatureShow(const QPoint &position, const QJsonObject &result) {
    if (m_preview->isMenuActive()) return;
    m_signatures = result["signatures"].toArray();
    if (m_signatures.isEmpty()) return signatureHide();
    m_index = result["activeSignature"].toInt();
    if (m_index < 0 || m_index >= m_signatures.size()) m_index = 0;
    m_activeParameter = result["activeParameter"].toInt();
    m_position = position - QPoint(6, 0);
    m_preview->move(m_position - QPoint(0, m_preview->height()));
    previewUpdate();
    m_preview->show();
}

void SignatureWidget::signatureHide() const {
    m_preview->hide();
}

bool SignatureWidget::eventFilter(QObject *watched, QEvent *event) {
    if (g_terminating || !m_preview->isVisible()) return QObject::eventFilter(watched, event);
    if (watched == m_preview && event->type() == QEvent::Resize) {
        m_preview->move(m_position - QPoint(0, m_preview->height()));
    } else if (event->type() == QEvent::MouseButtonPress && !m_preview->isMenuActive()) {
        const auto position = static_cast<QMouseEvent *>(event)->globalPosition().toPoint();
        if (!m_preview->frameGeometry().contains(position)) signatureHide();
    } else if (event->type() == QEvent::KeyPress && qobject_cast<ScintillaWidget *>(QApplication::focusWidget())) {
        const auto *keyEvent = static_cast<QKeyEvent *>(event);
        if (keyEvent->modifiers() != Qt::AltModifier) return false;
        if (keyEvent->key() == Qt::Key_Up) return signaturePrev();
        if (keyEvent->key() == Qt::Key_Down) return signatureNext();
    }
    return QObject::eventFilter(watched, event);
}

// private
bool SignatureWidget::signaturePrev() {
    const auto count = m_signatures.size();
    if (count < 2) return false;
    m_index = (m_index + count - 1) % count;
    previewUpdate();
    return true;
}

bool SignatureWidget::signatureNext() {
    const auto count = m_signatures.size();
    if (count < 2) return false;
    m_index = (m_index + 1) % count;
    previewUpdate();
    return true;
}

void SignatureWidget::previewUpdate() const {
    const auto signature = m_signatures.at(m_index).toObject();
    const auto label = signature["label"].toString();
    const auto parameters = signature["parameters"].toArray();
    int activeParameter = signature["activeParameter"].toInt(m_activeParameter);
    if (activeParameter < 0 || activeParameter >= parameters.size()) activeParameter = 0;
    const auto parameter = parameters.at(activeParameter).toObject();

    // LSP offsets refer to the original UTF-16 label, before HTML escaping.
    const auto parameterLabel = parameter["label"];
    qsizetype start = -1;
    qsizetype end = -1;
    if (parameterLabel.isArray()) {
        const auto range = parameterLabel.toArray();
        start = range.at(0).toInt(-1);
        end = range.at(1).toInt(-1);
    } else if (parameterLabel.isString()) {
        end = label.indexOf('(') + 1;
        for (int i = 0; i <= activeParameter; ++i) {
            const auto part = parameters.at(i)["label"];
            if (part.isArray()) {
                end = part.toArray().at(1).toInt();
                continue;
            }
            const auto name = part.toString();
            start = label.indexOf(name, end);
            if (start < 0) break;
            end = start + name.size();
        }
    }
    QString content;
    if (start >= 0 && start < end && end <= label.size()) {
        const auto color = g_globalManager->themeGet()["general"].toObject()["warningFore3"].toString();
        content = QStringLiteral("%1<strong style='color: %2;'>%3</strong>%4")
            .arg(label.left(start).toHtmlEscaped(), color, label.mid(start, end - start).toHtmlEscaped(), label.mid(end).toHtmlEscaped());
    } else {
        content = label.toHtmlEscaped();
    }

    if (m_signatures.size() > 1) {
        content = QStringLiteral(
            "<div style='display:flex;align-items:baseline;gap:8px'>"
            "<pre style='margin:0;flex:1;min-width:0'>%1</pre>"
            "<span style='white-space:nowrap'>"
            "<span style='opacity:0.65;margin-right:4px'>Alt+&uarr; / &darr;</span>"
            "<a href='unicomm://signature.prev' style='color:inherit;text-decoration:none;padding:0 6px'>&lsaquo;</a>"
            "%2/%3"
            "<a href='unicomm://signature.next' style='color:inherit;text-decoration:none;padding:0 6px'>&rsaquo;</a>"
            "</span></div>")
            .arg(content, QString::number(m_index + 1), QString::number(m_signatures.size()));
    } else {
        content = QStringLiteral("<pre>%1</pre>").arg(content);
    }

    QString docs;
    for (const auto &documentation: {parameter["documentation"], signature["documentation"]}) {
        const auto text = documentation.toString(documentation["value"].toString());
        if (text.isEmpty()) continue;
        if (documentation["kind"].toString() == "markdown") docs += uni_cast<QHtmlFragment>(text);
        else docs += QStringLiteral("<p>%1</p>").arg(text.toHtmlEscaped().replace('\n', "<br>"));
    }
    if (!docs.isEmpty()) content += "<hr>" + docs;

    m_preview->contentSet(QStringLiteral("<section class=\"hover\">%1</section>").arg(content));
}

void SignatureWidget::linkHandle(const QUrl &url) {
    const auto host = url.host();
    if (host == "signature.prev") signaturePrev();
    else if (host == "signature.next") signatureNext();
}
