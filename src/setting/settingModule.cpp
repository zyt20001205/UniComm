#include "setting/settingModule.h"

#include <QQuickWidget>
#include <QVBoxLayout>

#include "core/globalManager.h"
#include "core/shortcutModule.h"
#include "document/documentModule.h"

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

    connect(this, &SettingModule::editorDraftChanged, this, &SettingModule::modifiedChanged);
    connect(this, &SettingModule::shortcutDraftChanged, this, &SettingModule::modifiedChanged);
}

void SettingModule::frontendInit() {
    m_widget->setInitialProperties({{"settingModule", QVariant::fromValue(this)}});
    m_widget->setResizeMode(QQuickWidget::SizeRootObjectToView);
    m_widget->setSource(QUrl("qrc:/qml/setting/settingModule.qml"));
}

QVariantHash SettingModule::conflictGet() const {
    return ShortcutModule::conflictGet(m_shortcutDraft);
}

bool SettingModule::modifiedGet() const {
    return editorModified() || shortcutModified();
}

void SettingModule::apply() {
    const bool editor = editorModified();
    const bool shortcut = shortcutModified();
    if (!editor && !shortcut) return;
    if (editor) g_globalManager->documentModuleGet()->configSet(QJsonObject::fromVariantHash(m_editorDraft));
    if (shortcut) g_globalManager->shortcutModuleGet()->configSet(QJsonObject::fromVariantHash(m_shortcutDraft));
    emit modifiedChanged();
}

void SettingModule::open() {
    m_editorDraft = g_globalManager->documentModuleGet()->configGet().toVariantHash();
    m_shortcutDraft = g_globalManager->shortcutModuleGet()->configGet().toVariantHash();
    emit editorDraftChanged();
    emit shortcutDraftChanged();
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

bool SettingModule::editorModified() const {
    return m_editorDraft != g_globalManager->documentModuleGet()->configGet().toVariantHash();
}

bool SettingModule::shortcutModified() const {
    return m_shortcutDraft != g_globalManager->shortcutModuleGet()->configGet().toVariantHash();
}
