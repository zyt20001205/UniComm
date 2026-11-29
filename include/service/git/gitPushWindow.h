#ifndef UNICOMM_GITPUSHWINDOW_H
#define UNICOMM_GITPUSHWINDOW_H

#include <QQuickView>
#include <QStandardItemModel>
#include <QtQmlIntegration/qqmlintegration.h>

class GitFileModel;
Q_MOC_INCLUDE("service/git/gitFileModel.h")
class GitService;

class GitPushWindow : public QQuickView {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("GitPushWindow is created by C++.")
    Q_PROPERTY(QStandardItemModel* log MEMBER m_log CONSTANT)
    Q_PROPERTY(GitFileModel* show MEMBER m_show CONSTANT)

public:
    enum Role { TargetRole = Qt::UserRole + 1, RevisionRole };
    Q_ENUM(Role)

    GitPushWindow();

    void propertySet();

    void open(const QString &current, const QString &upstream);

    Q_INVOKABLE void showGet(const QString &revision, bool outgoing = false);

signals:
    void logUpdated();

private:
    void logGet(const QString &current, const QString &upstream);

    GitService *const m_gitService;
    QStandardItemModel *m_log{};
    GitFileModel *m_show{};
};

#endif //UNICOMM_GITPUSHWINDOW_H
