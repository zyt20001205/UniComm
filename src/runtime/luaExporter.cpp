#include "runtime/luaExporter.h"

#include <QDir>
#include <QFile>
#include <QMutex>
#include <QProcess>
#include <QtConcurrentRun>

#include "globals.h"

// public
QFuture<bool> LuaExporter::declarations(const QUrl &documentUrl) {
    if (!documentUrl.isLocalFile() || !documentUrl.fileName().endsWith(".lua")) return QtFuture::makeReadyValueFuture(true);

    const QDir workspace(g_workspaceUrl.toLocalFile());
    const QDir server(QCoreApplication::applicationDirPath() + "/lua-language-server");
    return QtConcurrent::run([documentUrl, workspace, server] {
        QFile entry(documentUrl.toLocalFile());
        if (!entry.open(QIODevice::ReadOnly)) {
            qWarning() << "Cannot read Lua entry:" << entry.fileName() << entry.errorString();
            return false;
        }
        static const QRegularExpression web(R"(\bui\s*\.\s*web\b)");
        if (!QString::fromUtf8(entry.readAll()).contains(web)) return true;

        // consecutive saves can target the same declarations
        static QMutex mutex;
        const QMutexLocker locker(&mutex);
        const auto directory = server.filePath("meta/3rd/UniComm/export");
        auto environment = QProcessEnvironment::systemEnvironment();
        environment.insert("UNICOMM_WORKSPACE", workspace.absolutePath());
        environment.insert("UNICOMM_ENTRY", entry.fileName());
        QProcess process;
        process.setProcessEnvironment(environment);
        process.start(server.filePath("bin/lua-language-server.exe"), {
            "--doc=" + directory,
            "--configpath=" + directory + "/.luarc.json",
            "--logpath=" + server.filePath("log/export")
        });

        // LuaLS can exit with code 0 even when the export script failed
        const bool success = process.waitForFinished() && process.exitStatus() == QProcess::NormalExit && process.exitCode() == 0
                             && process.readAllStandardOutput().contains("UNICOMM_EXPORT_OK");
        if (!success) qWarning() << "Failed to export declarations:" << entry.fileName() << process.readAllStandardError();
        return success;
    });
}
