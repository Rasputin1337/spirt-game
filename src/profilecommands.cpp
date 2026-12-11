#include "profilecommands.h"
#include <QRegularExpression>

QString ProfileCommands::validateName(const QString &name)
{
    if (name.isEmpty() || name.size() > 24)
        return "Имя должно содержать от 1 до 24 символов.";
    static const QRegularExpression allowed("^[\\p{L}\\p{M}\\p{N} _-]+$");
    static const QRegularExpression meaningful("[\\p{L}\\p{N}]");
    if (!allowed.match(name).hasMatch() || !meaningful.match(name).hasMatch())
        return "В имени допустимы буквы, цифры, пробел, дефис и подчёркивание. Нужна хотя бы одна буква или цифра.";
    return {};
}

ProfileCommand ProfileCommands::parse(const QString &input)
{
    ProfileCommand result;
    if (input.size() > 256 || input.contains('\n') || input.contains('\r')) {
        result.error = "Введи одну команду в одной строке (до 256 символов).";
        return result;
    }
    const auto parts = input.trimmed().split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
    result.tokens.assign(parts.begin(), parts.end());
    if (result.tokens.empty()) { result.error = "Введи name Имя или profile."; return result; }
    const QString verb = result.tokens.front().toLower();
    if (verb == "profile") {
        if (result.tokens.size() != 1) result.error = "Команда profile не принимает аргументы.";
        else result.type = ProfileCommand::Type::ShowProfile;
    } else if (verb == "name") {
        result.name = parts.mid(1).join(' ').normalized(QString::NormalizationForm_C);
        result.error = validateName(result.name);
        if (result.error.isEmpty()) result.type = ProfileCommand::Type::SetName;
    } else result.error = "Неизвестная команда. Доступны name Имя и profile.";
    return result;
}
