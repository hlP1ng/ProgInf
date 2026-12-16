#pragma once
#include "safegroundstation.h"
#include "uavsimulator.h"
#include <QMainWindow>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
QT_CHARTS_USE_NAMESPACE
#endif

namespace Ui { class MainWindow; }
class QLabel;
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;
private:
    int selected() const;
    void refresh();
    void start(int id);
    void setupChart();
    void plot(double raw, double kalman, double exponential);
    Ui::MainWindow* ui;
    SafeGroundStation m_station;
    UavSimulator* m_planes[4] = {};
    QLabel* m_labels[4] = {};
    QLineSeries* m_lines[3] = {};
    QValueAxis* m_x = nullptr;
    QValueAxis* m_y = nullptr;
    double m_raw = 0;
    int m_sample = 0;
};
