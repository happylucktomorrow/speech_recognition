#include "propernounchecker.h"
#include <QDebug>
#include <cstdlib> // For rand() and srand()
#include <ctime>   // For time()

ProperNounChecker::ProperNounChecker(int minDuration, int maxDuration, int count)
    : minDuration(minDuration), maxDuration(maxDuration), count(count) {
    // Seed the random number generator
    srand(static_cast<unsigned int>(time(nullptr)));
}

QVector<QPair<QString, QPair<int, int>>> ProperNounChecker::generateIntervals(int totalAudioLength) {
    QVector<QPair<QString, QPair<int, int>>> intervals;
    if (totalAudioLength < maxDuration) return intervals;

    while (intervals.size() < count) {
        int start = rand() % (totalAudioLength - maxDuration);
        int duration = minDuration + (rand() % (maxDuration - minDuration));
        int end = start + duration;

        // Check for overlap
        bool overlap = false;
        for (const auto &interval : intervals) {
            if ((start < interval.second.second && end > interval.second.first)) {
                overlap = true;
                break;
            }
        }

        if (!overlap) {
            intervals.append(QPair<QString, QPair<int,int>>("...", QPair<int,int>(start, end)));
        }
    }

    return intervals;
}
