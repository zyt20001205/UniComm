#include "service/webviewService.h"

#include <QDir>
#include <QStandardPaths>
#include <atomic>

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <WebView2.h>

class WebviewService::EnvironmentHandler final : public ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler {
public:
    explicit EnvironmentHandler(WebviewService *service) : m_service(service) {
    }

    void detach() {
        m_service = nullptr;
    }

    ULONG STDMETHODCALLTYPE AddRef() override {
        return ++m_refs;
    }

    ULONG STDMETHODCALLTYPE Release() override {
        const auto refs = --m_refs;
        if (!refs) delete this;
        return refs;
    }

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void **object) override {
        if (!object) return E_POINTER;
        if (iid == IID_IUnknown || iid == IID_ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler) {
            *object = static_cast<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *>(this);
            AddRef();
            return S_OK;
        }
        *object = nullptr;
        return E_NOINTERFACE;
    }

    HRESULT STDMETHODCALLTYPE Invoke(HRESULT result, ICoreWebView2Environment *environment) override {
        if (!m_service) return S_OK;
        if (FAILED(result) || !environment) {
            m_service->detailSet(FAILED(result)
                                     ? errorDetail(tr("Failed to create WebView2 environment"), result)
                                     : tr("WebView2 returned no environment"));
            if (m_service) m_service->statusSet(Status::Error);
            return S_OK;
        }

        environment->AddRef();
        m_service->m_environment = environment;
        LPWSTR version{};
        if (SUCCEEDED(environment->get_BrowserVersionString(&version)) && version && m_service)
            m_service->detailSet(tr("Version: %1").arg(QString::fromWCharArray(version).toHtmlEscaped()));
        CoTaskMemFree(version);
        if (m_service) m_service->statusSet(Status::Running);
        return S_OK;
    }

private:
    std::atomic<ULONG> m_refs{1};
    WebviewService *m_service;
};

// public
WebviewService::WebviewService(QObject *parent) : BaseService("Webview", parent) {
    const auto oleResult = OleInitialize(nullptr);
    if (FAILED(oleResult)) {
        detailSet(errorDetail(tr("Failed to initialize COM"), oleResult));
        statusSet(Status::Error);
        return;
    }
    m_oleInitialized = true;

    const auto userData = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) + "/webview2";
    if (!QDir().mkpath(userData)) {
        detailSet(tr("Failed to create user data folder: %1").arg(userData.toHtmlEscaped()));
        statusSet(Status::Error);
        return;
    }

    m_handler = new EnvironmentHandler(this);
    const auto result = CreateCoreWebView2EnvironmentWithOptions(nullptr, userData.toStdWString().c_str(), nullptr, m_handler);
    if (FAILED(result)) {
        detailSet(errorDetail(tr("Failed to request WebView2 environment"), result));
        statusSet(Status::Error);
    }
}

WebviewService::~WebviewService() {
    if (m_handler) {
        m_handler->detach();
        m_handler->Release();
    }
    if (m_environment) m_environment->Release();
    if (m_oleInitialized) OleUninitialize();
}

// private
QString WebviewService::errorDetail(const QString &operation, const long result) {
    wchar_t message[512]{};
    FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, nullptr, result, 0, message, 512, nullptr);
    const auto code = QString::number(static_cast<quint32>(result), 16).rightJustified(8, '0');
    const auto reason = QString::fromWCharArray(message).trimmed().toHtmlEscaped();
    return QStringLiteral("%1 (0x%2) %3").arg(operation, code, reason).trimmed();
}
