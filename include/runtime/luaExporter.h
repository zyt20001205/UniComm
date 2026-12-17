#ifndef UNICOMM_LUAEXPORTER_H
#define UNICOMM_LUAEXPORTER_H

#include <QFuture>

class LuaExporter final {
public:
    [[nodiscard]] static QFuture<bool> declarations(const QUrl &documentUrl);
};

#endif //UNICOMM_LUAEXPORTER_H
