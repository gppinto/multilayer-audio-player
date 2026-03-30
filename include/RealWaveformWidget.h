#ifndef REALWAVEFORMWIDGET_H
#define REALWAVEFORMWIDGET_H

#include <QWidget>
#include <QPainter>
#include <QTimer>
#include <QPaintEvent>
#include <vector>
#include <cmath>
#include <iostream>
#include <algorithm>
#include "AudioEngine.h"

class RealWaveformWidget : public QWidget {
public:
    explicit RealWaveformWidget(QWidget* parent = nullptr)
        : QWidget(parent), phase_(0.0f), isActive_(false), volume_(0.5f), 
          playCount_(0), sampleData_(nullptr), currentPeak_(0.0f),
          currentBlockStart_(0), blockDuration_(10.0f) {
        setFixedSize(20, 20);
        
        timer_ = new QTimer(this);
        QObject::connect(timer_, &QTimer::timeout, [this]() {
            if (isActive_ && playCount_ > 0) {
                // Scroll through the waveform
                phase_ += 0.12f * playCount_;
                if (phase_ > 1.0f) {
                    phase_ = 0.0f;
                    
                    // Time to load next block
                    if (sampleData_) {
                        loadNextBlock();
                    }
                }
                
                // Decay peak indicator slowly
                currentPeak_ *= 0.98f;
                
                update();
            }
        });
        timer_->start(50);  // 20 FPS
    }
    
    ~RealWaveformWidget() {
        if (timer_) {
            timer_->stop();
        }
    }

    void loadFromSample(AudioSample* sample) {
        sampleData_ = sample;
        currentBlockStart_ = 0;
        
        if (!sample || !sample->data()) {
            currentBlock_.clear();
            return;
        }
        
        // Load first 10-second block
        loadBlock(0);
    }
    
    void updatePosition(float positionSeconds) {
        if (!sampleData_) return;
        
        // Check if we need to load a new block
        float blockEnd = currentBlockStart_ + blockDuration_;
        
        if (positionSeconds < currentBlockStart_ || positionSeconds >= blockEnd) {
            // Load new block
            currentBlockStart_ = std::floor(positionSeconds / blockDuration_) * blockDuration_;
            loadBlock(currentBlockStart_);
        }
        
        // Update phase within current block
        float posInBlock = positionSeconds - currentBlockStart_;
        phase_ = posInBlock / blockDuration_;
    }

    void setActive(bool active, float volume = 0.5f, int playCount = 1) {
        bool wasActive = isActive_;
        isActive_ = active;
        volume_ = volume;
        playCount_ = playCount;
        
        if (!active) {
            phase_ = 0.0f;
            currentPeak_ *= 0.5f;
        } else if (!wasActive && active) {
            phase_ = 0.0f;
            if (sampleData_) {
                loadBlock(0);
            }
        }
        
        update();
    }

protected:
    void paintEvent(QPaintEvent*) {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        
        // Background
        painter.fillRect(rect(), QColor(30, 30, 30));
        
        if (currentBlock_.empty() || !isActive_ || playCount_ == 0) {
            // Draw flat line when inactive
            painter.setPen(QPen(QColor(80, 80, 80), 1));
            painter.drawLine(2, height() / 2, width() - 2, height() / 2);
            return;
        }
        
        // Calculate starting position in current block
        size_t startIdx = static_cast<size_t>(phase_ * (currentBlock_.size() - 20));
        if (startIdx + 20 > currentBlock_.size()) {
            startIdx = currentBlock_.size() - 20;
        }
        
        // *** KEY FIX: Calculate amplitude from CURRENT visible samples! ***
        float instantRMS = 0.0f;
        float instantPeak = 0.0f;
        
        for (int i = 0; i < 20 && startIdx + i < currentBlock_.size(); i++) {
            float sample = currentBlock_[startIdx + i];
            instantRMS += sample * sample;
            instantPeak = std::max(instantPeak, std::abs(sample));
        }
        
        instantRMS = std::sqrt(instantRMS / 20.0f);  // RMS of visible samples!
        currentPeak_ = std::max(currentPeak_, instantPeak);  // Track peak
        
        // Apply volume and play count
        float effectiveVolume = volume_ * playCount_;
        instantRMS *= effectiveVolume;
        instantPeak *= effectiveVolume;
        
        // Convert to dB for visual scaling
        float rmsDb = 20.0f * std::log10(instantRMS + 0.0001f);
        float peakDb = 20.0f * std::log10(currentPeak_ + 0.0001f);
        
        // Map to visual range (-60dB to 0dB → 0.0 to 1.0)
        float visualIntensity = std::clamp((rmsDb + 60.0f) / 60.0f, 0.0f, 1.0f);
        float peakIntensity = std::clamp((peakDb + 60.0f) / 60.0f, 0.0f, 1.0f);
        
        // Color based on current level
        QColor waveColor = getColorForLevel(visualIntensity);
        
        // Line thickness
        int thickness = std::max(1, std::min(3, static_cast<int>(playCount_ * visualIntensity + 0.5f)));
        QPen pen(waveColor, thickness);
        painter.setPen(pen);
        
        // *** Scale based on INSTANTANEOUS amplitude, not block average! ***
        float scale = visualIntensity * (height() / 2.0f - 2);
        
        // Draw waveform
        QPointF prevPoint;
        bool firstPoint = true;
        
        for (int i = 0; i < 20 && startIdx + i < currentBlock_.size(); i++) {
            float x = float(i) / 19.0f * width();
            
            float sampleValue = currentBlock_[startIdx + i];
            
            // Apply logarithmic response
            float sign = (sampleValue >= 0) ? 1.0f : -1.0f;
            float magnitude = std::abs(sampleValue);
            
            if (magnitude > 0.001f) {
                magnitude = std::log10(magnitude * 10.0f + 1.0f) / std::log10(11.0f);
            }
            
            // Scale by current amplitude and volume
            float scaledValue = sign * magnitude * scale * volume_;
            
            float y = height() / 2.0f - scaledValue;
            y = std::max(1.0f, std::min(float(height() - 1), y));
            
            QPointF point(x, y);
            
            if (!firstPoint) {
                painter.drawLine(prevPoint, point);
            }
            
            prevPoint = point;
            firstPoint = false;
        }
        
        // Draw peak indicator if significant
        if (peakIntensity > 0.3f) {
            float peakY = height() / 2.0f - (peakIntensity * (height() / 2.0f - 2));
            painter.setPen(QPen(QColor(255, 0, 0, 180), 1, Qt::DotLine));
            painter.drawLine(0, peakY, width(), peakY);
        }
        
        // Draw border
        painter.setPen(QPen(waveColor.darker(120), 1));
        painter.drawRect(0, 0, width() - 1, height() - 1);
        
        // RMS indicator bar (shows current loudness)
        drawRMSIndicator(painter, visualIntensity);
    }

private:
    void loadBlock(float startSeconds) {
        if (!sampleData_ || !sampleData_->data()) return;
        
        currentBlockStart_ = startSeconds;
        currentBlock_.clear();
        
        // Calculate frame range for this block
        size_t startFrame = static_cast<size_t>(startSeconds * sampleData_->samplerate());
        size_t blockFrames = static_cast<size_t>(blockDuration_ * sampleData_->samplerate());
        size_t endFrame = std::min(startFrame + blockFrames, sampleData_->frames());
        
        if (startFrame >= sampleData_->frames()) {
            return;
        }
        
        // Extract 200 samples from this block
        size_t actualFrames = endFrame - startFrame;
        currentBlock_.resize(200);
        
        size_t step = actualFrames / 200;
        if (step < 1) step = 1;
        
        for (size_t i = 0; i < 200 && (startFrame + i * step) < endFrame; i++) {
            float sum = 0.0f;
            const float* frame = sampleData_->data() + ((startFrame + i * step) * sampleData_->channels());
            
            for (int c = 0; c < sampleData_->channels(); c++) {
                sum += frame[c];
            }
            
            currentBlock_[i] = sum / sampleData_->channels();
        }
        
        std::cout << "Loaded block at " << startSeconds << "s" << std::endl;
    }
    
    void loadNextBlock() {
        float nextStart = currentBlockStart_ + blockDuration_;
        
        if (sampleData_ && nextStart < sampleData_->duration()) {
            loadBlock(nextStart);
        } else {
            loadBlock(0);  // Loop
        }
    }
    
    void drawRMSIndicator(QPainter& painter, float intensity) {
        int barWidth = 3;
        int barHeight = static_cast<int>(intensity * (height() - 4));
        
        QColor barColor = getColorForLevel(intensity);
        painter.fillRect(width() - barWidth - 1, height() - barHeight - 1, 
                        barWidth, barHeight, barColor);
    }
    
    QColor getColorForLevel(float level) {
        if (level < 0.3f) {
            return QColor(76, 175, 80);   // Green
        } else if (level < 0.6f) {
            return QColor(255, 235, 59);  // Yellow
        } else if (level < 0.8f) {
            return QColor(255, 152, 0);   // Orange
        } else {
            return QColor(244, 67, 54);   // Red
        }
    }

    QTimer* timer_;
    float phase_;
    bool isActive_;
    float volume_;
    int playCount_;
    
    AudioSample* sampleData_;
    std::vector<float> currentBlock_;
    
    float currentBlockStart_;
    float blockDuration_;
    
    // Instantaneous metering (from visible samples)
    float currentPeak_;
};

#endif // REALWAVEFORMWIDGET_H
