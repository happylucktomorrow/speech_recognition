#include "transcriber.h"
#include <QProcess>
#include <QFile>
#include <QDir>

Transcriber::Transcriber(const QString &audioPath, const QString &modelPath)
    : audioPath(audioPath), modelPath(modelPath)
{
}

QString Transcriber::transcribe()
{
    QString exePath = QDir::currentPath() + "/lib/vosk-stt.exe";
    if (!QFile::exists(exePath)) {
        return "vosk-stt.exe not found in lib folder";
    }

    QStringList arguments;
    arguments << audioPath << modelPath;

    QProcess transcriberProcess;
    transcriberProcess.setProcessChannelMode(QProcess::MergedChannels);
    transcriberProcess.start(exePath, arguments);

    if (!transcriberProcess.waitForStarted()) {
        return "Failed to start process.";
    }

    transcriberProcess.waitForFinished(-1);
    QByteArray rawOutput = transcriberProcess.readAllStandardOutput();
    return QString::fromUtf8(rawOutput);
}
