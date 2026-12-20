#include "setting/settingModule.h"

#include <QQuickWidget>
#include <QVBoxLayout>

#include "core/globalManager.h"
#include "core/shortcutModule.h"

// public
SettingModule::SettingModule(QWidget *parent)
    : QDialog(parent),
      m_model(new QStandardItemModel(this)),
      m_widget(new QQuickWidget(g_globalManager->engineGet(), this)) {
    m_model->setItemRoleNames({{Qt::DisplayRole, "display"}, {PageRole, "page"}, {GroupRole, "group"}});
    shortcutInit();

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

QVariantHash SettingModule::conflictGet() const {
    return ShortcutModule::conflictGet(m_draft);
}

bool SettingModule::modifiedGet() const {
    return m_draft != g_globalManager->shortcutModuleGet()->configGet().toVariantHash();
}

void SettingModule::apply() {
    if (!modifiedGet()) return;
    g_globalManager->shortcutModuleGet()->configSet(QJsonObject::fromVariantHash(m_draft));
    emit draftChanged();
}

void SettingModule::open() {
    m_draft = g_globalManager->shortcutModuleGet()->configGet().toVariantHash();
    emit draftChanged();
    QDialog::open();
}

// private
void SettingModule::shortcutInit() const {
    auto *shortcuts = new QStandardItem(tr("Shortcuts"));
    const auto addGroup = [shortcuts](const QString &group, const QString &title) {
        auto *item = new QStandardItem(title);
        item->setData(Shortcut, PageRole);
        item->setData(group, GroupRole);
        shortcuts->appendRow(item);
    };
    addGroup("workspace", tr("Workspace"));
    addGroup("edit", tr("Edit"));
    addGroup("navigate", tr("Navigate"));
    addGroup("code", tr("Code"));
    addGroup("exec", tr("Execute"));
    m_model->appendRow(shortcuts);
}
