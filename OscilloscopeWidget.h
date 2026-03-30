#ifndef OSCILLOSCOPEWIDGET_H
#define OSCILLOSCOPEWIDGET_H

#include <QWidget>
#include <QPainter>
#include <QTimer>
#include <vector>
#include <cmath>

class OscilloscopeWidget : public QWidget {
    Q_OBJECT

public:
    explicit OscilloscopeWidget(QWidget* parent = nullptr)
        : QWidget(parent), phase_(0.0f), isActive_(false) {
        setFixedSize(20, 20);
        
        timer_ = new QTimer(this);
        connect(timer_, &QTimer::timeout, this, &OscilloscopeWidget::updateWave);
        timer_->start(50); // Update every 50ms for smooth animation
    }

    void setActive(bool active, float volume = 0.5f) {
        isActive_ = active;
        volume_ = volume;
        if (!active) {
            phase_ = 0.0f;
        }
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        
        // Background
        painter.fillRect(rect(), QColor(30, 30, 30));
        
        if (!isActive_) {
            // Draw flat line when inactive
            painter.setPen(QPen(QColor(80, 80, 80), 1));
            painter.drawLine(2, height() / 2, width() - 2, height() / 2);
            return;
        }
        
        // Draw oscillating waveform
        QPen pen(QColor(76, 175, 80), 2); // Green
        painter.setPen(pen);
        
        QPointF prevPoint;
        bool firstPoint = true;
        
        int numPoints = 20;
        for (int i = 0; i < numPoints; ++i) {
            float x = float(i) / (numPoints - 1) * width();
            float t = float(i) / (numPoints - 1) * 2.0f * M_PI + phase_;
            
            // Combine multiple frequencies for interesting waveform
            float wave = std::sin(t) * 0.4f + std::sin(t * 2.3f) * 0.3f + std::sin(t * 3.7f) * 0.2f;
            wave *= volume_; // Scale by volume
            
            float y = height() / 2.0f + wave * (height() / 2.0f - 2);
            
            QPointF point(x, y);
            
            if (!firstPoint) {
                painter.drawLine(prevPoint, point);
            }
            
            prevPoint = point;
            firstPoint = false;
        }
        
        // Draw border
        painter.setPen(QPen(QColor(60, 60, 60), 1));
        painter.drawRect(0, 0, width() - 1, height() - 1);
    }

private slots:
    void updateWave() {
        if (isActive_) {
            phase_ += 0.3f; // Animation speed
            if (phase_ > 2.0f * M_PI) {
                phase_ -= 2.0f * M_PI;
            }
            update();
        }
    }

private:
    QTimer* timer_;
    float phase_;
    bool isActive_;
    float volume_;
};

#endif // OSCILLOSCOPEWIDGET_H
