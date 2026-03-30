#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QScrollArea>
#include <QWidget>
#include <QGridLayout>
#include <QLabel>
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QStatusBar>
#include <vector>
#include <memory>
#include "TrackWidget.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow();

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    void loadFolder();
    void stopAll();
    void onTrackDeleteRequested(TrackWidget* widget);

private:
    void createMenus();
    void createUI();
    void updateTrackDisplay();
    void updateStatusBar();

    // UI elements
    QScrollArea* scrollArea_;
    QWidget* scrollWidget_;
    QGridLayout* gridLayout_;
    QLabel* trackCountLabel_;
    
    // Track widgets
    std::vector<TrackWidget*> trackWidgets_;
    
    // Layout constants
    static constexpr int TRACKS_PER_COLUMN = 26;
    static constexpr int MAX_VISIBLE_COLUMNS = 3;
};

#endif // MAINWINDOW_H
