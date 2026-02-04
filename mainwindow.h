#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QAudioRecorder>
#include <QFile>
#include <QProcess>

namespace Ui {
    class MainWindow;
}

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void startRecording();
    void stopRecording();
    void browseAudioPath();
    void browseModelPath();
    void runTranscriber();

private:
    Ui::MainWindow *ui;
    QAudioRecorder *audioRecorder;
    QFile audioFile;
    QString audioPath;
    QString modelPath;
    QProcess *transcriberProcess;
};

#endif // MAINWINDOW_H
