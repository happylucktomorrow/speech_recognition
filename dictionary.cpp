#include "dictionary.h"
#include <QFile>
#include <QTextStream>
#include <QDebug>

Dictionary::Dictionary(const QString &fileName) : fileName(fileName) {}

QMap<QString, QString> Dictionary::load()
{
    QMap<QString, QString> map;
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qDebug() << "Cannot open file!";
        return map;
    }

    QTextStream in(&file);
    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();
        QStringList parts = line.split(",");
        if (parts.size() == 2) {
            map[parts[0].trimmed()] = parts[1].trimmed();
        }
    }

    file.close();
    return map;
}
