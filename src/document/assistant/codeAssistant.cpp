#include "document/assistant/codeAssistant.h"

#include "globals.h"
#include "document/assistant/completionWidget.h"
#include "document/assistant/dwellWidget.h"
#include "document/assistant/navigationWidget.h"
#include "document/assistant/positionWidget.h"
#include "document/assistant/searchWindow.h"
#include "document/assistant/signatureWidget.h"
#include "document/module/scintilla/scintillaWidget.h"

// public
CodeAssistant::CodeAssistant(QWidget *parent)
    : QObject(parent),
      m_completionWidget(new CompletionWidget(parent)),
      m_dwellWidget(new DwellWidget(parent)),
      m_navigationWidget(new NavigationWidget(parent)),
      m_positionWidget(new PositionWidget(parent)),
      m_searchWindow(new SearchWindow(parent)),
      m_signatureWidget(new SignatureWidget(parent)) {
    connect(m_completionWidget, &CompletionWidget::hideSignature, m_signatureWidget, &SignatureWidget::signatureHide);
    connect(m_completionWidget, &CompletionWidget::showPosition, m_positionWidget, &PositionWidget::positionShow);
}

void CodeAssistant::frontendInit() const {
    m_completionWidget->frontendInit();
    m_dwellWidget->frontendInit();
    m_navigationWidget->frontendInit();
    m_positionWidget->frontendInit();
    m_searchWindow->frontendInit();
    m_signatureWidget->frontendInit();
}

void CodeAssistant::fontSet(const QString &family, const qreal pointSize) const {
    m_completionWidget->fontSet(family, pointSize);
    m_navigationWidget->fontSet(family, pointSize);
}

bool CodeAssistant::eventFilter(QObject *watched, QEvent *event) {
    if (g_terminating) return QObject::eventFilter(watched, event);
    if (event->type() == QEvent::KeyPress) {
        auto *keyEvent = static_cast<QKeyEvent *>(event);
        if (const auto *editor = qobject_cast<ScintillaWidget *>(watched); editor && editor->snippetActive()) return false;
        switch (keyEvent->key()) {
            // hide keys
            case Qt::Key_Escape:
                m_navigationWidget->navigationHide();
                m_positionWidget->positionHide();
                [[fallthrough]];
            case Qt::Key_Backspace:
            case Qt::Key_Left:
            case Qt::Key_Right: {
                m_completionWidget->completionHide();
                m_signatureWidget->signatureHide();
            }
                return false;
            // selection keys
            case Qt::Key_Up: {
                if (m_completionWidget->isVisible()) {
                    m_completionWidget->completionPrev();
                    return true;
                }
                if (m_navigationWidget->isVisible()) {
                    m_navigationWidget->navigationPrev();
                    return true;
                }
                m_signatureWidget->signatureHide();
                return false;
            }
            case Qt::Key_Down: {
                if (m_completionWidget->isVisible()) {
                    m_completionWidget->completionNext();
                    return true;
                }
                if (m_navigationWidget->isVisible()) {
                    m_navigationWidget->navigationNext();
                    return true;
                }
                m_signatureWidget->signatureHide();
                return false;
            }
            // completion keys
            case Qt::Key_Tab: {
                if (m_completionWidget->isVisible()) {
                    m_completionWidget->completionAccept();
                    return true;
                }
                return false;
            }
            // navigation keys
            case Qt::Key_Return:
            case Qt::Key_Enter: {
                if (m_navigationWidget->isVisible()) {
                    m_navigationWidget->navigationAccept();
                    return true;
                }
                return false;
            }
            default:
                return false;
        }
    }
    if (m_positionWidget->isVisible()) {
        if (event->type() == QEvent::MouseButtonPress) {
            const QMouseEvent *mouseEvent = static_cast<QMouseEvent *>(event);
            if (mouseEvent->button() == Qt::LeftButton) {
                m_positionWidget->textReplace();
                m_completionWidget->completionHide();
                m_signatureWidget->signatureHide();
                return true;
            }
        }
    }
    return QObject::eventFilter(watched, event);
}
