#include "progressstore.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTextStream>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QTemporaryDir directory;
    if (!directory.isValid()) return 1;
    const QString filePath = directory.path() + "/progress.json";
    ProgressStore store(filePath);
    QString error;
    if (!store.load(&error) || !store.complete(2, &error)) return 2;
    ProgressStore restored(filePath);
    if (!restored.load(&error) || !restored.isComplete(2) || restored.isComplete(3)) return 3;
    QFile file(store.path());
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) return 4;
    file.write("{\"version\":1,\"completed\":[99]}");
    file.close();
    if (restored.load(&error) || !restored.isComplete(2)) return 5;
    return 0;
}
