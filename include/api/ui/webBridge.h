#ifndef UNICOMM_UI_WEBBRIDGE_H
#define UNICOMM_UI_WEBBRIDGE_H

#include <QFileInfo>
#include <QHttpServer>
#include <QUrl>
#include <QVariantList>

#include <map>

struct WebOptions;

class UiWebBridge final : public QObject {
    Q_OBJECT

public:
    UiWebBridge(const QUrl &source, const QStringList &names, const WebOptions &options, QObject *parent = nullptr);

    ~UiWebBridge() override;

    [[nodiscard]] QUrl url() const { return m_url; }

    void response(int id, const QVariant &value, const QString &error);

signals:
    void request(int id, const QString &name, const QVariantList &args);

private:
    [[nodiscard]] static QHostAddress addressGet(bool lan);

    [[nodiscard]] bool accepts(const QHttpServerRequest &request) const;

    [[nodiscard]] QHttpServerResponse resourceHandle(const QHttpServerRequest &request) const;

    [[nodiscard]] QHttpServerResponse resourceGet(const QString &path) const;

    void invokeHandle(const QHttpServerRequest &httpRequest, QHttpServerResponder &&responder);

    QHttpServer m_httpServer{};
    QUrl m_url{};
    QFileInfo m_source{};
    QStringList m_names{};
    int m_nextId{};
    std::map<int, QHttpServerResponder> m_pending{};
};

#endif //UNICOMM_UI_WEBBRIDGE_H
