#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "audiohandler.h"
#include "transcriber.h"
#include "propernounchecker.h"
#include "audiosegmenter.h"

#include <QDebug>
#include <QFileDialog>
#include <QMessageBox>

MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::MainWindow),
    audioRecorder(new QAudioRecorder(this))
{
    ui->setupUi(this);
    this->setFixedSize(560, 400);
    ui->pushButton_start->setEnabled(true);
    ui->pushButton_stop->setEnabled(false);

    audioFile.setFileName("record.wav");
    audioRecorder->setOutputLocation(QUrl::fromLocalFile(audioFile.fileName()));
    audioRecorder->setAudioInput(audioRecorder->defaultAudioInput());

    connect(ui->pushButton_start, &QPushButton::clicked, this, &MainWindow::startRecording);
    connect(ui->pushButton_stop, &QPushButton::clicked, this, &MainWindow::stopRecording);
    connect(ui->pushButton_browseAudio, &QPushButton::clicked, this, &MainWindow::browseAudioPath);
    connect(ui->pushButton_browseModel, &QPushButton::clicked, this, &MainWindow::browseModelPath);
    connect(ui->pushButton_transcribe, &QPushButton::clicked, this, &MainWindow::runTranscriber);
}

MainWindow::~MainWindow()
{
    delete audioRecorder;
    delete ui;
}

void MainWindow::startRecording()
{
    if (!audioFile.open(QIODevice::WriteOnly)) {
        qDebug() << "Cannot open file";
        return;
    }

    audioRecorder->record();
    ui->pushButton_start->setEnabled(false);
    ui->pushButton_stop->setEnabled(true);
    qDebug() << "Recording started";
}

void MainWindow::stopRecording()
{
    audioRecorder->stop();
    audioFile.close();
    ui->pushButton_start->setEnabled(true);
    ui->pushButton_stop->setEnabled(false);
    qDebug() << "Recording stopped";
}

void MainWindow::browseAudioPath()
{
    QString path = QFileDialog::getOpenFileName(this, tr("Select Audio File"), "", tr("Audio Files (*.wav);;All Files (*.*)"));
    if (!path.isEmpty()) {
        audioPath = path;
        ui->lineEdit_audioPath->setText(audioPath);
    }
}

void MainWindow::browseModelPath()
{
    QString dir = QFileDialog::getExistingDirectory(this, tr("Select Model Folder"), "", QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
    if (!dir.isEmpty()) {
        modelPath = dir;
        ui->lineEdit_modelPath->setText(modelPath);
    }
}

void MainWindow::runTranscriber()
{
    if (audioPath.isEmpty() || modelPath.isEmpty()) {
        QMessageBox::warning(this, "Error", "Audio path or model path is empty");
        return;
    }

    // Convert Audio for pre-processing
//    const QString inputAudioPath = "./input9019.wav";
//    AudioHandler hdr;
//    hdr.convertAnyAudioTo16BitMono16k(audioPath, inputAudioPath);

    // Create an AudioSegmenter instance
    AudioSegmenter audioSegmenter(audioPath);

//    audioSegmenter.printAudioInfo();

    int totalAudioLength = audioSegmenter.getTotalLengthMs();
    qDebug() << "Total length (ms):" << totalAudioLength;

    int minDuration = 100;
    int maxDuration = 500;
    int count = 2;

    // Create a ProperNounChecker instance
    ProperNounChecker properNounChecker(minDuration, maxDuration, count);

    // Generate intervals for proper nouns
    QVector<QPair<QString, QPair<int, int>>> properNounIntervals = properNounChecker.generateIntervals(totalAudioLength);

    // Sort intervals by start time just in case
    std::sort(properNounIntervals.begin(), properNounIntervals.end(),
              [](const QPair<QString, QPair<int, int>> &a, const QPair<QString, QPair<int, int>> &b){ return a.second.first < b.second.first; });

    // Generate "non-proper-noun" intervals
    QVector<QPair<int,int>> nonProperIntervals;

    int currentStart = 0;
    for (const auto &interval : properNounIntervals) {
        int start = interval.second.first;
        int end = interval.second.second;

        if (currentStart < start) {
            // Add segment before proper noun
            nonProperIntervals.append(qMakePair(currentStart, start));
        }
        currentStart = end; // move past this proper noun
    }

    // Add remaining audio after the last proper noun
    if (currentStart < totalAudioLength) {
        nonProperIntervals.append(qMakePair(currentStart, totalAudioLength));
    }

    // Cut audio segments excluding proper nouns
    audioSegmenter.cutAudioSegments(nonProperIntervals);

    // Perform STT on each segment and collect results
    QStringList transcriptions;
    for (const auto &segmentFile : audioSegmenter.segmentFiles) {
        Transcriber transcriber(segmentFile, modelPath);
        QString transcription = transcriber.transcribe();
        if (transcription.contains("WARNING: No speech detected or transcription failed")) {
            transcription = "";
        }
        transcriptions.append(transcription);
    }

    QStringList fullSentenceParts;
    int transcriptionIndex = 0; // index for nonProperIntervals / transcriptions

    int currentPos = 0;

    // Combine proper nouns and non-proper-noun segments in order
    for (int i = 0; i < properNounIntervals.size(); ++i) {
        int properStart = properNounIntervals[i].second.first;
        int properEnd   = properNounIntervals[i].second.second;
        QString properText = properNounIntervals[i].first;

        // Add any non-proper-noun segment **before** this proper noun
        if (transcriptionIndex < nonProperIntervals.size()) {
            int nonStart = nonProperIntervals[transcriptionIndex].first;
            int nonEnd   = nonProperIntervals[transcriptionIndex].second;

            if (nonStart < properStart) {
                // Add the transcription for this segment
                QString text = transcriptions[transcriptionIndex];
                if (!text.isEmpty()) {
                    fullSentenceParts.append(text.trimmed());
                }
                ++transcriptionIndex;
            }
        }

        // Add the proper noun
        fullSentenceParts.append(properText.trimmed());
    }

    // Add any remaining non-proper-noun segments after the last proper noun
    while (transcriptionIndex < nonProperIntervals.size()) {
        QString text = transcriptions[transcriptionIndex];
        if (!text.isEmpty()) {
            fullSentenceParts.append(text.trimmed());
        }
        ++transcriptionIndex;
    }

    // Join all parts to form the full sentence
    QString fullSentence = fullSentenceParts.join(" ");

    // Display in UI
    ui->plainTextEdit_result->clear();
    ui->plainTextEdit_result->appendPlainText(fullSentence);

    // Cleanup temporary segment files
    audioSegmenter.cleanup();
}
