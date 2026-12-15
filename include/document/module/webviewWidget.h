#ifndef UNICOMM_WEBVIEWWIDGET_H
#define UNICOMM_WEBVIEWWIDGET_H

#include <QJsonObject>
#include <QPointer>
#include <QUrl>
#include <QWidget>

struct ICoreWebView2;
struct ICoreWebView2Controller;
class WebviewService;

class WebviewWidget final : public QWidget {
    Q_OBJECT

public:
    explicit WebviewWidget(QWidget *parent = nullptr);

    ~WebviewWidget() override;

    [[nodiscard]] QUrl source() const;

    void navigate(const QUrl &uri) const;

    void navigateToString(const QString &htmlContent) const;

    [[nodiscard]] bool canGoBack() const;

    void goBack() const;

    [[nodiscard]] bool canGoForward() const;

    void goForward() const;

    void reload() const;

    void stop() const;

    void postWebMessageAsString(const QString &webMessageAsString) const;

    bool eventFilter(QObject *watched, QEvent *event) override;

signals:
    void controllerCreated();

    void navigationCompleted(bool success);

    void documentTitleChanged(const QString &title);

    void webMessageReceived(const QJsonObject &message);

    void stdOut(const QByteArray &data);

    void stdErr(const QByteArray &data);

protected:
    void showEvent(QShowEvent *event) override;

private:
    class ControllerHandler;

    void ensureCreated();

    void consoleWrite(const QJsonObject &message);

    void _resize() const;

    QWidget *m_host{};
    QPointer<WebviewService> m_service;
    ControllerHandler *const m_handler;
    bool m_controllerPending{};
    ICoreWebView2Controller *m_controller{};
    ICoreWebView2 *m_webView{};
};

#endif //UNICOMM_WEBVIEWWIDGET_H
