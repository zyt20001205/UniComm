#ifndef UNICOMM_SETTINGMODULE_H
#define UNICOMM_SETTINGMODULE_H

#include <QDialog>
#include <QStandardItemModel>
#include <QVariantHash>
#include <QtQmlIntegration/qqmlintegration.h>

class QQuickWidget;
class QSplitter;

class EditorWidget;

class SettingModule final : public QDialog {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("SettingModule is created by C++.")
    Q_PROPERTY(QStandardItemModel* model MEMBER m_model CONSTANT)
    Q_PROPERTY(Page page READ pageGet WRITE pageSet NOTIFY pageChanged)
    Q_PROPERTY(QVariantHash conflict READ conflictGet NOTIFY shortcutDraftChanged)
    Q_PROPERTY(bool modified READ modifiedGet NOTIFY modifiedChanged)
    Q_PROPERTY(QVariantHash editorFontDraft MEMBER m_editorFontDraft NOTIFY editorFontDraftChanged)
    Q_PROPERTY(QVariantHash editorIndentDraft MEMBER m_editorIndentDraft NOTIFY editorIndentDraftChanged)
    Q_PROPERTY(QVariantHash shortcutDraft MEMBER m_shortcutDraft NOTIFY shortcutDraftChanged)

public:
    enum Role { PageRole = Qt::UserRole + 1, GroupRole };

    Q_ENUM(Role)

    enum Page {
        None = -1,
        Font,
        Indent,
        Shortcut
    };

    Q_ENUM(Page)

    explicit SettingModule(QWidget *parent = nullptr);

    [[nodiscard]] Page pageGet() const { return m_page; }

    void pageSet(Page page);

    [[nodiscard]] QVariantHash conflictGet() const;

    [[nodiscard]] bool modifiedGet() const;

    Q_INVOKABLE void apply();

public slots:
    void open() override;

signals:
    void pageChanged();

    void modifiedChanged();

    void editorFontDraftChanged();

    void editorIndentDraftChanged();

    void shortcutDraftChanged();

private:
    void frontendInit();

    // private: editor
    void editorInit() const;

    void fontInit() const;

    void indentInit() const;

    [[nodiscard]] bool editorFontModified() const;

    [[nodiscard]] bool editorIndentModified() const;

    // private: shortcut
    void shortcutInit() const;

    [[nodiscard]] bool shortcutModified() const;

    QStandardItemModel *m_model{};
    Page m_page{None};
    QSplitter *m_splitter{};
    QQuickWidget *m_widget{};
    QQuickWidget *m_footer{};
    EditorWidget *m_editor{};
    QVariantHash m_editorFontDraft{};
    QVariantHash m_editorIndentDraft{};
    QVariantHash m_shortcutDraft{};
};

#endif //UNICOMM_SETTINGMODULE_H
