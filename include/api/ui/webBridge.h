#ifndef UNICOMM_UI_WEBBRIDGE_H
#define UNICOMM_UI_WEBBRIDGE_H

#include <QFileInfo>
#include <QHttpServer>
#include <QUrl>

class UiWebBridge final : public QObject {
    Q_OBJECT

public:
    explicit UiWebBridge(const QUrl &source, QObject *parent = nullptr);

    [[nodiscard]] QUrl url() const { return m_url; }

private:
    [[nodiscard]] QHttpServerResponse resourceHandle(const QHttpServerRequest &request) const;

    QHttpServer m_httpServer{};
    QUrl m_url{};
    QFileInfo m_source{};
};

#endif //UNICOMM_UI_WEBBRIDGE_H
