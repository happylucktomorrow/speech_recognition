#ifndef AUDIOSEGMENTER_H
#define AUDIOSEGMENTER_H

#include <QString>
#include <QVector>
#include <QPair>
#include <QFile>
#include "propernounchecker.h"

class AudioSegmenter {
public:
    explicit AudioSegmenter(const QString &audioFilePath);

    // Returns total audio length in milliseconds
    qint64 getTotalLengthMs() const;

    // Intervals are in milliseconds: <startMs, endMs>
    void cutAudioSegments(const QVector<QPair<int, int>> &intervalsMs);

    // Print audio info
    void printAudioInfo() const;

    // Remove generated segment files
    void cleanup();

    QVector<QString> segmentFiles;

private:
    QString audioFilePath;
};

#endif // AUDIOSEGMENTER_H
