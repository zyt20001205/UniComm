#include "document/module/webviewWidget.h"

#include <QColor>
#include <QDebug>
#include <QJsonArray>
#include <QJsonDocument>
#include <QTimer>
#include <QVBoxLayout>

#include <atomic>

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <WebView2.h>

#include "globals.h"
#include "core/globalManager.h"
#include "service/serviceModule.h"
#include "service/webviewService.h"

// Include the interface type in dispatch because different events can share an Invoke signature.
template<typename Interface, typename Signature = decltype(&Interface::Invoke)>
class Handler;

template<typename Interface, typename... Args>
class Handler<Interface, HRESULT (STDMETHODCALLTYPE Interface::*)(Args...)> : public Interface {
public:
    HRESULT STDMETHODCALLTYPE Invoke(Args... args) final {
        return handle(this, args...);
    }

protected:
    ~Handler() = default;

private:
    virtual HRESULT handle(Interface *, Args...) = 0;
};

class WebviewWidget::ControllerHandler final : public Handler<ICoreWebView2CallDevToolsProtocolMethodCompletedHandler>,
                                               public Handler<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>,
                                               public Handler<ICoreWebView2DevToolsProtocolEventReceivedEventHandler>,
                                               public Handler<ICoreWebView2DocumentTitleChangedEventHandler>,
                                               public Handler<ICoreWebView2FocusChangedEventHandler>,
                                               public Handler<ICoreWebView2HistoryChangedEventHandler>,
                                               public Handler<ICoreWebView2NavigationCompletedEventHandler>,
                                               public Handler<ICoreWebView2NavigationStartingEventHandler>,
                                               public Handler<ICoreWebView2SourceChangedEventHandler>,
                                               public Handler<ICoreWebView2WebMessageReceivedEventHandler> {
public:
    explicit ControllerHandler(WebviewWidget *widget) : m_widget(widget) {
    }

    void detach() {
        m_widget = nullptr;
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
        if (iid == IID_ICoreWebView2CallDevToolsProtocolMethodCompletedHandler) {
            *object = static_cast<ICoreWebView2CallDevToolsProtocolMethodCompletedHandler *>(this);
        } else if (iid == IID_IUnknown || iid == IID_ICoreWebView2CreateCoreWebView2ControllerCompletedHandler) {
            *object = static_cast<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler *>(this);
        } else if (iid == IID_ICoreWebView2DevToolsProtocolEventReceivedEventHandler) {
            *object = static_cast<ICoreWebView2DevToolsProtocolEventReceivedEventHandler *>(this);
        } else if (iid == IID_ICoreWebView2DocumentTitleChangedEventHandler) {
            *object = static_cast<ICoreWebView2DocumentTitleChangedEventHandler *>(this);
        } else if (iid == IID_ICoreWebView2FocusChangedEventHandler) {
            *object = static_cast<ICoreWebView2FocusChangedEventHandler *>(this);
        } else if (iid == IID_ICoreWebView2HistoryChangedEventHandler) {
            *object = static_cast<ICoreWebView2HistoryChangedEventHandler *>(this);
        } else if (iid == IID_ICoreWebView2NavigationCompletedEventHandler) {
            *object = static_cast<ICoreWebView2NavigationCompletedEventHandler *>(this);
        } else if (iid == IID_ICoreWebView2NavigationStartingEventHandler) {
            *object = static_cast<ICoreWebView2NavigationStartingEventHandler *>(this);
        } else if (iid == IID_ICoreWebView2SourceChangedEventHandler) {
            *object = static_cast<ICoreWebView2SourceChangedEventHandler *>(this);
        } else if (iid == IID_ICoreWebView2WebMessageReceivedEventHandler) {
            *object = static_cast<ICoreWebView2WebMessageReceivedEventHandler *>(this);
        } else {
            *object = nullptr;
            return E_NOINTERFACE;
        }
        AddRef();
        return S_OK;
    }

private:
    ~ControllerHandler() = default;

    HRESULT handle(ICoreWebView2CallDevToolsProtocolMethodCompletedHandler *, HRESULT result, LPCWSTR) override {
        if (!m_widget) return S_OK;
        if (FAILED(result)) qWarning("WebView2 Runtime.enable failed (HRESULT 0x%08lx)", static_cast<unsigned long>(result));
        emit m_widget->controllerCreated();
        return S_OK;
    }

    HRESULT handle(ICoreWebView2CreateCoreWebView2ControllerCompletedHandler *, HRESULT result, ICoreWebView2Controller *controller) override {
        if (!m_widget) {
            if (controller) controller->Close();
            return S_OK;
        }
        m_widget->m_controllerPending = false;
        if (FAILED(result) || !controller) {
            qWarning("WebView2 controller unavailable (HRESULT 0x%08lx)", static_cast<unsigned long>(result));
            return S_OK;
        }
        if (const auto hr = controller->get_CoreWebView2(&m_widget->m_webView); FAILED(hr)) {
            controller->Close();
            qWarning("WebView2 get_CoreWebView2 failed (HRESULT 0x%08lx)", static_cast<unsigned long>(hr));
            return S_OK;
        }
        controller->AddRef();
        m_widget->m_controller = controller;
        const auto theme = g_globalManager->themeGet();
        ICoreWebView2_13 *webView13{};
        if (SUCCEEDED(m_widget->m_webView->QueryInterface(IID_ICoreWebView2_13, reinterpret_cast<void **>(&webView13)))) {
            ICoreWebView2Profile *profile{};
            if (SUCCEEDED(webView13->get_Profile(&profile))) {
                const auto colorScheme = theme["mode"].toInt() == Theme::Light
                                             ? COREWEBVIEW2_PREFERRED_COLOR_SCHEME_LIGHT
                                             : COREWEBVIEW2_PREFERRED_COLOR_SCHEME_DARK;
                profile->put_PreferredColorScheme(colorScheme);
                profile->Release();
            }
            webView13->Release();
        }

        ICoreWebView2Controller2 *controller2{};
        if (SUCCEEDED(controller->QueryInterface(IID_ICoreWebView2Controller2, reinterpret_cast<void **>(&controller2)))) {
            const QColor background(theme["general"].toObject()["back"].toString());
            const COREWEBVIEW2_COLOR color{
                255,
                static_cast<BYTE>(background.red()),
                static_cast<BYTE>(background.green()),
                static_cast<BYTE>(background.blue())
            };
            controller2->put_DefaultBackgroundColor(color);
            controller2->Release();
        }

        m_widget->virtualHostSet("unicomm", QCoreApplication::applicationDirPath() + "/web");

        m_widget->controllerAttach();
        QTimer::singleShot(0, m_widget, [widget = m_widget] {
            for (auto *ancestor = widget->parentWidget(); ancestor; ancestor = ancestor->parentWidget()) ancestor->update();
        });
        EventRegistrationToken token{};
        m_widget->m_webView->add_DocumentTitleChanged(this, &token);
        controller->add_GotFocus(this, &token);
        m_widget->m_webView->add_HistoryChanged(this, &token);
        m_widget->m_webView->add_NavigationCompleted(this, &token);
        m_widget->m_webView->add_NavigationStarting(this, &token);
        m_widget->m_webView->add_SourceChanged(this, &token);
        m_widget->m_webView->add_WebMessageReceived(this, &token);
        // start listening before controllerCreated triggers the first navigation
        if (m_widget->isSignalConnected(QMetaMethod::fromSignal(&WebviewWidget::stdOut)) ||
            m_widget->isSignalConnected(QMetaMethod::fromSignal(&WebviewWidget::stdErr))) {
            const auto hr = consoleEnable();
            if (SUCCEEDED(hr)) return S_OK;
            qWarning("WebView2 console unavailable (HRESULT 0x%08lx)", static_cast<unsigned long>(hr));
        }
        emit m_widget->controllerCreated();
        return S_OK;
    }

    HRESULT handle(ICoreWebView2DevToolsProtocolEventReceivedEventHandler *, ICoreWebView2 *, ICoreWebView2DevToolsProtocolEventReceivedEventArgs *args) override {
        LPWSTR json{};
        if (!m_widget || FAILED(args->get_ParameterObjectAsJson(&json))) return S_OK;
        const auto document = QJsonDocument::fromJson(QString::fromWCharArray(json).toUtf8());
        CoTaskMemFree(json);
        if (document.isObject()) m_widget->consoleWrite(document.object());
        return S_OK;
    }

    HRESULT handle(ICoreWebView2DocumentTitleChangedEventHandler *, ICoreWebView2 *sender, IUnknown *) override {
        LPWSTR title{};
        if (!m_widget || FAILED(sender->get_DocumentTitle(&title))) return S_OK;
        const auto text = QString::fromWCharArray(title);
        CoTaskMemFree(title);
        emit m_widget->documentTitleChanged(text);
        return S_OK;
    }

    HRESULT handle(ICoreWebView2FocusChangedEventHandler *, ICoreWebView2Controller *, IUnknown *) override {
        if (m_widget && m_widget->focusPolicy() != Qt::NoFocus) m_widget->setFocus();
        return S_OK;
    }

    HRESULT handle(ICoreWebView2HistoryChangedEventHandler *, ICoreWebView2 *, IUnknown *) override {
        if (m_widget) emit m_widget->historyChanged();
        return S_OK;
    }

    HRESULT handle(ICoreWebView2NavigationCompletedEventHandler *, ICoreWebView2 *, ICoreWebView2NavigationCompletedEventArgs *args) override {
        BOOL success{};
        if (m_widget && SUCCEEDED(args->get_IsSuccess(&success))) emit m_widget->navigationCompleted(success);
        return S_OK;
    }

    HRESULT handle(ICoreWebView2NavigationStartingEventHandler *, ICoreWebView2 *, ICoreWebView2NavigationStartingEventArgs *) override {
        if (m_widget) emit m_widget->navigationStarting();
        return S_OK;
    }

    HRESULT handle(ICoreWebView2SourceChangedEventHandler *, ICoreWebView2 *, ICoreWebView2SourceChangedEventArgs *) override {
        if (m_widget) emit m_widget->sourceChanged();
        return S_OK;
    }

    HRESULT handle(ICoreWebView2WebMessageReceivedEventHandler *, ICoreWebView2 *, ICoreWebView2WebMessageReceivedEventArgs *args) override {
        LPWSTR json{};
        if (!m_widget || FAILED(args->get_WebMessageAsJson(&json))) return S_OK;
        const auto document = QJsonDocument::fromJson(QString::fromWCharArray(json).toUtf8());
        CoTaskMemFree(json);
        if (document.isObject()) emit m_widget->webMessageReceived(document.object());
        return S_OK;
    }

    HRESULT consoleEnable() {
        auto *webView = m_widget->m_webView;
        for (const auto *event: {L"Runtime.consoleAPICalled", L"Runtime.exceptionThrown"}) {
            ICoreWebView2DevToolsProtocolEventReceiver *receiver{};
            if (const auto hr = webView->GetDevToolsProtocolEventReceiver(event, &receiver); FAILED(hr)) return hr;
            EventRegistrationToken token{};
            const auto hr = receiver->add_DevToolsProtocolEventReceived(this, &token);
            receiver->Release();
            if (FAILED(hr)) return hr;
        }
        return webView->CallDevToolsProtocolMethod(L"Runtime.enable", L"{}", this);
    }

    std::atomic<ULONG> m_refs{1};
    WebviewWidget *m_widget;
};

// public
WebviewWidget::WebviewWidget(QWidget *parent)
    : QWidget(parent),
      m_host(new QWidget(this)),
      m_service(g_globalManager->serviceModuleGet()->webviewServiceGet()),
      m_parkingWindow(m_service->parkingWindowGet()),
      m_handler(new ControllerHandler(this)) {
    // Isolate the native HWND so Qt does not make the surrounding splitter's children native.
    m_host->setAttribute(Qt::WA_DontCreateNativeAncestors);
    m_host->setAttribute(Qt::WA_NativeWindow);
    m_host->installEventFilter(this);
    auto *layout = new QVBoxLayout(this); // NOLINT
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_host);
    setFocusPolicy(Qt::StrongFocus);

    connect(m_service.data(), &BaseService::changeStatus, this, &WebviewWidget::ensureCreated);
}

WebviewWidget::~WebviewWidget() {
    m_handler->detach();
    m_handler->Release();
    if (m_controller) m_controller->Close();
    if (m_webView) m_webView->Release();
    if (m_controller) m_controller->Release();
}

QUrl WebviewWidget::source() const {
    LPWSTR uri{};
    if (!m_webView || FAILED(m_webView->get_Source(&uri))) return {};
    const QUrl url(QString::fromWCharArray(uri));
    CoTaskMemFree(uri);
    return url;
}

void WebviewWidget::virtualHostSet(const QString &host, const QString &path) const {
    if (!m_webView) return;

    ICoreWebView2_3 *webView3{};
    if (FAILED(m_webView->QueryInterface(IID_ICoreWebView2_3, reinterpret_cast<void **>(&webView3)))) return;
    const auto hr = webView3->SetVirtualHostNameToFolderMapping(host.toStdWString().c_str(), path.toStdWString().c_str(), COREWEBVIEW2_HOST_RESOURCE_ACCESS_KIND_ALLOW);
    webView3->Release();
    if (FAILED(hr))
        qWarning("WebView2 SetVirtualHostNameToFolderMapping failed (HRESULT 0x%08lx)", static_cast<unsigned long>(hr));
}

void WebviewWidget::navigate(const QUrl &uri) const {
    if (!m_webView) return;

    const auto hr = m_webView->Navigate(uri.toString().toStdWString().c_str());
    if (FAILED(hr))
        qWarning("WebView2 Navigate failed (HRESULT 0x%08lx)", static_cast<unsigned long>(hr));
}

void WebviewWidget::navigateToString(const QString &htmlContent) const {
    if (!m_webView) return;

    const auto hr = m_webView->NavigateToString(htmlContent.toStdWString().c_str());
    if (FAILED(hr))
        qWarning("WebView2 NavigateToString failed (HRESULT 0x%08lx)", static_cast<unsigned long>(hr));
}

bool WebviewWidget::canGoBack() const {
    BOOL available{};
    return m_webView && SUCCEEDED(m_webView->get_CanGoBack(&available)) && available;
}

void WebviewWidget::goBack() const {
    if (!m_webView) return;

    const auto hr = m_webView->GoBack();
    if (FAILED(hr))
        qWarning("WebView2 GoBack failed (HRESULT 0x%08lx)", static_cast<unsigned long>(hr));
}

bool WebviewWidget::canGoForward() const {
    BOOL available{};
    return m_webView && SUCCEEDED(m_webView->get_CanGoForward(&available)) && available;
}

void WebviewWidget::goForward() const {
    if (!m_webView) return;

    const auto hr = m_webView->GoForward();
    if (FAILED(hr))
        qWarning("WebView2 GoForward failed (HRESULT 0x%08lx)", static_cast<unsigned long>(hr));
}

void WebviewWidget::reload() const {
    if (!m_webView) return;

    const auto hr = m_webView->Reload();
    if (FAILED(hr))
        qWarning("WebView2 Reload failed (HRESULT 0x%08lx)", static_cast<unsigned long>(hr));
}

void WebviewWidget::stop() const {
    if (!m_webView) return;

    const auto hr = m_webView->Stop();
    if (FAILED(hr))
        qWarning("WebView2 Stop failed (HRESULT 0x%08lx)", static_cast<unsigned long>(hr));
}

void WebviewWidget::postWebMessageAsString(const QString &webMessageAsString) const {
    if (!m_webView) return;

    const auto hr = m_webView->PostWebMessageAsString(webMessageAsString.toStdWString().c_str());
    if (FAILED(hr))
        qWarning("WebView2 PostWebMessageAsString failed (HRESULT 0x%08lx)", static_cast<unsigned long>(hr));
}

bool WebviewWidget::eventFilter(QObject *watched, QEvent *event) {
    if (watched == m_host && m_controller) {
        if (event->type() == QEvent::WinIdChange) controllerAttach();
        else if (event->type() == QEvent::Resize) _resize();
    }
    return QWidget::eventFilter(watched, event);
}

// protected
void WebviewWidget::showEvent(QShowEvent *event) {
    QWidget::showEvent(event);
    QTimer::singleShot(0, this, &WebviewWidget::ensureCreated);
}

// private
void WebviewWidget::ensureCreated() {
    if (m_webView || m_controllerPending || !isVisible() || !m_service) return;
    if (m_service->statusGet() != WebviewService::Status::Running) return;

    m_controllerPending = true;
    const auto hr = m_service->environmentGet()->CreateCoreWebView2Controller(reinterpret_cast<HWND>(m_parkingWindow->winId()), m_handler);
    if (FAILED(hr)) {
        m_controllerPending = false;
        qWarning("WebView2 CreateCoreWebView2Controller failed (HRESULT 0x%08lx)", static_cast<unsigned long>(hr));
    }
}

void WebviewWidget::controllerAttach() const {
    const auto host = m_host->internalWinId();
    const auto hr = m_controller->put_ParentWindow(reinterpret_cast<HWND>(host ? host : m_parkingWindow->winId()));
    if (FAILED(hr)) {
        qWarning("WebView2 put_ParentWindow failed (HRESULT 0x%08lx)", static_cast<unsigned long>(hr));
        return;
    }
    if (host) {
        _resize();
        m_controller->put_IsVisible(TRUE);
    }
}

void WebviewWidget::consoleWrite(const QJsonObject &message) {
    const auto text = [](const QJsonObject &arg) {
        const auto value = arg["value"];
        if (value.isString()) return value.toString();
        if (!value.isUndefined()) return QString::fromUtf8(value.toJson(QJsonValue::JsonFormat::Compact));
        return arg["description"].toString(arg["type"].toString());
    };

    const auto details = message["exceptionDetails"].toObject();
    if (!details.isEmpty()) {
        const auto url = details["url"].toString();
        const auto line = details["lineNumber"].toInt() + 1;
        auto error = details["text"].toString();
        if (details.contains("exception")) error += ' ' + text(details["exception"].toObject());
        if (!url.isEmpty()) error.prepend(QString("%1:%2: ").arg(url).arg(line));
        emit stdErr(error.toUtf8() + '\n');
        return;
    }

    const auto type = message["type"].toString();
    QStringList parts;
    if (type == "warning") parts.append("[warn]");
    for (const auto &arg: message["args"].toArray()) parts.append(text(arg.toObject()));
    const auto data = parts.join(' ').toUtf8() + '\n';
    if (type == "error" || type == "assert") emit stdErr(data);
    else emit stdOut(data);
}

void WebviewWidget::_resize() const {
    RECT bounds{};
    if (GetClientRect(reinterpret_cast<HWND>(m_host->internalWinId()), &bounds)) m_controller->put_Bounds(bounds);
}
