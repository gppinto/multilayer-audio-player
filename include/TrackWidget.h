#ifndef TRACKWIDGET_H
#define TRACKWIDGET_H

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QCheckBox>
#include <QTimer>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <memory>
#include <chrono>
#include "AudioPlayer.h"

class RealWaveformWidget;

class TrackWidget : public QWidget {
    Q_OBJECT

public:
    explicit TrackWidget(const QString& filepath, QWidget* parent = nullptr);
    ~TrackWidget();

    AudioPlayer* getPlayer() { return player_.get(); }
    const QString& getFilepath() const { return filepath_; }

signals:
    void deleteRequested(TrackWidget* widget);

private slots:
    void onPlayClicked();
    void onPauseClicked();
    void onStopClicked();
    void onDeleteClicked();
    void onVolumeChanged(int value);
    void onLoopToggled(bool checked);
    void updateUI();
    void onLoadComplete(bool success);

private:
    void createWidgets();
    QString formatTime(float seconds) const;
    QColor getColorForState() const;

    QString filepath_;
    std::unique_ptr<AudioPlayer> player_;
    
    // UI elements
    QLabel* nameLabel_;
    QLabel* timeLabel_;
    QLabel* countLabel_;
    QLabel* volumeLabel_;
    RealWaveformWidget* waveform_;
    QPushButton* playButton_;
    QPushButton* pauseButton_;
    QPushButton* stopButton_;
    QPushButton* deleteButton_;
    QSlider* volumeSlider_;
    QCheckBox* loopCheckbox_;
    QTimer* updateTimer_;
    
    // State
    bool hasEverPlayed_;
    std::chrono::high_resolution_clock::time_point playStartTime_;
    float lastVolume_;
};

#endif // TRACKWIDGET_H
