#ifndef UNICOMM_GREPSERVICE_H
#define UNICOMM_GREPSERVICE_H

#include <QFuture>
#include <QJsonObject>

#include "service/baseService.h"

class GrepService final : public BaseService {
    Q_OBJECT

public:
    explicit GrepService(QObject *parent = nullptr);

    [[nodiscard]] QFuture<QJsonObject> grep(const QStringList &args, int limit = 0);

private:
    const QString m_program;
    int m_activeCount{};
};

#endif //UNICOMM_GREPSERVICE_H
