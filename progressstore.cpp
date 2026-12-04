#include "progressstore.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>
#include <algorithm>

QString ProgressStore::path() const
{
    if (!filePath.isEmpty()) return filePath;
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
        + "/puzzle-difficulty-progress.json";
}

bool ProgressStore::load(QString *error)
{
    QFile file(path());
    if (!file.exists()) { completed.clear(); return true; }
    if (!file.open(QIODevice::ReadOnly)) {
        if (error) *error = "Не удалось прочитать файл прогресса: " + file.errorString();
        return false;
    }
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    const QJsonObject root = doc.object();
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()
        || !root.value("version").isDouble() || root.value("version").toInt() != 1
        || !root.value("completed").isArray()) {
        if (error) *error = "Файл прогресса повреждён или имеет неизвестную версию";
        return false;
    }
    QSet<int> parsed;
    for (const QJsonValue &value : root.value("completed").toArray()) {
        if (!value.isDouble() || value.toInt() < 1 || value.toInt() > 3
            || value.toDouble() != value.toInt()) {
            if (error) *error = "Файл прогресса содержит неверный номер уровня";
            return false;
        }
        parsed.insert(value.toInt());
    }
    completed = parsed;
    return true;
}

bool ProgressStore::save(QString *error) const
{
    QFileInfo info(path());
    if (!QDir().mkpath(info.path())) {
        if (error) *error = "Не удалось создать каталог прогресса";
        return false;
    }
    QSaveFile file(path());
    if (!file.open(QIODevice::WriteOnly)) {
        if (error) *error = "Не удалось открыть файл прогресса: " + file.errorString();
        return false;
    }
    QList<int> sorted = completed.values();
    std::sort(sorted.begin(), sorted.end());
    QJsonArray numbers;
    for (int level : sorted) numbers.append(level);
    QJsonObject object{{"version", 1}, {"completed", numbers}};
    const QByteArray data = QJsonDocument(object).toJson();
    if (file.write(data) != data.size() || !file.commit()) {
        if (error) *error = "Не удалось сохранить прогресс: " + file.errorString();
        return false;
    }
    return true;
}

bool ProgressStore::complete(int level, QString *error)
{
    if (level < 1 || level > 3) return false;
    if (completed.contains(level)) return true;
    completed.insert(level);
    if (save(error)) return true;
    completed.remove(level);
    return false;
}
