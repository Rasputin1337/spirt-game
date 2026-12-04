#pragma once

#include <QString>
#include <vector>

struct ProfileCommand {
    enum class Type { SetName, ShowProfile, Invalid };
    Type type = Type::Invalid;
    QString name;
    QString error;
    std::vector<QString> tokens;
};

class ProfileCommands {
public:
    static ProfileCommand parse(const QString &input);
    static QString validateName(const QString &name);
};
