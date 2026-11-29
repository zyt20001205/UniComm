#ifndef UNICOMM_GITFILEMODEL_H
#define UNICOMM_GITFILEMODEL_H

#include <QStandardItemModel>

#include "service/git/gitService.h"

class GitFileModel : public QStandardItemModel {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("GitFileModel is created by C++.")
    Q_PROPERTY(bool groupByDirectory MEMBER m_groupByDirectory NOTIFY groupByDirectoryChanged)

public:
    enum Role { StatusRole = Qt::UserRole + 1, DocumentUrlRole, OriginalUrlRole, DirectoryRole };
    Q_ENUM(Role)

    explicit GitFileModel(QObject *parent = nullptr);

    void filesSet(const QString &workTreePath, const QList<GitFilesDiffResult::Entry> &files);

signals:
    void groupByDirectoryChanged();

private:
    void rebuild();

    bool m_groupByDirectory{};
    QString m_workTreePath{};
    QList<GitFilesDiffResult::Entry> m_files{};
};

#endif //UNICOMM_GITFILEMODEL_H
