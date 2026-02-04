#ifndef TRANSCRIBER_H
#define TRANSCRIBER_H

#include <QString>

class Transcriber {
public:
    Transcriber(const QString &audioPath, const QString &modelPath);
    QString transcribe();

private:
    QString audioPath;
    QString modelPath;
};

#endif // TRANSCRIBER_H
