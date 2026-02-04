#ifndef PROPERNOUNCHECKER_H
#define PROPERNOUNCHECKER_H

#include <QString>
#include <QVector>
#include <QPair>

class ProperNounChecker {
public:
    ProperNounChecker(int minDuration, int maxDuration, int count);
    QVector<QPair<QString, QPair<int, int>>> generateIntervals(int totalAudioLength);

private:
    int minDuration;
    int maxDuration;
    int count;
};

#endif // PROPERNOUNCHECKER_H
