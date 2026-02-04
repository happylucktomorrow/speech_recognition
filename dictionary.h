#ifndef DICTIONARY_H
#define DICTIONARY_H

#include <QMap>
#include <QString>

class Dictionary {
public:
    Dictionary(const QString &fileName);
    QMap<QString, QString> load();

private:
    QString fileName;
};

#endif // DICTIONARY_H
