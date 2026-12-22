#ifndef UNICOMM_TERMINALPAGE_H
#define UNICOMM_TERMINALPAGE_H

#include <kddockwidgets/qtwidgets/views/DockWidget.h>
#include <QJsonObject>
#include <QtQmlIntegration/qqmlintegration.h>

#include "types/terminalTypes.h"

class ConptyWidget;
class QCloseEvent;
class QQuickWidget;
class TerminalCore;
class TerminalWidget;

class TerminalPage : public KDDockWidgets::QtWidgets::DockWidget {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("TerminalPage is created by C++.")
    Q_MOC_INCLUDE("terminal/module/terminalCore.h")
    Q_MOC_INCLUDE("terminal/module/terminalWidget.h")
    Q_PROPERTY(TerminalCore* terminalCore MEMBER m_terminalCore CONSTANT)

public:
    explicit TerminalPage(const QString &uniqueName, const QVariantHash &session, const QJsonObject &config, TerminalBackend::Value backend = TerminalBackend::Process);

    ~TerminalPage() override;

    void frontendInit();

    Q_INVOKABLE void terminalWidgetSet(TerminalWidget *widget);

    void write(const QByteArray &data) const;

    [[nodiscard]] bool recyclableGet() const { return m_recyclable; }

    void recyclableSet(const bool recyclable) { m_recyclable = recyclable; }

    bool eventFilter(QObject *watched, QEvent *event) override;

signals:
    void readTerminal(const QByteArray &data);

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void start();

    void _resize(int rows, int cols);

    void stop();

    void titleSet(const QString &title);

    QJsonObject m_config{};
    QVariantHash m_session{};
    QQuickWidget *m_widget{};
    ConptyWidget *m_conptyWidget{};
    TerminalWidget *m_terminalWidget{};
    TerminalCore *m_terminalCore{};
    bool m_recyclable{};
    int m_rows{24};
    int m_cols{80};
};

#endif //UNICOMM_TERMINALPAGE_H
