#ifndef REALWAVEFORMWIDGET_H
#define REALWAVEFORMWIDGET_H

#include <QWidget>
#include <QPainter>
#include <QTimer>
#include <QPaintEvent>
#include <vector>
#include <cmath>
#include "AudioEngine.h"

class RealWaveformWidget : public QWidget {
public:
    explicit RealWaveformWidget(QWidget* parent = nullptr)
        : QWidget(parent), phase_(0.0f), isActive_(false), volume_(0.5f), playCount_(0) {
        setFixedSize(20, 20);
        
        timer_ = new QTimer(this);
        QObject::connect(timer_, &QTimer::timeout, [this]() {
            if (isActive_) {
                phase_ += 0.5f;
                if (phase_ > displaySamples_.size()) {
                    phase_ = 0.0f;
                }
                update();
            }
        });
        timer_->start(50);
    }
    
    ~RealWaveformWidget() {
        if (timer_) {
            timer_->stop();
        }
    }

    // Load waveform directly from AudioSample (no ffmpeg!)
    void loadFromSample(AudioSample* sample) {
        displaySamples_.clear();
        
        if (!sample || !sample->data()) return;
        
        // Get 20 samples directly from the loaded PCM data
        sample->get_waveform_samples(displaySamples_.data(), 20);
        displaySamples_.resize(20);
    }

    void setActive(bool active, float volume = 0.5f, int playCount = 1) {
        isActive_ = active;
        volume_ = volume;
        playCount_ = playCount;
        if (!active) {
            phase_ = 0.0f;
        }
        update();
    }

protected:
    void paintEvent(QPaintEvent*) {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        
        // Background
        painter.fillRect(rect(), QColor(30, 30, 30));
        
        if (displaySamples_.empty() || !isActive_ || playCount_ == 0) {
            // Draw flat line when inactive or no data
            painter.setPen(QPen(QColor(80, 80, 80), 1));
            painter.drawLine(2, height() / 2, width() - 2, height() / 2);
            return;
        }
        
        // Color based on play count
        QColor waveColor;
        if (playCount_ == 1) {
            waveColor = QColor(76, 175, 80);  // Green
        } else if (playCount_ == 2) {
            waveColor = QColor(33, 150, 243);  // Blue
        } else if (playCount_ == 3) {
            waveColor = QColor(156, 39, 176);  // Purple
        } else {
            waveColor = QColor(255, 87, 34);   // Orange
        }
        
        // Line thickness increases with play count
        int thickness = std::min(3, 1 + playCount_ / 2);
        QPen pen(waveColor, thickness);
        painter.setPen(pen);
        
        // Draw the ACTUAL waveform from the audio sample
        QPointF prevPoint;
        bool firstPoint = true;
        
        // Intensity multiplier based on play count and volume
        float intensity = volume_ * std::min(1.5f, 0.8f + (playCount_ * 0.2f));
        
        for (int i = 0; i < 20 && i < displaySamples_.size(); i++) {
            float x = float(i) / 19.0f * width();
            
            // Use actual sample from audio file
            float sampleValue = displaySamples_[i] * intensity;
            
            // Clamp to widget bounds
            float y = height() / 2.0f - sampleValue * (height() / 2.0f - 2);
            y = std::max(2.0f, std::min(float(height() - 2), y));
            
            QPointF point(x, y);
            
            if (!firstPoint) {
                painter.drawLine(prevPoint, point);
            }
            
            prevPoint = point;
            firstPoint = false;
        }
        
        // Draw border with appropriate color
        painter.setPen(QPen(waveColor.darker(150), 1));
        painter.drawRect(0, 0, width() - 1, height() - 1);
    }

private:
    QTimer* timer_;
    float phase_;
    bool isActive_;
    float volume_;
    int playCount_;
    
    std::vector<float> displaySamples_;  // 20 samples for display
};

#endif // REALWAVEFORMWIDGET_H
