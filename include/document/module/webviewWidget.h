#ifndef UNICOMM_WEBVIEWWIDGET_H
#define UNICOMM_WEBVIEWWIDGET_H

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

    void navigate(const QUrl &url) const;

    void navigateToString(const QString &htmlContent) const;

    bool eventFilter(QObject *watched, QEvent *event) override;

signals:
    void controllerCreated();

protected:
    void showEvent(QShowEvent *event) override;

private:
    class ControllerHandler;

    void ensureCreated();

    void _resize() const;

    QWidget *m_host{};
    QPointer<WebviewService> m_service;
    ControllerHandler *const m_handler;
    bool m_controllerPending{};
    ICoreWebView2Controller *m_controller{};
    ICoreWebView2 *m_webView{};
};

#endif //UNICOMM_WEBVIEWWIDGET_H
