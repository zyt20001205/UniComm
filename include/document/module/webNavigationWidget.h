#ifndef UNICOMM_WEBNAVIGATIONWIDGET_H
#define UNICOMM_WEBNAVIGATIONWIDGET_H

#include <QQuickWidget>

class WebNavigationWidget final : public QQuickWidget {
    Q_OBJECT

public:
    explicit WebNavigationWidget(QWidget *parent = nullptr);

    void propertySet(const QUrl &documentUrl);
};

#endif //UNICOMM_WEBNAVIGATIONWIDGET_H
