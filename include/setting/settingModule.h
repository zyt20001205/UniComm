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
    Q_PROPERTY(QVariantHash conflict READ conflictGet NOTIFY shortcutDraftChanged)
    Q_PROPERTY(bool modified READ modifiedGet NOTIFY modifiedChanged)
    Q_PROPERTY(QVariantHash editorDraft MEMBER m_editorDraft NOTIFY editorDraftChanged)
    Q_PROPERTY(QVariantHash shortcutDraft MEMBER m_shortcutDraft NOTIFY shortcutDraftChanged)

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
    void modifiedChanged();

    void editorDraftChanged();

    void shortcutDraftChanged();

private:
    void shortcutInit() const;

    [[nodiscard]] bool editorModified() const;

    [[nodiscard]] bool shortcutModified() const;

    QStandardItemModel *m_model{};
    QQuickWidget *m_widget{};
    QQuickWidget *m_footer{};
    QVariantHash m_editorDraft{};
    QVariantHash m_shortcutDraft{};
};

#endif //UNICOMM_SETTINGMODULE_H
