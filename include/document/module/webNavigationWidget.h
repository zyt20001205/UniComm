#ifndef UNICOMM_WEBNAVIGATIONWIDGET_H
#define UNICOMM_WEBNAVIGATIONWIDGET_H

#include <QQuickWidget>

class WebviewWidget;

class WebNavigationWidget final : public QQuickWidget {
    Q_OBJECT

public:
    explicit WebNavigationWidget(QWidget *parent = nullptr);

    void frontendInit(WebviewWidget *webviewWidget);
};

#endif //UNICOMM_WEBNAVIGATIONWIDGET_H
