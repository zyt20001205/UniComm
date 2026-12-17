#ifndef UNICOMM_WEBVIEWWIDGET_H
#define UNICOMM_WEBVIEWWIDGET_H

#include <QJsonObject>
#include <QPointer>
#include <QSharedPointer>
#include <QUrl>
#include <QWidget>
#include <QtQmlIntegration/qqmlintegration.h>

struct ICoreWebView2;
struct ICoreWebView2Controller;
class WebviewService;

class WebviewWidget final : public QWidget {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("WebviewWidget is created by C++.")
    Q_PROPERTY(bool canGoBack READ canGoBack NOTIFY historyChanged)
    Q_PROPERTY(bool canGoForward READ canGoForward NOTIFY historyChanged)
    Q_PROPERTY(QUrl source READ source NOTIFY sourceChanged)

public:
    explicit WebviewWidget(QWidget *parent = nullptr);

    ~WebviewWidget() override;

    [[nodiscard]] QUrl source() const;

    void virtualHostSet(const QString &host, const QString &path) const;

    Q_INVOKABLE void navigate(const QUrl &uri) const;

    void navigateToString(const QString &htmlContent) const;

    [[nodiscard]] bool canGoBack() const;

    Q_INVOKABLE void goBack() const;

    [[nodiscard]] bool canGoForward() const;

    Q_INVOKABLE void goForward() const;

    Q_INVOKABLE void reload() const;

    Q_INVOKABLE void stop() const;

    void postWebMessageAsString(const QString &webMessageAsString) const;

    bool eventFilter(QObject *watched, QEvent *event) override;

signals:
    void controllerCreated();

    void documentTitleChanged(const QString &title);

    void historyChanged();

    void navigationCompleted(bool success);

    void navigationStarting();

    void sourceChanged();

    void webMessageReceived(const QJsonObject &message);

    // Console output
    void stdErr(const QByteArray &data);

    void stdOut(const QByteArray &data);

protected:
    void showEvent(QShowEvent *event) override;

private:
    class ControllerHandler;

    void ensureCreated();

    void controllerAttach() const;

    void consoleWrite(const QJsonObject &message);

    void _resize() const;

    QWidget *m_host{};
    QPointer<WebviewService> m_service;
    QSharedPointer<QWindow> m_parkingWindow;
    ControllerHandler *const m_handler;
    bool m_controllerPending{};
    ICoreWebView2Controller *m_controller{};
    ICoreWebView2 *m_webView{};
};

#endif //UNICOMM_WEBVIEWWIDGET_H
