#include "host.h"
#include <QJsonDocument>
extern "C" char *casandra_request(const char *);
extern "C" void casandra_free(char *);
extern "C" int casandra_tick(qint64, bool);
QJsonObject request(QJsonObject command) {
    const auto bytes = QJsonDocument(command).toJson(QJsonDocument::Compact);
    char *reply = casandra_request(bytes.constData());
    auto result = QJsonDocument::fromJson(QByteArray(reply)).object();
    casandra_free(reply);
    return result;
}
