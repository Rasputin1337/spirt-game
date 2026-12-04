#include "profilecommands.h"
#include <QCoreApplication>
#include <QTextStream>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    const auto name = ProfileCommands::parse("  NaMe\tАлексей   Смирнов  ");
    if (name.type != ProfileCommand::Type::SetName || name.name != "Алексей Смирнов" || name.tokens.size() != 3) return 1;
    if (ProfileCommands::parse("profile").type != ProfileCommand::Type::ShowProfile) return 2;
    const QStringList invalid{"", " ", "name", "name ---", "name Алексей!", "name <script>",
        "profile extra", "unknown", "name Алексей\nprofile", QString(257, 'a'), "name " + QString(25, 'a')};
    for (const QString &input : invalid) {
        const auto command = ProfileCommands::parse(input);
        if (command.type != ProfileCommand::Type::Invalid || command.error.isEmpty()) return 3;
    }
    for (const QString &input : {QString("name Анна-Мария"), QString("name Player_42"), QString("name 李明")})
        if (ProfileCommands::parse(input).type != ProfileCommand::Type::SetName) return 4;
    QTextStream(stdout) << "Profile commands: tokenization, syntax, Unicode names and invalid input checked." << Qt::endl;
    return 0;
}
