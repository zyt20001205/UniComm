#include "service/baseService.h"

#include <QJsonDocument>
#include <QProcess>
#include <QTime>

namespace {
    constexpr qsizetype detailLimit = 512;
}

BaseService::BaseService(const QString &name, QObject *parent)
    : QObject(parent),
      m_name(name),
      m_createdAt(QDateTime::currentMSecsSinceEpoch()),
      m_eventModel(new QStandardItemModel(this)) {
    m_eventModel->setHorizontalHeaderLabels({{}, tr("Time"), tr("Event"), tr("Detail")});
}

void BaseService::eventAppend(const QString &event, const bool success, const QJsonObject &response) const {
    const QJsonDocument document(response);
    const auto detail = QString::fromUtf8(document.toJson(QJsonDocument::Compact));
    eventAppend(event, success, detail, detail.size() <= detailLimit ? QString::fromUtf8(document.toJson(QJsonDocument::Indented)) : QString{});
}

void BaseService::eventAppend(const QString &event, const bool success, const QString &detail, const QString &toolTip) const {
    constexpr int eventLimit = 200;
    if (m_eventModel->rowCount() == eventLimit) m_eventModel->removeRow(eventLimit - 1);
    auto *statusItem = new QStandardItem;
    statusItem->setData(success, Qt::DisplayRole);
    auto *detailItem = new QStandardItem(detail.left(detailLimit));
    if (detail.size() <= detailLimit)
        detailItem->setToolTip(toolTip.isNull() ? detail : toolTip);
    m_eventModel->insertRow(0, {
                                statusItem,
                                new QStandardItem(QTime::currentTime().toString("HH:mm:ss.zzz")),
                                new QStandardItem(event),
                                detailItem
                            });
}

QString BaseService::errorHandler(QProcess &process) {
    if (process.error() != QProcess::UnknownError && process.error() != QProcess::Crashed) return process.errorString();
    auto detail = process.exitStatus() == QProcess::CrashExit ? tr("Process crashed") : tr("Process exited");
    detail += tr(" (exit code: 0x%1)").arg(static_cast<quint32>(process.exitCode()), 8, 16, QLatin1Char('0'));
    const auto error = QString::fromUtf8(process.readAllStandardError().right(4096)).trimmed();
    if (!error.isEmpty()) detail += '\n' + error;
    return detail;
}
