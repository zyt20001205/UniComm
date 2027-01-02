#ifndef UNICOMM_TERMINALPAGE_H
#define UNICOMM_TERMINALPAGE_H

#include <kddockwidgets/qtwidgets/views/DockWidget.h>
#include <QJsonObject>
#include <QtQmlIntegration/qqmlintegration.h>

#include "types/terminalTypes.h"

class ConptyWidget;
class QCloseEvent;
class QQuickWidget;
class TerminalItem;

class TerminalPage : public KDDockWidgets::QtWidgets::DockWidget {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("TerminalPage is created by C++.")

public:
    explicit TerminalPage(const QString &uniqueName, const QVariantHash &session, const QJsonObject &config, TerminalBackend::Value backend = TerminalBackend::Process);

    ~TerminalPage() override;

    void frontendInit();

    void write(const QByteArray &data) const;

    [[nodiscard]] bool recyclableGet() const { return m_recyclable; }

    void threadFinished();

    Q_INVOKABLE void closeApprove();

    bool eventFilter(QObject *watched, QEvent *event) override;

signals:
    void terminateThread();

    void readTerminal(const QByteArray &data);

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void start();

    void stop();

    void titleSet(const QString &title);

    QJsonObject m_config{};
    QVariantHash m_session{};
    QQuickWidget *m_widget{};
    ConptyWidget *m_conptyWidget{};
    TerminalItem *m_terminalItem{};
    bool m_recyclable{};
    bool m_closeApproved{};
};

#endif //UNICOMM_TERMINALPAGE_H
