#ifndef UNICOMM_SETTINGMODULE_H
#define UNICOMM_SETTINGMODULE_H

#include <QDialog>
#include <QStandardItemModel>
#include <QtQmlIntegration/qqmlintegration.h>

class QQuickWidget;

class SettingModule final : public QDialog {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("SettingModule is created by C++.")
    Q_PROPERTY(QStandardItemModel* model MEMBER m_model CONSTANT)

public:
    enum Role { PageRole = Qt::UserRole + 1, GroupRole };
    Q_ENUM(Role)

    enum Page { Shortcut };
    Q_ENUM(Page)

    explicit SettingModule(QWidget *parent = nullptr);

    void frontendInit();

private:
    void shortcutInit() const;

    QStandardItemModel *m_model{};
    QQuickWidget *m_widget{};
};

#endif //UNICOMM_SETTINGMODULE_H
