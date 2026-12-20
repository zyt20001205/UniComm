#ifndef UNICOMM_SETTINGMODULE_H
#define UNICOMM_SETTINGMODULE_H

#include <QDialog>
#include <QStandardItemModel>
#include <QVariantHash>
#include <QtQmlIntegration/qqmlintegration.h>

class QQuickWidget;

class SettingModule final : public QDialog {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("SettingModule is created by C++.")
    Q_PROPERTY(QStandardItemModel* model MEMBER m_model CONSTANT)
    Q_PROPERTY(QVariantHash conflict READ conflictGet NOTIFY draftChanged)
    Q_PROPERTY(QVariantHash draft MEMBER m_draft NOTIFY draftChanged)
    Q_PROPERTY(bool modified READ modifiedGet NOTIFY draftChanged)

public:
    enum Role { PageRole = Qt::UserRole + 1, GroupRole };
    Q_ENUM(Role)

    enum Page { Shortcut };
    Q_ENUM(Page)

    explicit SettingModule(QWidget *parent = nullptr);

    void frontendInit();

    [[nodiscard]] QVariantHash conflictGet() const;

    [[nodiscard]] bool modifiedGet() const;

    Q_INVOKABLE void apply();

public slots:
    void open() override;

signals:
    void draftChanged();

private:
    void shortcutInit() const;

    QStandardItemModel *m_model{};
    QQuickWidget *m_widget{};
    QVariantHash m_draft{};
};

#endif //UNICOMM_SETTINGMODULE_H
