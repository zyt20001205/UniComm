#ifndef UNICOMM_GITPUSHWINDOW_H
#define UNICOMM_GITPUSHWINDOW_H

#include <QQuickView>
#include <QStandardItemModel>
#include <QtQmlIntegration/qqmlintegration.h>

class GitService;

class GitPushWindow : public QQuickView {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("GitPushWindow is created by C++.")
    Q_PROPERTY(QStandardItemModel* log MEMBER m_log CONSTANT)

public:
    GitPushWindow();

    void propertySet();

    void open(const QString &current, const QString &upstream);

private:
    void logGet(const QString &current, const QString &upstream);

    enum Role { TargetRole = Qt::UserRole + 1, HashRole };

    GitService *const m_gitService;
    QStandardItemModel *m_log{};
};

#endif //UNICOMM_GITPUSHWINDOW_H
