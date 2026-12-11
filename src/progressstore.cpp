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
#include <cmath>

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
    const double versionRaw = root.value("version").toDouble();
    const int version = int(versionRaw);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()
        || !root.value("version").isDouble() || versionRaw != version
        || (version != 1 && version != 2 && version != 3)
        || !root.value("completed").isArray()) {
        return fail("Файл профиля повреждён или имеет неизвестную версию. Исходный файл сохранён.");
    }
    QString parsedName = "Гость";
    if (version >= 2) {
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
    QHash<int, QVector<ProfileRecord>> parsedRecords;
    if (root.contains("records")) {
        const QJsonObject records = root.value("records").toObject();
        if (!root.value("records").isObject() || records.size() > 3) return fail("Файл профиля повреждён: неверный блок рекордов.");
        for (auto it = records.begin(); it != records.end(); ++it) {
            bool keyOk = false;
            const int level = it.key().toInt(&keyOk);
            if (!keyOk || level < kMinDifficulty || level > kMaxDifficulty || !it.value().isArray())
                return fail("Файл профиля повреждён: неверный блок рекордов.");
            QVector<ProfileRecord> entries;
            for (const QJsonValue &entry : it.value().toArray()) {
                const QJsonObject object = entry.toObject();
                if (!entry.isObject() || !object.value("name").isString()
                    || !object.value("ms").isDouble()
                    || !ProfileCommands::validateName(object.value("name").toString()).isEmpty()
                    || object.value("ms").toDouble() < 1
                    || object.value("ms").toDouble() != std::floor(object.value("ms").toDouble())
                    || entries.size() >= kMaxRecordCount) {
                    return fail("Файл профиля повреждён: неверная запись рекорда.");
                }
                entries.append({object.value("name").toString(), qint64(object.value("ms").toDouble())});
            }
            std::sort(entries.begin(), entries.end(), [](const ProfileRecord &a, const ProfileRecord &b) { return a.ms < b.ms; });
            parsedRecords.insert(level, entries);
        }
    }
    completed = parsed;
    name = parsedName;
    recordTimes = parsedRecords;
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
    QJsonObject records;
    for (auto it = recordTimes.cbegin(); it != recordTimes.cend(); ++it) {
        QJsonArray times;
        for (const ProfileRecord &record : it.value())
            times.append(QJsonObject{{"name", record.name}, {"ms", double(record.ms)}});
        records.insert(QString::number(it.key()), times);
    }
    QJsonObject object{{"version", 3}, {"playerName", name}, {"completed", numbers}, {"records", records}};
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
    if (level < kMinDifficulty || level > kMaxDifficulty) {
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

bool ProgressStore::addRecord(int level, qint64 ms, QString *error)
{
    if (error) error->clear();
    if (level < kMinDifficulty || level > kMaxDifficulty) {
        if (error) *error = "Неизвестная сложность.";
        return false;
    }
    if (ms < 1) {
        if (error) *error = "Время рекорда должно быть положительным.";
        return false;
    }
    if (!writable) return save(error);
    const QVector<ProfileRecord> previous = recordTimes.value(level);
    QVector<ProfileRecord> updated = previous;
    updated.append({name, ms});
    std::sort(updated.begin(), updated.end(), [](const ProfileRecord &a, const ProfileRecord &b) { return a.ms < b.ms; });
    if (updated.size() > kMaxRecordCount) updated.resize(kMaxRecordCount);
    recordTimes.insert(level, updated);
    if (save(error)) return true;
    if (previous.isEmpty()) recordTimes.remove(level);
    else recordTimes.insert(level, previous);
    return false;
}
