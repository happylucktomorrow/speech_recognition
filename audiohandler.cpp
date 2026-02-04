#include "audiohandler.h"
#include <QDebug>
#include <QUrl>
#include <QAudioDecoder>
#include <QAudioBuffer>
#include <QFile>
#include <QByteArray>
#include <QDebug>
#include <QEventLoop>

AudioHandler::AudioHandler()
    : audioRecorder(new QAudioRecorder())
{
}

void AudioHandler::startRecording(const QString &fileName)
{
    audioFile.setFileName(fileName);
    audioRecorder->setOutputLocation(QUrl::fromLocalFile(audioFile.fileName()));
    audioRecorder->record();
    qDebug() << "Recording started";
}

void AudioHandler::stopRecording()
{
    audioRecorder->stop();
    audioFile.close();
    qDebug() << "Recording stopped";
}

bool AudioHandler::convertAnyAudioTo16BitMono16k(const QString &inputFile, const QString &outputFile) const
{
//    QStringList services = QMediaServiceProviderFactory::instance()->availableServices("org.qt-project.qt.audiodecode");
//    qDebug() << "Available audio decode services:" << services;

    QAudioDecoder decoder;
    decoder.setSourceFilename(inputFile);

    QByteArray rawData;
    QAudioFormat format;

    QEventLoop loop;
    QObject::connect(&decoder, &QAudioDecoder::bufferReady, [&]() {
        QAudioBuffer buffer = decoder.read();
        format = buffer.format();
        const char* ptr = buffer.constData<char>();
        int bytes = buffer.byteCount();
        rawData.append(ptr, bytes);
    });

    QObject::connect(&decoder, &QAudioDecoder::finished, [&]() {
        loop.quit();
    });

    decoder.start();
    loop.exec(); // wait until decoding finished

    if (rawData.isEmpty()) {
        qWarning() << "Failed to decode audio";
        return false;
    }

    qDebug() << "Decoded audio:"
             << "Sample rate:" << format.sampleRate()
             << "Channels:" << format.channelCount()
             << "Sample size:" << format.sampleSize()
             << "Codec:" << format.codec();

    // Convert to mono if needed
    QByteArray monoData;
    int bytesPerSample = format.sampleSize() / 8;
    int channelCount = format.channelCount();
    int totalSamples = rawData.size() / (bytesPerSample * channelCount);
    const char* ptr = rawData.constData();
    monoData.resize(totalSamples * 2); // 16-bit output
    qint16* outPtr = reinterpret_cast<qint16*>(monoData.data());

    for (int i = 0; i < totalSamples; ++i) {
        qint16 sample = 0;
        if (bytesPerSample == 2) {
            if (channelCount == 1) {
                sample = *reinterpret_cast<const qint16*>(ptr);
                ptr += 2;
            } else {
                qint16 sum = 0;
                for (int ch = 0; ch < channelCount; ++ch) {
                    sum += *reinterpret_cast<const qint16*>(ptr);
                    ptr += 2;
                }
                sample = sum / channelCount;
            }
        } else if (bytesPerSample == 1) {
            if (channelCount == 1) {
                sample = (static_cast<qint8>(*ptr) << 8);
                ptr += 1;
            } else {
                int sum = 0;
                for (int ch = 0; ch < channelCount; ++ch) {
                    sum += (static_cast<qint8>(*ptr) << 8);
                    ptr += 1;
                }
                sample = sum / channelCount;
            }
        }
        outPtr[i] = sample;
    }

    // TODO: resample to 16kHz if needed (nearest neighbor for simplicity)
    int inputRate = format.sampleRate();
    QByteArray finalData;
    if (inputRate != 16000) {
        int newSamples = monoData.size()/2 * 16000 / inputRate;
        finalData.resize(newSamples*2);
        qint16* src = reinterpret_cast<qint16*>(monoData.data());
        qint16* dst = reinterpret_cast<qint16*>(finalData.data());
        for (int i = 0; i < newSamples; ++i) {
            int idx = i * inputRate / 16000;
            if (idx >= monoData.size()/2) idx = monoData.size()/2 - 1;
            dst[i] = src[idx];
        }
    } else {
        finalData = monoData;
    }

    // Write WAV
    struct WavHeader {
        char riff[4];
        quint32 fileSize;
        char wave[4];
        char fmt[4];
        quint32 fmtSize;
        quint16 audioFormat;
        quint16 numChannels;
        quint32 sampleRate;
        quint32 byteRate;
        quint16 blockAlign;
        quint16 bitsPerSample;
        char data[4];
        quint32 dataSize;
    } header;

    memcpy(header.riff,"RIFF",4);
    memcpy(header.wave,"WAVE",4);
    memcpy(header.fmt,"fmt ",4);
    header.fmtSize = 16;
    header.audioFormat = 1;
    header.numChannels = 1;
    header.sampleRate = 16000;
    header.bitsPerSample = 16;
    header.byteRate = 16000*1*2;
    header.blockAlign = 2;
    memcpy(header.data,"data",4);
    header.dataSize = finalData.size();
    header.fileSize = sizeof(header) - 8 + finalData.size();

    QFile out(outputFile);
    if (!out.open(QIODevice::WriteOnly)) {
        qWarning() << "Cannot open output file:" << outputFile;
        return false;
    }
    out.write(reinterpret_cast<char*>(&header), sizeof(header));
    out.write(finalData);
    out.close();

    qDebug() << "Converted audio saved to" << outputFile;
    return true;
}
