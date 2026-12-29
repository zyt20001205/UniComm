#include "api/io.h"

#include <fcntl.h>
#include <io.h>
#include <QImage>
#include <QVariant>
#include <sol/object.hpp>
#include <sol/variadic_args.hpp>
#include <windows.h>

#include "globals.h"
#include "runtime/luaInterpreter.h"
#include "util/uniCast.h"

IO *IO::bind(LuaInterpreter *interpreter) {
    auto &lua = interpreter->luaGet();
    auto *obj = new IO(interpreter);
    lua.set_function("print", &IO::print, obj);
    auto io = lua["io"].get<sol::table>();
    io.set_function("image", &IO::image, obj);
    return obj;
}

IO::IO(LuaInterpreter *interpreter)
    : QObject(interpreter) {
    connect(this, &IO::writeTerminal, interpreter, &LuaInterpreter::writeTerminal, Qt::DirectConnection);
}

IO::~IO() {
    finish();
    handleClose(m_inputWrite);
    if (m_stdin) {
        fclose(static_cast<FILE *>(m_stdin));
        m_stdin = nullptr;
    }
}

void IO::redirect(lua_State *L) {
    HANDLE inputRead{};
    HANDLE inputWrite{};
    HANDLE stdoutRead{};
    HANDLE stdoutWrite{};
    HANDLE stderrRead{};
    HANDLE stderrWrite{};
    if (!CreatePipe(&inputRead, &inputWrite, nullptr, 0)) throw sol::error("create stdin pipe failed");
    if (!CreatePipe(&stdoutRead, &stdoutWrite, nullptr, 0)) {
        CloseHandle(inputRead);
        CloseHandle(inputWrite);
        throw sol::error("create stdout pipe failed");
    }
    if (!CreatePipe(&stderrRead, &stderrWrite, nullptr, 0)) {
        CloseHandle(inputRead);
        CloseHandle(inputWrite);
        CloseHandle(stdoutRead);
        CloseHandle(stdoutWrite);
        throw sol::error("create stderr pipe failed");
    }

    void *stdinHandle = inputRead;
    void *stdoutHandle = stdoutWrite;
    void *stderrHandle = stderrWrite;
    auto *stdinFile = fileOpen(stdinHandle, _O_RDONLY | _O_TEXT, "r");
    auto *stdoutFile = fileOpen(stdoutHandle, _O_WRONLY | _O_TEXT, "w");
    auto *stderrFile = fileOpen(stderrHandle, _O_WRONLY | _O_TEXT, "w");
    handleClose(stdinHandle);
    handleClose(stdoutHandle);
    handleClose(stderrHandle);
    if (!stdinFile || !stdoutFile || !stderrFile) {
        if (stdinFile) fclose(stdinFile);
        if (stdoutFile) fclose(stdoutFile);
        if (stderrFile) fclose(stderrFile);
        CloseHandle(inputWrite);
        CloseHandle(stdoutRead);
        CloseHandle(stderrRead);
        throw sol::error("open standard stream failed");
    }

    lua_getglobal(L, "io");
    lua_getfield(L, -1, "stdin");
    auto *stdinStream = static_cast<luaL_Stream *>(luaL_testudata(L, -1, LUA_FILEHANDLE));
    lua_pop(L, 1);
    lua_getfield(L, -1, "stdout");
    auto *stdoutStream = static_cast<luaL_Stream *>(luaL_testudata(L, -1, LUA_FILEHANDLE));
    lua_pop(L, 1);
    lua_getfield(L, -1, "stderr");
    auto *stderrStream = static_cast<luaL_Stream *>(luaL_testudata(L, -1, LUA_FILEHANDLE));
    lua_pop(L, 1);
    lua_pop(L, 1);
    if (!stdinStream || !stdoutStream || !stderrStream) {
        fclose(stdinFile);
        fclose(stdoutFile);
        fclose(stderrFile);
        CloseHandle(inputWrite);
        CloseHandle(stdoutRead);
        CloseHandle(stderrRead);
        throw sol::error("standard stream is unavailable");
    }

    stdinStream->f = stdinFile;
    stdoutStream->f = stdoutFile;
    stderrStream->f = stderrFile;
    m_inputWrite = inputWrite;
    m_stdoutRead = stdoutRead;
    m_stderrRead = stderrRead;
    m_stdin = stdinFile;
    m_stdout = stdoutFile;
    m_stderr = stderrFile;
    const auto threadId = thread()->objectName();
    m_stdoutThread = QThread::create([this, threadId] {
        char buffer[4096]{};
        DWORD read{};
        while (ReadFile(m_stdoutRead, buffer, sizeof(buffer), &read, nullptr) && read > 0) {
            const QByteArray data(buffer, static_cast<qsizetype>(read));
            append(Stream::Output, data);
            emit writeTerminal(threadId, data);
        }
    });
    m_stderrThread = QThread::create([this, threadId] {
        char buffer[4096]{};
        DWORD read{};
        while (ReadFile(m_stderrRead, buffer, sizeof(buffer), &read, nullptr) && read > 0) {
            const QByteArray data(buffer, static_cast<qsizetype>(read));
            append(Stream::Error, data);
            emit writeTerminal(threadId, data);
        }
    });
    m_stdoutThread->start();
    m_stderrThread->start();

    pathCast(L, "io", "open", 1);
    pathCast(L, "io", "input", 1);
    pathCast(L, "io", "output", 1);
    pathCast(L, "io", "lines", 1);
    pathCast(L, "os", "remove", 1);
    pathCast(L, "os", "rename", 2);
}

QJsonObject IO::finish() {
    if (m_stdout) {
        fclose(static_cast<FILE *>(m_stdout));
        m_stdout = nullptr;
    }
    if (m_stderr) {
        fclose(static_cast<FILE *>(m_stderr));
        m_stderr = nullptr;
    }
    if (m_stdoutThread) {
        m_stdoutThread->wait();
        delete m_stdoutThread;
        m_stdoutThread = nullptr;
    }
    if (m_stderrThread) {
        m_stderrThread->wait();
        delete m_stderrThread;
        m_stderrThread = nullptr;
    }
    handleClose(m_stdoutRead);
    handleClose(m_stderrRead);
    const QMutexLocker locker(&m_mutex);
    return {
        {"output", QString::fromUtf8(m_output.output)},
        {"err", QString::fromUtf8(m_output.error)},
        {"truncated", m_output.truncated}
    };
}

void IO::stdIn(const QByteArray &data) const {
    if (!m_inputWrite || data.isEmpty()) return;
    DWORD written{};
    WriteFile(m_inputWrite, data.constData(), data.size(), &written, nullptr);
}

void IO::stdOut(const QByteArray &data) const {
    auto *file = static_cast<FILE *>(m_stdout);
    if (!file || fwrite(data.constData(), 1, static_cast<size_t>(data.size()), file) != static_cast<size_t>(data.size()))
        throw sol::error("stdout write failed");
}

void IO::stdErr(const QByteArray &data) const {
    auto *file = static_cast<FILE *>(m_stderr);
    if (!file || fwrite(data.constData(), 1, static_cast<size_t>(data.size()), file) != static_cast<size_t>(data.size()))
        throw sol::error("stderr write failed");
}

void IO::print(const sol::variadic_args &args) const {
    QByteArray data{};
    std::function<void(const QVariant &, int)> printing = [&](const QVariant &value, const int depth) {
        if (const auto *list = get_if<QVariantList>(&value)) {
            data.append('[');
            for (const auto &item: *list) {
                data.append('\n').append(QByteArray((depth + 1) * 4, ' '));
                printing(item, depth + 1);
            }
            if (!list->isEmpty()) data.append('\n').append(QByteArray(depth * 4, ' '));
            data.append(']');
        } else if (const auto *map = get_if<QVariantMap>(&value)) {
            data.append('{');
            for (const auto &[key, item]: map->asKeyValueRange()) {
                data.append('\n').append(QByteArray((depth + 1) * 4, ' '));
                data.append(key.toUtf8());
                data.append(": ");
                printing(item, depth + 1);
            }
            if (!map->isEmpty()) data.append('\n').append(QByteArray(depth * 4, ' '));
            data.append('}');
        } else data.append(value.toString().toUtf8());
    };

    bool first = true;
    for (const auto &arg: uni_cast<QVariantList>(args)) {
        if (!first) data.append('\t');
        printing(arg, 0);
        first = false;
    }
    data.append('\n');
    stdOut(data);
}

void IO::image(const std::string &data, const std::optional<int> cols, const std::optional<int> rows) const {
    if ((cols && *cols <= 0) || (rows && *rows <= 0)) throw sol::error("image dimensions must be positive");
    const auto image = QImage::fromData(QByteArrayView(data)).convertToFormat(QImage::Format_RGBA8888);
    if (image.isNull()) throw sol::error("failed to decode image");

    QByteArray header = "\x1b_Ga=T,f=32,q=2,s=" + QByteArray::number(image.width()) + ",v=" + QByteArray::number(image.height());
    if (cols) header += ",c=" + QByteArray::number(*cols);
    if (rows) header += ",r=" + QByteArray::number(*rows);

    // Kitty allows 4096 Base64 characters per chunk. Only the first carries image metadata.
    constexpr qsizetype chunkSize = 4096 / 4 * 3;
    const auto *pixels = reinterpret_cast<const char *>(image.constBits());
    const auto size = image.sizeInBytes();
    for (qsizetype offset = 0; offset < size; offset += chunkSize) {
        const auto length = qMin(chunkSize, size - offset);
        QByteArray chunk = offset == 0 ? header : QByteArray("\x1b_Gq=2");
        chunk += offset + length < size ? ",m=1;" : ",m=0;";
        chunk += QByteArray::fromRawData(pixels + offset, length).toBase64();
        chunk += "\x1b\\";
        stdOut(chunk);
    }
}

// private
void IO::append(const Stream stream, const QByteArray &data) {
    const QMutexLocker locker(&m_mutex);
    auto &buffer = stream == Stream::Output ? m_output.output : m_output.error;
    const auto available = MaxStreamSize - buffer.size();
    if (available <= 0) {
        m_output.truncated = true;
        return;
    }
    const auto length = qMin(available, data.size());
    buffer.append(data.first(length));
    if (length < data.size()) m_output.truncated = true;
}

std::FILE *IO::fileOpen(void *&handle, const int flags, const char *mode) {
    const auto descriptor = _open_osfhandle(reinterpret_cast<std::intptr_t>(handle), flags);
    if (descriptor == -1) return nullptr;
    handle = nullptr;
    auto *file = _fdopen(descriptor, mode);
    if (!file) {
        _close(descriptor);
        return nullptr;
    }
    setvbuf(file, nullptr, _IONBF, 0);
    return file;
}

void IO::handleClose(void *&handle) {
    if (!handle) return;
    CloseHandle(handle);
    handle = nullptr;
}

void IO::pathCast(lua_State *L, const char *library, const char *function, const int pathCount) {
    lua_getglobal(L, library);
    lua_getfield(L, -1, function);
    lua_pushinteger(L, pathCount);
    lua_pushcclosure(L, [](lua_State *L) -> int {
        const int arguments = lua_gettop(L);
        const int pathCount = static_cast<int>(lua_tointeger(L, lua_upvalueindex(2)));
        for (int i = 1; i <= pathCount && i <= arguments; ++i) {
            if (lua_type(L, i) != LUA_TSTRING) continue;
            size_t size{};
            const char *path = lua_tolstring(L, i, &size);
            const auto documentUrl = uni_cast<QUrl>(LPath(QString::fromUtf8(path, static_cast<qsizetype>(size))));
            const auto resolved = documentUrl.toLocalFile().toUtf8();
            lua_pushlstring(L, resolved.constData(), static_cast<size_t>(resolved.size()));
            lua_replace(L, i);
        }

        lua_pushvalue(L, lua_upvalueindex(1));
        lua_insert(L, 1);
        lua_call(L, arguments, LUA_MULTRET);
        return lua_gettop(L);
    }, 2);
    lua_setfield(L, -2, function);
    lua_pop(L, 1);
}
