#include "setting/settingModule.h"

#include <QQuickItem>
#include <QQuickWidget>
#include <QSplitter>
#include <QVBoxLayout>
#include <QtMath>

#include "core/globalManager.h"
#include "core/shortcutModule.h"
#include "document/documentModule.h"
#include "document/module/editorWidget.h"
#include "document/module/scintilla/scintillaWidget.h"

// public
SettingModule::SettingModule(QWidget *parent)
    : QDialog(parent),
      m_model(new QStandardItemModel(this)),
      m_splitter(new QSplitter(Qt::Horizontal, this)),
      m_widget(new QQuickWidget(g_globalManager->engineGet(), this)),
      m_footer(new QQuickWidget(g_globalManager->engineGet(), this)),
      m_editor(new EditorWidget({
          {"font", g_globalManager->documentModuleGet()->fontGet()},
          {"indent", g_globalManager->documentModuleGet()->indentGet()}
      }, {}, this)) {
    m_model->setItemRoleNames({{Qt::DisplayRole, "display"}, {PageRole, "page"}, {GroupRole, "group"}});
    editorInit();
    shortcutInit();

    setWindowTitle(tr("Settings"));
    setMinimumSize(600, 400);
    resize(1280, 720);
    m_splitter->setChildrenCollapsible(false);
    m_splitter->addWidget(m_widget);
    m_splitter->addWidget(m_editor);
    m_footer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    auto *layout = new QVBoxLayout(this); // NOLINT
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(m_splitter, 1);
    layout->addWidget(m_footer);

    connect(this, &SettingModule::editorFontDraftChanged, this, [this] {
        m_editor->fontSet(QJsonObject::fromVariantHash(m_editorFontDraft));
        emit modifiedChanged();
    });
    connect(this, &SettingModule::editorIndentDraftChanged, this, [this] {
        m_editor->indentSet(QJsonObject::fromVariantHash(m_editorIndentDraft));
        if (m_page == Indent) indentInit();
        emit modifiedChanged();
    });
    connect(this, &SettingModule::shortcutDraftChanged, this, &SettingModule::modifiedChanged);
}

void SettingModule::pageSet(const Page page) {
    if (m_page == page) return;
    m_page = page;
    if (page == Font) {
        m_editor->lexerSet({});
        fontInit();
    }
    if (page == Indent) {
        m_editor->lexerSet("lua");
        indentInit();
    }
    m_editor->setVisible(page == Font || page == Indent);
    emit pageChanged();
}

QVariantHash SettingModule::conflictGet() const {
    return ShortcutModule::conflictGet(m_shortcutDraft);
}

bool SettingModule::modifiedGet() const {
    return editorFontModified() || editorIndentModified() || shortcutModified();
}

void SettingModule::apply() {
    const bool editorFont = editorFontModified();
    const bool editorIndent = editorIndentModified();
    const bool shortcut = shortcutModified();
    if (!editorFont && !editorIndent && !shortcut) return;
    if (editorFont) g_globalManager->documentModuleGet()->fontSet(QJsonObject::fromVariantHash(m_editorFontDraft));
    if (editorIndent) g_globalManager->documentModuleGet()->indentSet(QJsonObject::fromVariantHash(m_editorIndentDraft));
    if (shortcut) g_globalManager->shortcutModuleGet()->configSet(QJsonObject::fromVariantHash(m_shortcutDraft));
    emit modifiedChanged();
}

void SettingModule::open() {
    m_editorFontDraft = g_globalManager->documentModuleGet()->fontGet().toVariantHash();
    m_editorIndentDraft = g_globalManager->documentModuleGet()->indentGet().toVariantHash();
    m_shortcutDraft = g_globalManager->shortcutModuleGet()->configGet().toVariantHash();
    if (!m_widget->rootObject()) frontendInit();
    emit editorFontDraftChanged();
    emit editorIndentDraftChanged();
    emit shortcutDraftChanged();
    QDialog::open();
}

// private
void SettingModule::frontendInit() {
    m_editor->frontendInit();

    m_widget->setInitialProperties({{"settingModule", QVariant::fromValue(this)}});
    m_widget->setResizeMode(QQuickWidget::SizeRootObjectToView);
    m_widget->setSource(QUrl("qrc:/qml/setting/settingModule.qml"));
    m_widget->setMinimumWidth(qCeil(m_widget->rootObject()->implicitWidth()));

    m_footer->setInitialProperties({{"settingModule", QVariant::fromValue(this)}});
    m_footer->setResizeMode(QQuickWidget::SizeRootObjectToView);
    m_footer->setSource(QUrl("qrc:/qml/setting/settingFooter.qml"));
    m_footer->setFixedHeight(qCeil(m_footer->rootObject()->implicitHeight()));
}

// private: editor
void SettingModule::editorInit() const {
    auto *editor = new QStandardItem(tr("Editor"));
    auto *font = new QStandardItem(tr("Font"));
    font->setData(Font, PageRole);
    editor->appendRow(font);
    auto *indent = new QStandardItem(tr("Indentation"));
    indent->setData(Indent, PageRole);
    editor->appendRow(indent);
    m_model->appendRow(editor);
}

void SettingModule::fontInit() const {
    auto *handler = m_editor->handler();
    handler->readonlySet(false);
    handler->whiteSpaceViewSet(ScintillaWhiteSpace::Invisible);
    handler->setWrapMode(SC_WRAP_WORD);
    handler->textClear();

    handler->textAppend(QStringLiteral("From natural language to working device applications.\n\n"
                                       "Describe what you want your device to do. "
                                       "UniComm turns your instructions into Lua code you can review, "
                                       "run, and debug with real hardware.\n\n"
                                       "abcdefghijklmnopqrstuvwxyz\n"
                                       "ABCDEFGHIJKLMNOPQRSTUVWXYZ\n"
                                       "0123456789  O0  Il1  () [] {} <>\n"
                                       "+ - * / % & | ^ ~ ! ? # @\n"
                                       "!= == === => -> >= <= && || ::\n"));
    
    handler->undoClear();
    handler->savepointSet();
}

void SettingModule::indentInit() const {
    auto *handler = m_editor->handler();
    handler->readonlySet(false);
    handler->whiteSpaceViewSet(ScintillaWhiteSpace::VisibleOnlyInIndent);
    handler->setWrapMode(SC_WRAP_NONE);
    handler->textClear();

    // Each leading space represents one indentation level.
    handler->textAppend(QStringLiteral("local function monitor(samples)\n"
                                       " for _, value in ipairs(samples) do\n"
                                       "  if value > 80 then\n"
                                       "   print(\"Warning\", value)\n"
                                       "  else\n"
                                       "   print(\"Normal\", value)\n"
                                       "  end\n"
                                       " end\n"
                                       "end\n\n"
                                       "monitor({ 24, 36, 85, 42 })\n"));
    const int width = handler->indentWidthGet();
    const int count = handler->lineCountGet();
    for (int i = 0; i < count; ++i) {
        handler->lineIndentSet(i, handler->lineIndentGet(i) * width);
    }

    handler->undoClear();
    handler->savepointSet();
    handler->readonlySet(true);
}

bool SettingModule::editorFontModified() const {
    return m_editorFontDraft != g_globalManager->documentModuleGet()->fontGet().toVariantHash();
}

bool SettingModule::editorIndentModified() const {
    return m_editorIndentDraft != g_globalManager->documentModuleGet()->indentGet().toVariantHash();
}

// private: shortcut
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

bool SettingModule::shortcutModified() const {
    return m_shortcutDraft != g_globalManager->shortcutModuleGet()->configGet().toVariantHash();
}
