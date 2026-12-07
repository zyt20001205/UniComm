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

    void navigate(const QUrl &url);

    void navigateToString(const QString &html);

    bool eventFilter(QObject *watched, QEvent *event) override;

signals:
    void errorOccurred(const QString &message);

protected:
    void showEvent(QShowEvent *event) override;

private:
    class ControllerHandler;

    void ensureCreated();

    void resizeWebView() const;

    void themeApply() const;

    QWidget *m_host{};
    QPointer<WebviewService> m_service;
    ControllerHandler *const m_handler;
    bool m_controllerPending{};
    QString m_pendingUrl{};
    QString m_pendingHtml{};
    ICoreWebView2Controller *m_controller{};
    ICoreWebView2 *m_webView{};
};

#endif //UNICOMM_WEBVIEWWIDGET_H
