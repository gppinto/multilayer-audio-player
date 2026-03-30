#include "TrackWidget.h"
#include "RealWaveformWidget.h"
#include <QFileInfo>
#include <QMessageBox>
#include <QThread>
#include <QtConcurrent/QtConcurrent>
#include <cmath>

TrackWidget::TrackWidget(const QString& filepath, QWidget* parent)
    : QWidget(parent)
    , filepath_(filepath)
    , player_(std::make_unique<AudioPlayer>(filepath.toStdString()))
    , hasEverPlayed_(false)
    , lastVolume_(0.0f)
{
    createWidgets();
    
    // Load audio asynchronously
    QtConcurrent::run([this]() {
        bool success = player_->load();
        QMetaObject::invokeMethod(this, "onLoadComplete", Qt::QueuedConnection,
                                 Q_ARG(bool, success));
    });
}

TrackWidget::~TrackWidget() {
    updateTimer_->stop();
    if (player_) {
        player_->stop_all();
    }
}

void TrackWidget::createWidgets() {
    // Set widget style
    setStyleSheet("QWidget { background-color: #2b2b2b; border: 1px solid #1b1b1b; }");
    setFixedHeight(32);
    setMinimumWidth(520);
    
    QHBoxLayout* mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(4, 2, 4, 2);
    mainLayout->setSpacing(4);
    
    // File name label (truncated if too long)
    QFileInfo fileInfo(filepath_);
    QString displayName = fileInfo.fileName();
    if (displayName.length() > 35) {
        displayName = displayName.left(32) + "...";
    }
    
    nameLabel_ = new QLabel(displayName);
    nameLabel_->setStyleSheet(
        "QLabel { "
        "  color: white; "
        "  background-color: transparent; "
        "  border: none; "
        "  font-family: 'Ubuntu', 'Segoe UI', Arial, sans-serif; "
        "  font-size: 9pt; "
        "  font-weight: 500; "
        "}"
    );
    nameLabel_->setMinimumWidth(260);
    nameLabel_->setMaximumWidth(260);
    nameLabel_->setToolTip(filepath_);
    mainLayout->addWidget(nameLabel_);
    
    // Loop checkbox with label
    QWidget* loopContainer = new QWidget();
    loopContainer->setStyleSheet("QWidget { background-color: transparent; border: none; }");
    QHBoxLayout* loopLayout = new QHBoxLayout(loopContainer);
    loopLayout->setContentsMargins(0, 0, 0, 0);
    loopLayout->setSpacing(2);
    
    loopCheckbox_ = new QCheckBox();
    loopCheckbox_->setChecked(true);
    loopCheckbox_->setStyleSheet(
        "QCheckBox { background-color: transparent; border: none; }"
        "QCheckBox::indicator { width: 13px; height: 13px; }"
        "QCheckBox::indicator:unchecked { background-color: #1b1b1b; border: 1px solid #4CAF50; }"
        "QCheckBox::indicator:checked { background-color: #4CAF50; border: 1px solid #4CAF50; }"
    );
    loopCheckbox_->setToolTip("Loop playback");
    connect(loopCheckbox_, &QCheckBox::toggled, this, &TrackWidget::onLoopToggled);
    
    loopLayout->addWidget(loopCheckbox_);
    loopContainer->setFixedWidth(18);
    mainLayout->addWidget(loopContainer);
    
    // Play button
    playButton_ = new QPushButton("▶");
    playButton_->setFixedSize(24, 24);
    playButton_->setStyleSheet(
        "QPushButton { "
        "  background-color: #4CAF50; "
        "  color: white; "
        "  border: 1px solid #3d8b40; "
        "  border-radius: 3px; "
        "  font-size: 9pt; "
        "  font-weight: bold; "
        "}"
        "QPushButton:hover { background-color: #5cb85c; }"
        "QPushButton:pressed { background-color: #3d8b40; }"
        "QPushButton:disabled { background-color: #555; color: #888; }"
    );
    playButton_->setEnabled(false);
    connect(playButton_, &QPushButton::clicked, this, &TrackWidget::onPlayClicked);
    mainLayout->addWidget(playButton_);
    
    // Pause button
    pauseButton_ = new QPushButton("⏸");
    pauseButton_->setFixedSize(24, 24);
    pauseButton_->setStyleSheet(
        "QPushButton { "
        "  background-color: #ff9800; "
        "  color: white; "
        "  border: 1px solid #cc7a00; "
        "  border-radius: 3px; "
        "  font-size: 9pt; "
        "  font-weight: bold; "
        "}"
        "QPushButton:hover { background-color: #ffad33; }"
        "QPushButton:pressed { background-color: #cc7a00; }"
        "QPushButton:disabled { background-color: #555; color: #888; }"
    );
    pauseButton_->setEnabled(false);
    connect(pauseButton_, &QPushButton::clicked, this, &TrackWidget::onPauseClicked);
    mainLayout->addWidget(pauseButton_);
    
    // Stop button
    stopButton_ = new QPushButton("⏹");
    stopButton_->setFixedSize(24, 24);
    stopButton_->setStyleSheet(
        "QPushButton { "
        "  background-color: #f44336; "
        "  color: white; "
        "  border: 1px solid #c62828; "
        "  border-radius: 3px; "
        "  font-size: 9pt; "
        "  font-weight: bold; "
        "}"
        "QPushButton:hover { background-color: #e57373; }"
        "QPushButton:pressed { background-color: #c62828; }"
        "QPushButton:disabled { background-color: #555; color: #888; }"
    );
    stopButton_->setEnabled(false);
    connect(stopButton_, &QPushButton::clicked, this, &TrackWidget::onStopClicked);
    mainLayout->addWidget(stopButton_);
    
    // Delete button
    deleteButton_ = new QPushButton("✖");
    deleteButton_->setFixedSize(24, 24);
    deleteButton_->setStyleSheet(
        "QPushButton { "
        "  background-color: #757575; "
        "  color: white; "
        "  border: 1px solid #616161; "
        "  border-radius: 3px; "
        "  font-size: 8pt; "
        "  font-weight: bold; "
        "}"
        "QPushButton:hover { background-color: #9e9e9e; }"
        "QPushButton:pressed { background-color: #616161; }"
    );
    connect(deleteButton_, &QPushButton::clicked, this, &TrackWidget::onDeleteClicked);
    mainLayout->addWidget(deleteButton_);
    
    // Volume slider with percentage display
    QWidget* volumeContainer = new QWidget();
    volumeContainer->setStyleSheet("QWidget { background-color: transparent; border: none; }");
    QHBoxLayout* volumeLayout = new QHBoxLayout(volumeContainer);
    volumeLayout->setContentsMargins(0, 0, 0, 0);
    volumeLayout->setSpacing(2);
    
    volumeSlider_ = new QSlider(Qt::Horizontal);
    volumeSlider_->setRange(0, 100);
    volumeSlider_->setValue(70);
    volumeSlider_->setFixedWidth(60);
    volumeSlider_->setStyleSheet(
        "QSlider::groove:horizontal { "
        "  background: #1b1b1b; "
        "  height: 5px; "
        "  border-radius: 2px; "
        "}"
        "QSlider::handle:horizontal { "
        "  background: #4CAF50; "
        "  width: 10px; "
        "  margin: -3px 0; "
        "  border-radius: 5px; "
        "}"
        "QSlider::handle:horizontal:hover { background: #5cb85c; }"
    );
    volumeSlider_->setToolTip("Volume for NEW playback instances");
    connect(volumeSlider_, &QSlider::valueChanged, this, &TrackWidget::onVolumeChanged);
    
    volumeLabel_ = new QLabel("70%");
    volumeLabel_->setStyleSheet(
        "QLabel { "
        "  color: #888; "
        "  background-color: transparent; "
        "  border: none; "
        "  font-size: 7pt; "
        "  min-width: 24px; "
        "}"
    );
    
    volumeLayout->addWidget(volumeSlider_);
    volumeLayout->addWidget(volumeLabel_);
    volumeContainer->setFixedWidth(88);
    mainLayout->addWidget(volumeContainer);
    
    // Play count label
    countLabel_ = new QLabel("×0");
    countLabel_->setStyleSheet(
        "QLabel { "
        "  color: #888; "
        "  background-color: transparent; "
        "  border: none; "
        "  font-family: 'Ubuntu Mono', 'Courier New', monospace; "
        "  font-size: 8pt; "
        "  font-weight: bold; "
        "}"
    );
    countLabel_->setMinimumWidth(24);
    countLabel_->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(countLabel_);
    
    // Real waveform widget
    waveform_ = new RealWaveformWidget(this);
    mainLayout->addWidget(waveform_);
    
    // Time label
    timeLabel_ = new QLabel("0:00/0:00");
    timeLabel_->setStyleSheet(
        "QLabel { "
        "  color: #888; "
        "  background-color: transparent; "
        "  border: none; "
        "  font-family: 'Ubuntu Mono', 'Courier New', monospace; "
        "  font-size: 8pt; "
        "}"
    );
    timeLabel_->setMinimumWidth(60);
    mainLayout->addWidget(timeLabel_);
    
    // Update timer
    updateTimer_ = new QTimer(this);
    connect(updateTimer_, &QTimer::timeout, this, &TrackWidget::updateUI);
    updateTimer_->start(100); // Update every 100ms
}

void TrackWidget::onLoadComplete(bool success) {
    if (success) {
        playButton_->setEnabled(true);
        pauseButton_->setEnabled(true);
        stopButton_->setEnabled(true);
        loopCheckbox_->setChecked(player_->is_loaded() && player_->get_duration() >= 5.0f);
        
        // Load actual audio waveform
       waveform_->loadFromSample(player_->get_sample());
 
        // Update time label
        float duration = player_->get_duration();
        timeLabel_->setText(QString("0:00/%1").arg(formatTime(duration)));
    } else {
        // Failed to load - will be deleted
        emit deleteRequested(this);
    }
}

void TrackWidget::onPlayClicked() {
    if (!player_->is_playing() || lastVolume_ == 0) {
        playStartTime_ = std::chrono::high_resolution_clock::now();
    }
    
    player_->play();
    hasEverPlayed_ = true;
}

void TrackWidget::onPauseClicked() {
    if (!player_->is_loaded()) return;
    
    // Sync waveform with playback position
    float currentPos = player_->get_position();
    waveform_->updatePosition(currentPos);
    
    if (player_->is_playing() && !player_->is_paused()) {
        player_->pause_all();
        pauseButton_->setText("▶");
    } else {
        if (lastVolume_ == 0 && player_->get_volume() > 0) {
            playStartTime_ = std::chrono::high_resolution_clock::now();
        }
        player_->unpause_all();
        pauseButton_->setText("⏸");
    }
}

void TrackWidget::onStopClicked() {
    player_->stop();
}

void TrackWidget::onDeleteClicked() {
    if (player_->is_playing()) {
        QMessageBox::StandardButton reply = QMessageBox::question(
            this, "Delete Track",
            "This track is playing. Are you sure you want to remove it?",
            QMessageBox::Yes | QMessageBox::No
        );
        if (reply == QMessageBox::No) return;
    }
    
    player_->stop_all();
    emit deleteRequested(this);
}

void TrackWidget::onVolumeChanged(int value) {
    float oldVolume = player_->is_loaded() ? player_->get_volume() : 0.7f;
    float newVolume = value / 100.0f;
    
    // Update volume label
    volumeLabel_->setText(QString("%1%").arg(value));
    
    if (oldVolume == 0 && newVolume > 0 && player_->is_playing()) {
        playStartTime_ = std::chrono::high_resolution_clock::now();
    }
    
    lastVolume_ = oldVolume;
    if (player_->is_loaded()) {
        player_->set_volume(newVolume);
    }
}

void TrackWidget::onLoopToggled(bool checked) {
    if (player_->is_loaded()) {
        player_->set_loop(checked);
    }
}

void TrackWidget::updateUI() {
    if (!player_->is_loaded()) return;
    
    // Sync waveform with playback position
    float currentPos = player_->get_position();
    waveform_->updatePosition(currentPos);
    
    int playCount = player_->get_play_count();
    
    // Update play count
    QString countText = QString("×%1").arg(playCount);
    countLabel_->setText(countText);
    countLabel_->setStyleSheet(QString(
        "QLabel { "
        "  color: %1; "
        "  background-color: transparent; "
        "  border: none; "
        "  font-family: 'Ubuntu Mono', 'Courier New', monospace; "
        "  font-size: 8pt; "
        "  font-weight: bold; "
        "}"
    ).arg(playCount > 0 ? "#4CAF50" : "#888"));
    
    // Update waveform with actual audio visualization
    float volume = player_->get_volume();
    waveform_->setActive(playCount > 0, volume, playCount);
    
    // Update colors based on state
    if (hasEverPlayed_) {
        QColor color = getColorForState();
        nameLabel_->setStyleSheet(QString(
            "QLabel { "
            "  color: %1; "
            "  background-color: transparent; "
            "  border: none; "
            "  font-family: 'Ubuntu', 'Segoe UI', Arial, sans-serif; "
            "  font-size: 9pt; "
            "  font-weight: 500; "
            "}"
        ).arg(color.name()));
        
        if (playCount > 0) {
            timeLabel_->setStyleSheet(QString(
                "QLabel { "
                "  color: %1; "
                "  background-color: transparent; "
                "  border: none; "
                "  font-family: 'Ubuntu Mono', 'Courier New', monospace; "
                "  font-size: 8pt; "
                "}"
            ).arg(color.name()));
        }
    }
    
    // Update time display
    if (playCount > 0) {
        float pos = player_->get_position();
        float dur = player_->get_duration();
        timeLabel_->setText(QString("%1/%2").arg(formatTime(pos)).arg(formatTime(dur)));
    } else {
        float dur = player_->get_duration();
        timeLabel_->setText(QString("0:00/%1").arg(formatTime(dur)));
        if (!hasEverPlayed_) {
            timeLabel_->setStyleSheet(
                "QLabel { "
                "  color: #888; "
                "  background-color: transparent; "
                "  border: none; "
                "  font-family: 'Ubuntu Mono', 'Courier New', monospace; "
                "  font-size: 8pt; "
                "}"
            );
        }
    }
}

QString TrackWidget::formatTime(float seconds) const {
    int mins = static_cast<int>(seconds) / 60;
    int secs = static_cast<int>(seconds) % 60;
    return QString("%1:%2").arg(mins).arg(secs, 2, 10, QChar('0'));
}

QColor TrackWidget::getColorForState() const {
    int playCount = player_->get_play_count();
    
    if (playCount == 0) {
        return QColor("#888888"); // Gray
    } else if (playCount == 1) {
        return QColor("#4CAF50"); // Green
    } else if (playCount == 2) {
        return QColor("#2196F3"); // Blue
    } else if (playCount == 3) {
        return QColor("#9C27B0"); // Purple
    } else {
        return QColor("#FF5722"); // Deep Orange
    }
}
