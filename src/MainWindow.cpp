#include "MainWindow.h"
#include <QFileDialog>
#include <QMessageBox>
#include <QDir>
#include <QFileInfo>
#include <QCloseEvent>
#include <QShortcut>
#include <QKeySequence>
#include <algorithm>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle("MP3/WAV Multi-Player - C++ High Performance");
    resize(1530, 750);
    
    // Set dark theme
    setStyleSheet("QMainWindow { background-color: #1b1b1b; }");
    
    createMenus();
    createUI();
    
    // Keyboard shortcuts
    QShortcut* openShortcut = new QShortcut(QKeySequence("Ctrl+O"), this);
    connect(openShortcut, &QShortcut::activated, this, &MainWindow::loadFolder);
    
    QShortcut* stopShortcut = new QShortcut(QKeySequence("Ctrl+S"), this);
    connect(stopShortcut, &QShortcut::activated, this, &MainWindow::stopAll);
    
    QShortcut* quitShortcut = new QShortcut(QKeySequence("Ctrl+Q"), this);
    connect(quitShortcut, &QShortcut::activated, this, &QMainWindow::close);
}

MainWindow::~MainWindow() {
    // Stop all tracks before destruction
    for (auto* widget : trackWidgets_) {
        if (widget && widget->getPlayer()) {
            widget->getPlayer()->stop_all();
        }
    }
}

void MainWindow::createMenus() {
    // Create menu bar with dark theme
    QMenuBar* menuBar = new QMenuBar(this);
    menuBar->setStyleSheet(
        "QMenuBar { background-color: #1b1b1b; color: white; border: none; }"
        "QMenuBar::item { background-color: transparent; padding: 4px 12px; }"
        "QMenuBar::item:selected { background-color: #333333; }"
    );
    setMenuBar(menuBar);
    
    // File menu
    QMenu* fileMenu = new QMenu("File", this);
    fileMenu->setStyleSheet(
        "QMenu { background-color: #2b2b2b; color: white; border: 1px solid #1b1b1b; }"
        "QMenu::item { padding: 5px 30px 5px 20px; }"
        "QMenu::item:selected { background-color: #4CAF50; }"
        "QMenu::separator { height: 1px; background-color: #444; margin: 5px 0; }"
    );
    
    QAction* addFolderAction = fileMenu->addAction("Add Folder");
    addFolderAction->setShortcut(QKeySequence("Ctrl+O"));
    connect(addFolderAction, &QAction::triggered, this, &MainWindow::loadFolder);
    
    fileMenu->addSeparator();
    
    QAction* stopAllAction = fileMenu->addAction("Stop All");
    stopAllAction->setShortcut(QKeySequence("Ctrl+S"));
    connect(stopAllAction, &QAction::triggered, this, &MainWindow::stopAll);
    
    fileMenu->addSeparator();
    
    QAction* exitAction = fileMenu->addAction("Exit");
    exitAction->setShortcut(QKeySequence("Ctrl+Q"));
    connect(exitAction, &QAction::triggered, this, &QMainWindow::close);
    
    menuBar->addMenu(fileMenu);
}

void MainWindow::createUI() {
    // Central widget
    QWidget* centralWidget = new QWidget(this);
    centralWidget->setStyleSheet("QWidget { background-color: #1b1b1b; }");
    setCentralWidget(centralWidget);
    
    QVBoxLayout* mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(10, 5, 10, 5);
    mainLayout->setSpacing(5);
    
    // Scroll area for tracks
    scrollArea_ = new QScrollArea(this);
    scrollArea_->setWidgetResizable(true);
    scrollArea_->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scrollArea_->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scrollArea_->setStyleSheet(
        "QScrollArea { background-color: #1b1b1b; border: none; }"
        "QScrollBar:horizontal { background-color: #2b2b2b; height: 12px; }"
        "QScrollBar::handle:horizontal { background-color: #4CAF50; min-width: 20px; border-radius: 6px; }"
        "QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { border: none; background: none; }"
        "QScrollBar:vertical { background-color: #2b2b2b; width: 12px; }"
        "QScrollBar::handle:vertical { background-color: #4CAF50; min-height: 20px; border-radius: 6px; }"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { border: none; background: none; }"
    );
    
    scrollWidget_ = new QWidget();
    scrollWidget_->setStyleSheet("QWidget { background-color: #1b1b1b; }");
    
    gridLayout_ = new QGridLayout(scrollWidget_);
    gridLayout_->setSpacing(2);
    gridLayout_->setContentsMargins(0, 0, 0, 0);
    gridLayout_->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    
    scrollWidget_->setLayout(gridLayout_);
    scrollArea_->setWidget(scrollWidget_);
    
    mainLayout->addWidget(scrollArea_);
    
    // Status bar
    QStatusBar* statusBar = new QStatusBar(this);
    statusBar->setStyleSheet("QStatusBar { background-color: #1b1b1b; color: white; }");
    setStatusBar(statusBar);
    
    trackCountLabel_ = new QLabel("Tracks: 0");
    trackCountLabel_->setStyleSheet("QLabel { color: white; padding: 5px; }");
    statusBar->addPermanentWidget(trackCountLabel_);
}

void MainWindow::loadFolder() {
    QString folderPath = QFileDialog::getExistingDirectory(
        this,
        "Select Folder with Audio Files",
        QDir::homePath(),
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks
    );
    
    if (folderPath.isEmpty()) {
        return;
    }
    
    QDir dir(folderPath);
    QStringList filters;
    filters << "*.mp3" << "*.wav" << "*.MP3" << "*.WAV";
    dir.setNameFilters(filters);
    
    QFileInfoList fileList = dir.entryInfoList(QDir::Files, QDir::Name);
    
    // Get existing file paths
    QSet<QString> existingPaths;
    for (auto* widget : trackWidgets_) {
        existingPaths.insert(widget->getFilepath());
    }
    
    int loadedCount = 0;
    for (const QFileInfo& fileInfo : fileList) {
        QString filePath = fileInfo.absoluteFilePath();
        
        if (!existingPaths.contains(filePath)) {
            TrackWidget* trackWidget = new TrackWidget(filePath, scrollWidget_);
            connect(trackWidget, &TrackWidget::deleteRequested, 
                   this, &MainWindow::onTrackDeleteRequested);
            
            trackWidgets_.push_back(trackWidget);
            loadedCount++;
        }
    }
    
    updateTrackDisplay();
    updateStatusBar();
    
    if (loadedCount > 0) {
        statusBar()->showMessage(QString("Loaded %1 new track(s)").arg(loadedCount), 3000);
    }
}

void MainWindow::stopAll() {
    QMessageBox::StandardButton reply = QMessageBox::question(
        this,
        "Stop All",
        "Stop all playing tracks?",
        QMessageBox::Yes | QMessageBox::No
    );
    
    if (reply == QMessageBox::Yes) {
        for (auto* widget : trackWidgets_) {
            if (widget && widget->getPlayer()) {
                widget->getPlayer()->stop_all();
            }
        }
        statusBar()->showMessage("All tracks stopped", 3000);
    }
}

void MainWindow::onTrackDeleteRequested(TrackWidget* widget) {
    // Remove from vector
    auto it = std::find(trackWidgets_.begin(), trackWidgets_.end(), widget);
    if (it != trackWidgets_.end()) {
        trackWidgets_.erase(it);
    }
    
    // Update display
    updateTrackDisplay();
    updateStatusBar();
    
    // Delete widget
    widget->deleteLater();
}

void MainWindow::updateTrackDisplay() {
    // Clear existing layout
    QLayoutItem* item;
    while ((item = gridLayout_->takeAt(0)) != nullptr) {
        // Don't delete the widgets, just remove from layout
    }
    
    // Add widgets in grid layout
    for (size_t i = 0; i < trackWidgets_.size(); ++i) {
        int column = i / TRACKS_PER_COLUMN;
        int row = i % TRACKS_PER_COLUMN;
        gridLayout_->addWidget(trackWidgets_[i], row, column);
    }
}

void MainWindow::updateStatusBar() {
    trackCountLabel_->setText(QString("Tracks: %1").arg(trackWidgets_.size()));
}

void MainWindow::closeEvent(QCloseEvent* event) {
    QMessageBox::StandardButton reply = QMessageBox::question(
        this,
        "Quit",
        "Close application?",
        QMessageBox::Ok | QMessageBox::Cancel
    );
    
    if (reply == QMessageBox::Ok) {
        // Stop all tracks
        for (auto* widget : trackWidgets_) {
            if (widget && widget->getPlayer()) {
                widget->getPlayer()->stop_all();
            }
        }
        event->accept();
    } else {
        event->ignore();
    }
}
