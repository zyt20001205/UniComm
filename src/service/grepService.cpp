#include "service/grepService.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QProcess>
#include <QtConcurrentRun>

#include "globals.h"

// public
GrepService::GrepService(QObject *parent)
    : BaseService("Grep", parent),
      m_program(QCoreApplication::applicationDirPath() + "/ripgrep/rg.exe") {
    QProcess process{};
    process.start(m_program, {"--version"});
    if (process.waitForFinished() && process.exitStatus() == QProcess::NormalExit && process.exitCode() == 0) {
        detailSet(QString::fromUtf8(process.readAllStandardOutput()).trimmed().toHtmlEscaped().replace('\n', "<br>"));
    } else {
        detailSet(errorHandler(process).toHtmlEscaped().replace('\n', "<br>"));
        statusSet(Status::Error);
    }
}

QFuture<QJsonObject> GrepService::grep(const QStringList &args, const int limit) {
    QStringList arguments{"--json"};
    arguments << args << g_workspaceUrl.toLocalFile();
    ++m_activeCount;
    statusSet(Status::Running);
    return QtConcurrent::run([program = m_program, arguments, limit] {
        QProcess process{};
        process.start(program, arguments);
        if (!process.waitForFinished() || process.exitStatus() != QProcess::NormalExit || (process.exitCode() != 0 && process.exitCode() != 1)) {
            return QJsonObject{{"count", 0}, {"truncated", false}, {"result", QJsonArray{}}, {"error", errorHandler(process)}};
        }

        QJsonArray result{};
        bool truncated = false;
        while (process.canReadLine()) {
            const auto json = QJsonDocument::fromJson(process.readLine()).object();
            if (json["type"].toString() != "match") continue;
            if (limit > 0 && result.size() == limit) {
                truncated = true;
                break;
            }
            auto data = json["data"].toObject();
            const auto path = data.take("path").toObject()["text"].toString();
            data["url"] = QUrl::fromLocalFile(path).toString();
            result.append(data);
        }
        return QJsonObject{{"count", result.size()}, {"truncated", truncated}, {"result", result}};
    }).then(this, [this, limit](const QJsonObject &response) {
        const bool success = !response.contains("error");
        if (--m_activeCount == 0) statusSet(success ? Status::Stopped : Status::Error);
        if (!success) eventAppend("grep", false, response["error"].toString());
        else if (limit > 0) eventAppend("grep", true, response);
        else eventAppend("grep", true, QJsonObject{{"count", response["count"]}});
        return response;
    });
}
