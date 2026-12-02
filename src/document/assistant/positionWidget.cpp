#include "document/assistant/positionWidget.h"

#include <QQmlComponent>
#include <QTimer>
#include <windows.h>

#include "globals.h"
#include "core/globalManager.h"

// public
PositionWidget::PositionWidget(QObject *parent)
    : QObject(parent),
      m_timer(new QTimer(this)) {
    m_timer->setInterval(8);
    connect(m_timer, &QTimer::timeout, this, &PositionWidget::positionUpdate);
    connect(this, &PositionWidget::visibleChanged, this, [this] {
        if (m_visible) m_timer->start();
        else m_timer->stop();
    });
}

PositionWidget::~PositionWidget() {
    delete m_popup;
}

void PositionWidget::propertySet() {
    QQmlComponent component(g_globalManager->engineGet(), QUrl("qrc:/qml/document/assistant/positionWidget.qml"));
    m_popup = component.createWithInitialProperties({{"positionWidget", QVariant::fromValue(this)}});
    if (m_popup) m_popup->setParent(this);
    else qWarning().noquote() << component.errorString();
}

void PositionWidget::positionShow(const QVariantMap &positionSession) {
    m_positionSession = positionSession;
    positionUpdate();
    emit showPosition();
}

void PositionWidget::positionHide() {
    if (m_visible) emit hidePosition();
}

void PositionWidget::textReplace() {
    emit setText(
        m_positionSession["documentUrl"].toUrl(),
        m_text,
        m_positionSession["line"].toInt(),
        m_positionSession["character"].toInt(),
        m_positionSession["line"].toInt(),
        m_positionSession["character"].toInt());
    positionHide();
}

// private
void PositionWidget::positionUpdate() {
    if (g_terminating) {
        m_timer->stop();
        return;
    }
    POINT physicalPos{};
    if (!GetCursorPos(&physicalPos)) return;
    const QString text = QString("%1, %2").arg(physicalPos.x).arg(physicalPos.y);
    if (text == m_text) return;
    m_text = text;
    emit setPosition(QCursor::pos(), m_text);
}
