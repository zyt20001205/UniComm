#ifndef UNICOMM_GITPUSHWINDOW_H
#define UNICOMM_GITPUSHWINDOW_H

#include <QQuickView>

class GitPushWindow : public QQuickView {
    Q_OBJECT

public:
    GitPushWindow();

    void propertySet();
};

#endif //UNICOMM_GITPUSHWINDOW_H
