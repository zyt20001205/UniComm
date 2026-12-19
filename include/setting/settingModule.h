#ifndef UNICOMM_SETTINGMODULE_H
#define UNICOMM_SETTINGMODULE_H

#include <QDialog>
#include <QtQmlIntegration/qqmlintegration.h>

class QQuickWidget;

class SettingModule final : public QDialog {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("SettingModule is created by C++.")

public:
    explicit SettingModule(QWidget *parent = nullptr);

    void frontendInit();

private:
    QQuickWidget *m_widget{};
};

#endif //UN