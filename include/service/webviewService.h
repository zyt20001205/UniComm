#ifndef UNICOMM_WEBVIEWSERVICE_H
#define UNICOMM_WEBVIEWSERVICE_H

#include "service/baseService.h"

struct ICoreWebView2Environment;

class WebviewService final : public BaseService {
    Q_OBJECT

public:
    explicit WebviewService(QObject *parent = nullptr);

    ~WebviewService() override;

    [[nodiscard]] ICoreWebView2Environment *environmentGet() const {
        return m_environment;
    }

private:
    class EnvironmentHandler;

    static QString errorDetail(const QString &operation, long result);

    bool m_oleInitialized{};
    EnvironmentHandler *m_handler{};
    ICoreWebView2Environment *m_environment{};
};

#endif //UNICOMM_WEBVIEWSERVICE_H
