#include "audiosegmenter.h"
#include <QFile>
#include <QDebug>

#pragma pack(push, 1)
struct WavHeader {
    char riff[4];        // "RIFF"
    quint32 fileSize;
    char wave[4];        // "WAVE"
    char fmt[4];         // "fmt "
    quint32 fmtSize;     // 16
    quint16 audioFormat; // 1 = PCM
    quint16 numChannels;
    quint32 sampleRate;
    quint32 byteRate;
    quint16 blockAlign;
    quint16 bitsPerSample;
    char data[4];        // "data"
    quint32 dataSize;
};
#pragma pack(pop)

AudioSegmenter::AudioSegmenter(const QString &audioFilePath)
    : audioFilePath(audioFilePath) {}

void AudioSegmenter::printAudioInfo() const
{
    QFile file(audioFilePath);
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "Failed to open audio file";
        return;
    }

    qDebug() << "==== WAV DEBUG INFO ====";
    qDebug() << "File:" << audioFilePath;
    qDebug() << "File size:" << file.size() << "bytes";

    // RIFF header
    char riffId[4];
    quint32 riffSize;
    char waveId[4];

    file.read(riffId, 4);
    file.read(reinterpret_cast<char*>(&riffSize), 4);
    file.read(waveId, 4);

    qDebug() << "RIFF ID:" << QByteArray(riffId, 4);
    qDebug() << "RIFF size:" << riffSize;
    qDebug() << "WAVE ID:" << QByteArray(waveId, 4);

    // Walk through chunks
    while (!file.atEnd()) {
        char chunkId[4];
        quint32 chunkSize;

        if (file.read(chunkId, 4) != 4)
            break;

        if (file.read(reinterpret_cast<char*>(&chunkSize), 4) != 4)
            break;

        qDebug() << "Chunk:" << QByteArray(chunkId, 4)
                 << "Size:" << chunkSize;

        if (memcmp(chunkId, "fmt ", 4) == 0) {
            quint16 audioFormat;
            quint16 channels;
            quint32 sampleRate;
            quint32 byteRate;
            quint16 blockAlign;
            quint16 bitsPerSample;

            file.read(reinterpret_cast<char*>(&audioFormat), 2);
            file.read(reinterpret_cast<char*>(&channels), 2);
            file.read(reinterpret_cast<char*>(&sampleRate), 4);
            file.read(reinterpret_cast<char*>(&byteRate), 4);
            file.read(reinterpret_cast<char*>(&blockAlign), 2);
            file.read(reinterpret_cast<char*>(&bitsPerSample), 2);

            qDebug() << "  Audio format:" << audioFormat << "(1 = PCM)";
            qDebug() << "  Channels:" << channels;
            qDebug() << "  Sample rate:" << sampleRate;
            qDebug() << "  Byte rate:" << byteRate;
            qDebug() << "  Block align:" << blockAlign;
            qDebug() << "  Bits per sample:" << bitsPerSample;

            file.seek(file.pos() + (chunkSize - 16));
        }
        else if (memcmp(chunkId, "data", 4) == 0) {
            qDebug() << "  Audio data size:" << chunkSize << "bytes";

            qint64 durationMs =
                (chunkSize * 1000LL) /
                (static_cast<qint64>(chunkSize > 0 ? 1 : 1));

            file.seek(file.pos() + chunkSize);
        }
        else {
            // Skip unknown chunk
            file.seek(file.pos() + chunkSize);
        }
    }

    qDebug() << "========================";
    file.close();
}

qint64 AudioSegmenter::getTotalLengthMs() const {
    QFile file(audioFilePath);
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "Failed to open audio file";
        return 0;
    }

    // Read RIFF header
    char riff[12];
    file.read(riff, 12);

    quint16 audioFormat = 0;
    quint16 numChannels = 0;
    quint32 sampleRate = 0;
    quint16 bitsPerSample = 0;
    quint32 dataSize = 0;

    // Walk chunks
    while (!file.atEnd()) {
        char chunkId[4];
        quint32 chunkSize;

        file.read(chunkId, 4);
        file.read(reinterpret_cast<char*>(&chunkSize), 4);

        if (memcmp(chunkId, "fmt ", 4) == 0) {
            file.read(reinterpret_cast<char*>(&audioFormat), 2);
            file.read(reinterpret_cast<char*>(&numChannels), 2);
            file.read(reinterpret_cast<char*>(&sampleRate), 4);
            file.seek(file.pos() + 6); // skip byteRate + blockAlign
            file.read(reinterpret_cast<char*>(&bitsPerSample), 2);
            file.seek(file.pos() + (chunkSize - 16));
        }
        else if (memcmp(chunkId, "data", 4) == 0) {
            dataSize = chunkSize;
            break;
        }
        else {
            file.seek(file.pos() + chunkSize);
        }
    }

    if (audioFormat != 1 || numChannels != 1 || bitsPerSample != 16) {
        qWarning() << "Unsupported WAV format";
        return 0;
    }

    const int bytesPerSample = bitsPerSample / 8;
    const qint64 bytesPerMs =
        (static_cast<qint64>(sampleRate) * numChannels * bytesPerSample) / 1000;

    if (bytesPerMs == 0) {
        qWarning() << "Invalid bytesPerMs";
        return 0;
    }

    return dataSize / bytesPerMs;
}

void AudioSegmenter::cutAudioSegments(const QVector<QPair<int, int>> &intervalsMs) {
    QFile input(audioFilePath);
    if (!input.open(QIODevice::ReadOnly)) {
        qWarning() << "Failed to open input audio";
        return;
    }

    qDebug() << "Opening WAV file:" << audioFilePath;

    // Skip RIFF header (12 bytes)
    if (input.seek(0) == false) return;
    char riff[4], wave[4];
    quint32 riffSize;
    input.read(riff, 4);
    input.read(reinterpret_cast<char*>(&riffSize), 4);
    input.read(wave, 4);

    qDebug() << "RIFF ID:" << QByteArray(riff,4) << ", RIFF size:" << riffSize
             << ", WAVE ID:" << QByteArray(wave,4);

    quint16 audioFormat = 0;
    quint16 numChannels = 0;
    quint32 sampleRate = 0;
    quint16 bitsPerSample = 0;
    quint32 dataSize = 0;
    qint64 dataPos = 0;

    // Walk chunks
    while (!input.atEnd()) {
        char chunkId[4];
        quint32 chunkSize = 0;
        if (input.read(chunkId, 4) != 4) break;
        if (input.read(reinterpret_cast<char*>(&chunkSize), 4) != 4) break;

        qDebug() << "Chunk:" << QByteArray(chunkId,4) << "Size:" << chunkSize;

        if (memcmp(chunkId, "fmt ", 4) == 0) {
            // Read fmt chunk
            input.read(reinterpret_cast<char*>(&audioFormat), 2);
            input.read(reinterpret_cast<char*>(&numChannels), 2);
            input.read(reinterpret_cast<char*>(&sampleRate), 4);
            quint32 byteRate; input.read(reinterpret_cast<char*>(&byteRate), 4);
            quint16 blockAlign; input.read(reinterpret_cast<char*>(&blockAlign),2);
            input.read(reinterpret_cast<char*>(&bitsPerSample), 2);

            // Skip any extra bytes in fmt chunk
            if (chunkSize > 16) input.seek(input.pos() + (chunkSize - 16));

            qDebug() << "Audio format:" << audioFormat
                     << "Channels:" << numChannels
                     << "Sample rate:" << sampleRate
                     << "Bits per sample:" << bitsPerSample;
        }
        else if (memcmp(chunkId, "data", 4) == 0) {
            dataSize = chunkSize;
            dataPos = input.pos();
            qDebug() << "Found data chunk at pos:" << dataPos
                     << "Data size:" << dataSize;
            break;
        }
        else {
            // Skip unknown chunk
            input.seek(input.pos() + chunkSize);
        }
    }

    if (audioFormat != 1 || numChannels != 1 || bitsPerSample != 16) {
        qWarning() << "Unsupported WAV format";
        return;
    }

    const int bytesPerSample = bitsPerSample / 8;
    const qint64 bytesPerMs =
        (static_cast<qint64>(sampleRate) * numChannels * bytesPerSample) / 1000;

    if (bytesPerMs == 0) {
        qWarning() << "Invalid bytesPerMs calculation";
        return;
    }

    const qint64 totalLengthMs = dataSize / bytesPerMs;

    qDebug() << "Bytes per ms:" << bytesPerMs << ", Total length (ms):" << totalLengthMs;

    // Now cut segments
    for (const auto &interval : intervalsMs) {
        int startMs = qMax(0, interval.first);
        int endMs   = qMin(interval.second, static_cast<int>(totalLengthMs));

        if (startMs >= endMs) {
            qWarning() << "Skipping invalid interval:" << interval;
            continue;
        }

        qint64 startByte  = startMs * bytesPerMs;
        qint64 lengthByte = (endMs - startMs) * bytesPerMs;

        input.seek(dataPos + startByte);
        QByteArray audioData = input.read(lengthByte);

        // Prepare WAV header for output
        WavHeader outHeader;
        memcpy(outHeader.riff,"RIFF",4);
        outHeader.fileSize = sizeof(WavHeader)-8 + audioData.size();
        memcpy(outHeader.wave,"WAVE",4);
        memcpy(outHeader.fmt,"fmt ",4);
        outHeader.fmtSize = 16;
        outHeader.audioFormat = audioFormat;
        outHeader.numChannels = numChannels;
        outHeader.sampleRate = sampleRate;
        outHeader.byteRate = sampleRate * numChannels * bytesPerSample;
        outHeader.blockAlign = numChannels * bytesPerSample;
        outHeader.bitsPerSample = bitsPerSample;
        memcpy(outHeader.data,"data",4);
        outHeader.dataSize = audioData.size();

        QString outName = QString("segment_%1_%2.wav").arg(startMs).arg(endMs);
        QFile out(outName);
        if (!out.open(QIODevice::WriteOnly)) {
            qWarning() << "Failed to create output file:" << outName;
            continue;
        }

        out.write(reinterpret_cast<char*>(&outHeader), sizeof(WavHeader));
        out.write(audioData);
        out.close();

        segmentFiles.append(outName);
        qDebug() << "Created segment:" << outName;
    }

    input.close();
}

void AudioSegmenter::cleanup() {
    for (const QString &file : segmentFiles) {
        QFile::remove(file);
        qDebug() << "Removed temporary file:" << file;
    }
    segmentFiles.clear();
}
