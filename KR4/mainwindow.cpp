#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QMessageBox>
#include <QTime>
#include <QtCharts/QChartView>
#include <algorithm>

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent), ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    ui->log->setMaximumBlockCount(500);
    setupChart();
    connect(&m_station, &SafeGroundStation::message, this, [this](const QString& text) {
        ui->log->appendPlainText(QTime::currentTime().toString("HH:mm:ss  ") + text);
    });
    connect(&m_station, &SafeGroundStation::confirmationRequired, this, [this](int id, FlightMode mode) {
        if (QMessageBox::question(this, "Связь нестабильна",
            QString("БПЛА %1: подтвердить %2?").arg(id).arg(FlightStateMachine::modeName(mode))) == QMessageBox::Yes)
            m_station.request(id, mode, 0, true);
    });
    for (int id = 1; id <= 3; ++id) {
        ui->selected->addItem(QString("БПЛА %1").arg(id));
        m_planes[id] = new UavSimulator(id, this);
        connect(m_planes[id], &UavSimulator::message, ui->log, &QPlainTextEdit::appendPlainText);
        m_labels[id] = new QLabel(this);
        m_labels[id]->setAlignment(Qt::AlignCenter);
        ui->sources->addWidget(m_labels[id]);
        auto& model = m_station.source(id).telemetry;
        connect(&model, &TelemetryModel::rawAltitude, this, [this, id](double value) {
            if (id == selected()) m_raw = value;
        });
        connect(&model, &TelemetryModel::filteredAltitude, this, [this, id](double k, double e) {
            if (id == selected()) plot(m_raw, k, e);
        });
    }
    connect(ui->selected, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] {
        for (auto line : m_lines) line->clear();
        m_sample = 0;
        refresh();
    });
    connect(ui->startAll, &QPushButton::clicked, this, [this] {
        for (int id = 1; id <= 3; ++id) start(id);
    });
    connect(ui->toggle, &QPushButton::clicked, this, [this] {
        auto plane = m_planes[selected()];
        if (plane->port()) plane->stop();
        else start(selected());
        refresh();
    });
    for (auto button : {ui->arm, ui->takeoff, ui->returnButton, ui->land}) {
        const auto mode = button == ui->arm ? FlightMode::Armed : button == ui->takeoff ? FlightMode::Takeoff
                        : button == ui->returnButton ? FlightMode::Return : FlightMode::Land;
        connect(button, &QPushButton::clicked, this, [this, mode] {
            m_station.request(selected(), mode, ui->target->value());
            refresh();
        });
    }
    ui->ack->setToolTip("Вероятность подтверждения для всех эмуляторов");
    ui->alpha->setToolTip("Коэффициент экспоненциального фильтра для всех БПЛА");
    ui->ack->addItems({"ACK 50 %", "Без ACK", "ACK 100 %"});
    connect(ui->ack, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int index) {
        for (int id = 1; id <= 3; ++id) m_planes[id]->setAckProbability(index == 0 ? 0.5 : index - 1);
    });
    auto addError = [this](const QString& text, void (UavSimulator::*action)()) {
        auto button = new QPushButton(text, this);
        ui->errors->addWidget(button);
        connect(button, &QPushButton::clicked, this, [this, action] { (m_planes[selected()]->*action)(); });
    };
    addError("Повредить пакет", &UavSimulator::corrupt);
    addError("Пропустить 5 пакетов", &UavSimulator::skipFive);
    addError("Широта 999° × 3", &UavSimulator::badCoordinates);
    addError("Скачок до 800 м", &UavSimulator::jump);
    addError("Отказ сенсора", &UavSimulator::failSensor);
    connect(ui->alpha, qOverload<double>(&QDoubleSpinBox::valueChanged), this, [this](double alpha) {
        for (int id = 1; id <= 3; ++id) m_station.source(id).telemetry.setAlpha(alpha);
    });
    connect(ui->step, &QPushButton::clicked, this, [this] {
        m_station.source(selected()).validator.expectStep();
        m_planes[selected()]->step(m_station.source(selected()).telemetry.reference() == 50 ? 100 : 50);
    });
    auto timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &MainWindow::refresh);
    timer->start(100);
    if (!m_station.start()) ui->startAll->setEnabled(false);
    refresh();
}
MainWindow::~MainWindow() { delete ui; }
int MainWindow::selected() const { return ui->selected->currentIndex() + 1; }
void MainWindow::start(int id)
{
    if (!m_planes[id]->port() && m_station.port()) m_planes[id]->start(m_station.port(), 14550 + id);
}
void MainWindow::refresh()
{
    for (int id = 1; id <= 3; ++id) {
        const auto& s = m_station.source(id);
        QString status, color;
        switch (s.monitor.state()) {
        case LinkState::Normal: status = "Online • Normal"; color = "#27946f"; break;
        case LinkState::Degraded: status = "Degraded"; color = "#e8b90e"; break;
        case LinkState::Lost: status = "Offline • Lost"; color = "#c53535"; break;
        case LinkState::Recovering: status = "Recovering"; color = "#2879ae"; break;
        }
        if (s.validator.blocked()) status = "Карантин";
        const QString age = s.monitor.silenceMs() >= 0 ? QString("127.0.0.1:%1 • %2 с назад").arg(s.port)
            .arg(s.monitor.silenceMs() / 1000.0, 0, 'f', 1) : "Нет пакетов";
        m_labels[id]->setText(QString("БПЛА %1   %2\n%3").arg(id).arg(status, age));
        m_labels[id]->setStyleSheet(QString("background:%1;color:%2;border-radius:6px;padding:8px;")
            .arg(color, color == "#e8b90e" ? "#242424" : "white"));
    }
    const auto& s = m_station.source(selected());
    const bool running = m_planes[selected()]->port();
    ui->toggle->setEnabled(m_station.port() != 0);
    ui->toggle->setText(running ? "Остановить" : "Запустить");
    ui->counts->setText(QString("Принято: %1    Потеряно: %2    Ошибок пакетов всего: %3")
                        .arg(s.received).arg(s.lost).arg(m_station.corrupted()));
    ui->mode->setText(FlightStateMachine::modeName(s.flight.mode()) + (s.tracker.pending() ? " • ждём ACK" : ""));
    const bool active = (s.monitor.isLinkOk() || s.monitor.state() == LinkState::Degraded) && !s.tracker.pending();
    const bool fault = s.flight.mode() == FlightMode::Fault;
    ui->arm->setEnabled(active && !fault);
    ui->takeoff->setEnabled(active && !fault && s.monitor.isLinkOk());
    ui->returnButton->setEnabled(active && !fault);
    ui->land->setEnabled(active);
    const double height = s.telemetry.reference();
    ui->step->setText(height == 100 ? "Вернуть на 50 м" : "Ступень 50 → 100 м");
    ui->step->setEnabled(running && s.monitor.isLinkOk() && (height == 50 || height == 100)
                         && s.flight.mode() == FlightMode::Idle);
    ui->rms->setText(s.telemetry.statistics());
}
void MainWindow::setupChart()
{
    auto chart = new QChart;
    chart->legend()->setAlignment(Qt::AlignBottom);
    const QStringList names = {"Измерение", "Калман", "Экспоненциальный фильтр"};
    const QStringList colors = {"#999999", "#278bc4", "#d07618"};
    m_x = new QValueAxis;
    m_y = new QValueAxis;
    m_x->setTitleText("Отсчёт");
    m_y->setTitleText("Высота, м");
    m_x->setRange(0, 100);
    m_y->setRange(0, 110);
    chart->addAxis(m_x, Qt::AlignBottom);
    chart->addAxis(m_y, Qt::AlignLeft);
    for (int i = 0; i < 3; ++i) {
        auto line = m_lines[i] = new QLineSeries;
        line->setName(names[i]);
        line->setPen(QPen(QColor(colors[i]), i ? 2 : 1));
        chart->addSeries(line);
        line->attachAxis(m_x);
        line->attachAxis(m_y);
    }
    auto view = new QChartView(chart);
    view->setRenderHint(QPainter::Antialiasing);
    ui->graph->addWidget(view);
}
void MainWindow::plot(double raw, double kalman, double exponential)
{
    ++m_sample;
    const double values[] = {raw, kalman, exponential};
    double low = raw, high = raw;
    for (int i = 0; i < 3; ++i) {
        auto line = m_lines[i];
        line->append(m_sample, values[i]);
        if (line->count() > 100) line->removePoints(0, 1);
        for (int j = 0; j < line->count(); ++j) {
            low = std::min(low, line->at(j).y());
            high = std::max(high, line->at(j).y());
        }
    }
    m_x->setRange(std::max(0, m_sample - 100), std::max(100, m_sample));
    m_y->setRange(low - 1, high + 1);
}
