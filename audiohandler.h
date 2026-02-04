#ifndef AUDIOHANDLER_H
#define AUDIOHANDLER_H

#include <QAudioRecorder>
#include <QFile>

class AudioHandler {
public:
    AudioHandler();
    void startRecording(const QString &fileName);
    void stopRecording();
    bool convertAnyAudioTo16BitMono16k(const QString &inputFile, const QString &outputFile) const;

private:
    QAudioRecorder *audioRecorder;
    QFile audioFile;
};

#endif // AUDIOHANDLER_H
