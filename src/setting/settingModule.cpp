#include "setting/settingModule.h"

#include <QQuickWidget>
#include <QVBoxLayout>

#include "core/globalManager.h"

// public
SettingModule::SettingModule(QWidget *parent)
    : QDialog(parent),
      m_widget(new QQuickWidget(g_globalManager->engineGet(), this)) {
    setWindowTitle(tr("Settings"));
    setMinimumSize(600, 400);
    resize(900, 720);
    auto *layout = new QVBoxLayout(this); // NOLINT
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_widget);
}

void SettingModule::frontendInit() {
    m_widget->setInitialProperties({{"settingModule", QVariant::fromValue(this)}});
    m_widget->setResizeMode(QQuickWidget::SizeRootObjectToView);
    m_widget->setSource(QUrl("qrc:/qml/setting/settingModule.qml"));
}
