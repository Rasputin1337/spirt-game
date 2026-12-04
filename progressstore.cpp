#include "progressstore.h"
#include "profilecommands.h"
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
    if (error) error->clear();
    const auto fail = [&](const QString &message) {
        writable = false;
        if (error) *error = message;
        return false;
    };
    QFile file(path());
    if (!file.exists()) { completed.clear(); name = "Гость"; writable = true; return true; }
    if (!file.open(QIODevice::ReadOnly)) {
        return fail("Не удалось прочитать профиль: " + file.errorString());
    }
    if (file.size() > 65536) return fail("Файл профиля слишком большой (допустимо до 64 КБ).");
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    const QJsonObject root = doc.object();
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()
        || !root.value("version").isDouble()
        || (root.value("version").toDouble() != 1 && root.value("version").toDouble() != 2)
        || !root.value("completed").isArray()) {
        return fail("Файл профиля повреждён или имеет неизвестную версию. Исходный файл сохранён.");
    }
    QString parsedName = "Гость";
    if (root.value("version").toInt() == 2) {
        if (!root.value("playerName").isString()) return fail("В файле профиля отсутствует имя игрока.");
        parsedName = root.value("playerName").toString();
        if (!ProfileCommands::validateName(parsedName).isEmpty()) return fail("В файле профиля недопустимое имя игрока.");
    }
    QSet<int> parsed;
    for (const QJsonValue &value : root.value("completed").toArray()) {
        if (!value.isDouble() || value.toInt() < 1 || value.toInt() > 3
            || value.toDouble() != value.toInt()) {
            return fail("Файл профиля содержит неверную сложность.");
        }
        parsed.insert(value.toInt());
    }
    completed = parsed;
    name = parsedName;
    writable = true;
    return true;
}

bool ProgressStore::save(QString *error) const
{
    if (error) error->clear();
    if (!writable) {
        if (error) *error = "Профиль не загружен. Исправь файл и нажми «Повторить загрузку». Запись отключена, чтобы сохранить исходные данные.";
        return false;
    }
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
    QJsonObject object{{"version", 2}, {"playerName", name}, {"completed", numbers}};
    const QByteArray data = QJsonDocument(object).toJson();
    if (file.write(data) != data.size() || !file.commit()) {
        if (error) *error = "Не удалось сохранить прогресс: " + file.errorString();
        return false;
    }
    return true;
}

bool ProgressStore::complete(int level, QString *error)
{
    if (error) error->clear();
    if (level < 1 || level > 3) {
        if (error) *error = "Неизвестная сложность.";
        return false;
    }
    if (!writable) return save(error);
    if (completed.contains(level)) return true;
    completed.insert(level);
    if (save(error)) return true;
    completed.remove(level);
    return false;
}

bool ProgressStore::setPlayerName(const QString &value, QString *error)
{
    if (error) error->clear();
    const QString problem = ProfileCommands::validateName(value);
    if (!problem.isEmpty()) { if (error) *error = problem; return false; }
    const QString previous = name;
    name = value;
    if (save(error)) return true;
    name = previous;
    return false;
}
