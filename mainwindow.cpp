#include "mainwindow.h"
#include <QtMath>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , current_temperature_(20.0)
    , current_humidity_(50.0)
    , temperature_setpoint_(22.0)
    , humidity_setpoint_(55.0)
    , battery_level_(85.0)
    , led_brightness_(100.0)
    , temperature_time_constant_(5.0)
    , humidity_time_constant_(8.0)
    , noise_level_(0.1)
    , temp_sensor_ok_(true)
    , heater_ok_(true)
    , humidity_sensor_ok_(true)
    , battery_ok_(true)
    , power_3v3_ok_(true)
    , power_5v_ok_(true)
    , power_12v_ok_(true)
    , led_strip_on_(false)
    , heater_on_(false)
    , led_red_(0)
    , led_green_(255)
    , led_blue_(0)
    , rng_(std::random_device{}())
    , normal_dist_(0.0, 1.0)
    , time_counter_(0.0)
{
    setupUI();
    setupCharts();
    setupConnections();

    update_timer_ = new QTimer(this);
    connect(update_timer_, &QTimer::timeout, [this]() {
        this->updateData();
    });
    update_timer_->start(100); // 10 Hz update rate

    start_time_ = QTime::currentTime();
    updateStatusDisplay();
}

void MainWindow::setupUI()
{
    setWindowTitle("CAN Simulator - Виртуальное устройство");
    setMinimumSize(1400, 900);

    QWidget *central_widget = new QWidget(this);
    setCentralWidget(central_widget);

    // Главный layout - разделение на левую и правую части
    QHBoxLayout *main_layout = new QHBoxLayout(central_widget);

    // === ЛЕВАЯ ЧАСТЬ - УПРАВЛЕНИЕ И СТАТУС ===
    QWidget *left_widget = new QWidget();
    left_widget->setMaximumWidth(400);
    QVBoxLayout *left_layout = new QVBoxLayout(left_widget);

    // 1. Группа состояния компонентов
    QGroupBox *component_group = new QGroupBox("Состояние компонентов");
    QGridLayout *component_layout = new QGridLayout(component_group);

    temp_sensor_check_ = new QCheckBox("Датчик температуры");
    heater_check_ = new QCheckBox("Нагреватель");
    humidity_sensor_check_ = new QCheckBox("Датчик влажности");
    battery_check_ = new QCheckBox("Аккумулятор");
    power_3v3_check_ = new QCheckBox("Питание 3.3В");
    power_5v_check_ = new QCheckBox("Питание 5В");
    power_12v_check_ = new QCheckBox("Питание 12В");

    // Установка начальных значений
    temp_sensor_check_->setChecked(true);
    heater_check_->setChecked(true);
    humidity_sensor_check_->setChecked(true);
    battery_check_->setChecked(true);
    power_3v3_check_->setChecked(true);
    power_5v_check_->setChecked(true);
    power_12v_check_->setChecked(true);

    component_layout->addWidget(temp_sensor_check_, 0, 0);
    component_layout->addWidget(heater_check_, 1, 0);
    component_layout->addWidget(humidity_sensor_check_, 2, 0);
    component_layout->addWidget(battery_check_, 0, 1);
    component_layout->addWidget(power_3v3_check_, 1, 1);
    component_layout->addWidget(power_5v_check_, 2, 1);
    component_layout->addWidget(power_12v_check_, 0, 2);

    // 2. Группа состояния нагрузок
    QGroupBox *load_group = new QGroupBox("Состояние нагрузок");
    QGridLayout *load_layout = new QGridLayout(load_group);

    led_strip_check_ = new QCheckBox("Светодиодная лента");
    heater_load_check_ = new QCheckBox("Нагреватель включен");

    load_layout->addWidget(led_strip_check_, 0, 0);
    load_layout->addWidget(heater_load_check_, 1, 0);

    // 3. Группа уставок
    QGroupBox *setpoints_group = new QGroupBox("Уставки управления");
    QGridLayout *setpoints_layout = new QGridLayout(setpoints_group);

    setpoints_layout->addWidget(new QLabel("Температура (°C):"), 0, 0);
    temp_setpoint_spin_ = new QDoubleSpinBox();
    temp_setpoint_spin_->setRange(15.0, 35.0);
    temp_setpoint_spin_->setValue(22.0);
    temp_setpoint_spin_->setSingleStep(0.5);
    setpoints_layout->addWidget(temp_setpoint_spin_, 0, 1);

    setpoints_layout->addWidget(new QLabel("Влажность (%):"), 1, 0);
    humid_setpoint_spin_ = new QDoubleSpinBox();
    humid_setpoint_spin_->setRange(30.0, 80.0);
    humid_setpoint_spin_->setValue(55.0);
    humid_setpoint_spin_->setSingleStep(1.0);
    setpoints_layout->addWidget(humid_setpoint_spin_, 1, 1);

    // 4. Группа батареи
    QGroupBox *battery_group = new QGroupBox("Аккумулятор");
    QVBoxLayout *battery_layout = new QVBoxLayout(battery_group);

    // Визуальный индикатор батареи
    QWidget *battery_widget = new QWidget();
    battery_widget->setFixedHeight(60);
    QVBoxLayout *battery_visual_layout = new QVBoxLayout(battery_widget);

    // Иконка батареи
    QLabel *battery_icon = new QLabel();
    battery_icon->setFixedSize(80, 30);
    battery_icon->setStyleSheet(
        "border: 2px solid #333;"
        "border-radius: 4px;"
        "background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #ff4444, stop:0.2 #ffaa00, stop:0.5 #ffff00, stop:0.8 #aaff00, stop:1 #44ff44);"
    );

    // Контакт батареи
    QLabel *battery_contact = new QLabel();
    battery_contact->setFixedSize(6, 12);
    battery_contact->setStyleSheet("background: #333; border-radius: 2px;");

    QHBoxLayout *battery_container = new QHBoxLayout();
    battery_container->addStretch();
    battery_container->addWidget(battery_icon);
    battery_container->addWidget(battery_contact);
    battery_container->addStretch();

    // Уровень заряда с цветовой индикацией
    battery_label_ = new QLabel("85%");
    battery_label_->setAlignment(Qt::AlignCenter);
    battery_label_->setStyleSheet(
        "font-size: 18px;"
        "font-weight: bold;"
        "color: #44ff44;"
        "padding: 5px;"
        "background: #f0f0f0;"
        "border-radius: 8px;"
    );

    // Слайдер
    battery_slider_ = new QSlider(Qt::Horizontal);
    battery_slider_->setRange(0, 100);
    battery_slider_->setValue(85);
    battery_slider_->setStyleSheet(
        "QSlider::groove:horizontal {"
        "    border: 1px solid #999;"
        "    height: 8px;"
        "    background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #ff4444, stop:0.2 #ffaa00, stop:0.5 #ffff00, stop:0.8 #aaff00, stop:1 #44ff44);"
        "    border-radius: 4px;"
        "}"
        "QSlider::handle:horizontal {"
        "    background: #fff;"
        "    border: 2px solid #333;"
        "    width: 16px;"
        "    margin: -6px 0;"
        "    border-radius: 8px;"
        "}"
    );

    battery_visual_layout->addLayout(battery_container);
    battery_visual_layout->addWidget(battery_label_);

    battery_layout->addWidget(battery_widget);
    battery_layout->addWidget(battery_slider_);

    // Текстовый статус
    QLabel *battery_status = new QLabel("Нормальный заряд");
    battery_status->setAlignment(Qt::AlignCenter);
    battery_status->setStyleSheet("color: #666; font-style: italic;");
    battery_layout->addWidget(battery_status);

    // 5. Группа LED управления
    QGroupBox *led_group = new QGroupBox("Светодиодная лента");
    QGridLayout *led_layout = new QGridLayout(led_group);

    led_layout->addWidget(new QLabel("Яркость:"), 0, 0);
    led_brightness_slider_ = new QSlider(Qt::Horizontal);
    led_brightness_slider_->setRange(0, 100);
    led_brightness_slider_->setValue(100);
    led_brightness_label_ = new QLabel("100%");
    led_layout->addWidget(led_brightness_slider_, 0, 1);
    led_layout->addWidget(led_brightness_label_, 0, 2);

    led_layout->addWidget(new QLabel("Красный:"), 1, 0);
    led_red_spin_ = new QSpinBox();
    led_red_spin_->setRange(0, 255);
    led_red_spin_->setValue(0);
    led_layout->addWidget(led_red_spin_, 1, 1);

    led_layout->addWidget(new QLabel("Зеленый:"), 2, 0);
    led_green_spin_ = new QSpinBox();
    led_green_spin_->setRange(0, 255);
    led_green_spin_->setValue(255);
    led_layout->addWidget(led_green_spin_, 2, 1);

    led_layout->addWidget(new QLabel("Синий:"), 3, 0);
    led_blue_spin_ = new QSpinBox();
    led_blue_spin_->setRange(0, 255);
    led_blue_spin_->setValue(0);
    led_layout->addWidget(led_blue_spin_, 3, 1);

    led_color_preview_ = new QLabel();
    led_color_preview_->setFixedSize(60, 30);
    led_color_preview_->setStyleSheet("background-color: rgb(0, 255, 0); border: 2px solid black;");
    led_color_preview_->setAlignment(Qt::AlignCenter);
    led_layout->addWidget(led_color_preview_, 1, 2, 3, 1);

    // 6. Группа статуса системы
    QGroupBox *status_group = new QGroupBox("Статус системы");
    QVBoxLayout *status_layout = new QVBoxLayout(status_group);

    data_rate_label_ = new QLabel("Частота обновления: 0 Hz");
    data_rate_label_->setAlignment(Qt::AlignCenter);

    status_text_ = new QTextEdit();
    status_text_->setReadOnly(true);
    status_text_->setMaximumHeight(200);

    status_layout->addWidget(data_rate_label_);
    status_layout->addWidget(status_text_);

    // Сборка левой части
    left_layout->addWidget(component_group);
    left_layout->addWidget(load_group);
    left_layout->addWidget(setpoints_group);
    left_layout->addWidget(battery_group);
    left_layout->addWidget(led_group);
    left_layout->addWidget(status_group);
    left_layout->addStretch();

    // === ПРАВАЯ ЧАСТЬ - ГРАФИКИ ===
    QWidget *right_widget = new QWidget();
    QVBoxLayout *right_layout = new QVBoxLayout(right_widget);

    // График температуры
    QGroupBox *temp_chart_group = new QGroupBox("График температуры");
    QVBoxLayout *temp_chart_layout = new QVBoxLayout(temp_chart_group);
    temperature_plot_ = new QCustomPlot();
    temperature_plot_->setMinimumHeight(300);
    temp_chart_layout->addWidget(temperature_plot_);

    // График влажности
    QGroupBox *humid_chart_group = new QGroupBox("График влажности");
    QVBoxLayout *humid_chart_layout = new QVBoxLayout(humid_chart_group);
    humidity_plot_ = new QCustomPlot();
    humidity_plot_->setMinimumHeight(300);
    humid_chart_layout->addWidget(humidity_plot_);

    // Сборка правой части
    right_layout->addWidget(temp_chart_group);
    right_layout->addWidget(humid_chart_group);

    // Сборка главного layout
    main_layout->addWidget(left_widget);
    main_layout->addWidget(right_widget);

    // Статус бар
    status_bar_ = new QStatusBar(this);
    setStatusBar(status_bar_);
    status_bar_->showMessage("CAN Simulator запущен и готов к работе");
}

void MainWindow::setupCharts()
{
    // Настройка графика температуры
    temperature_plot_->addGraph();
    temperature_plot_->addGraph();
    temperature_plot_->graph(0)->setPen(QPen(Qt::blue, 2));
    temperature_plot_->graph(0)->setName("Текущая температура");
    temperature_plot_->graph(1)->setPen(QPen(Qt::red, 2, Qt::DashLine));
    temperature_plot_->graph(1)->setName("Уставка температуры");

    temperature_plot_->xAxis->setLabel("Время (секунды)");
    temperature_plot_->yAxis->setLabel("Температура (°C)");
    temperature_plot_->yAxis->setRange(15, 35);
    temperature_plot_->legend->setVisible(true);
    temperature_plot_->legend->setBrush(QBrush(QColor(255,255,255,230)));

    // Настройка графика влажности
    humidity_plot_->addGraph();
    humidity_plot_->addGraph();
    humidity_plot_->graph(0)->setPen(QPen(QColor(0, 150, 0), 2));
    humidity_plot_->graph(0)->setName("Текущая влажность");
    humidity_plot_->graph(1)->setPen(QPen(Qt::red, 2, Qt::DashLine));
    humidity_plot_->graph(1)->setName("Уставка влажности");

    humidity_plot_->xAxis->setLabel("Время (секунды)");
    humidity_plot_->yAxis->setLabel("Влажность (%)");
    humidity_plot_->yAxis->setRange(30, 80);
    humidity_plot_->legend->setVisible(true);
    humidity_plot_->legend->setBrush(QBrush(QColor(255,255,255,230)));
}

void MainWindow::setupConnections()
{
    // Подключение уставок
    connect(temp_setpoint_spin_, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            [this](double value) {
                temperature_setpoint_ = value;
                status_bar_->showMessage(QString("Уставка температуры установлена: %1 °C").arg(value));
            });

    connect(humid_setpoint_spin_, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            [this](double value) {
                humidity_setpoint_ = value;
                status_bar_->showMessage(QString("Уставка влажности установлена: %1 %").arg(value));
            });

    // Подключение батареи
    connect(battery_slider_, &QSlider::valueChanged,
            [this](int value) {
                battery_level_ = value;
                battery_label_->setText(QString("%1%").arg(value));
                status_bar_->showMessage(QString("Уровень заряда АКБ: %1%").arg(value));
            });

    // Подключение LED
    connect(led_brightness_slider_, &QSlider::valueChanged,
            [this](int value) {
                led_brightness_ = value;
                led_brightness_label_->setText(QString("%1%").arg(value));
            });

    // Подключение цвета LED
    connect(led_red_spin_, QOverload<int>::of(&QSpinBox::valueChanged), [this]() {
        led_red_ = led_red_spin_->value();
        QString style = QString("background-color: rgb(%1, %2, %3); border: 2px solid black;")
                       .arg(led_red_).arg(led_green_).arg(led_blue_);
        led_color_preview_->setStyleSheet(style);
    });

    connect(led_green_spin_, QOverload<int>::of(&QSpinBox::valueChanged), [this]() {
        led_green_ = led_green_spin_->value();
        QString style = QString("background-color: rgb(%1, %2, %3); border: 2px solid black;")
                       .arg(led_red_).arg(led_green_).arg(led_blue_);
        led_color_preview_->setStyleSheet(style);
    });

    connect(led_blue_spin_, QOverload<int>::of(&QSpinBox::valueChanged), [this]() {
        led_blue_ = led_blue_spin_->value();
        QString style = QString("background-color: rgb(%1, %2, %3); border: 2px solid black;")
                       .arg(led_red_).arg(led_green_).arg(led_blue_);
        led_color_preview_->setStyleSheet(style);
    });

    // Подключение состояний компонентов
    connect(temp_sensor_check_, &QCheckBox::stateChanged, [this]() {
        temp_sensor_ok_ = temp_sensor_check_->isChecked();
        status_bar_->showMessage(QString("Датчик температуры: %1").arg(temp_sensor_ok_ ? "Исправен" : "Неисправен"));
    });

    connect(heater_check_, &QCheckBox::stateChanged, [this]() {
        heater_ok_ = heater_check_->isChecked();
        status_bar_->showMessage(QString("Нагреватель: %1").arg(heater_ok_ ? "Исправен" : "Неисправен"));
    });

    connect(led_strip_check_, &QCheckBox::stateChanged, [this]() {
        led_strip_on_ = led_strip_check_->isChecked();
        status_bar_->showMessage(QString("Светодиодная лента: %1").arg(led_strip_on_ ? "ВКЛ" : "ВЫКЛ"));
    });

    connect(heater_load_check_, &QCheckBox::stateChanged, [this]() {
        heater_on_ = heater_load_check_->isChecked();
        status_bar_->showMessage(QString("Нагреватель: %1").arg(heater_on_ ? "ВКЛ" : "ВЫКЛ"));
    });
}

void MainWindow::updateData()
{
    static int update_count = 0;
    static QTime last_rate_time = QTime::currentTime();

    // Применяем инерционный отклик
    applyInertialResponse();

    // Добавляем шум к сигналам
    addNoiseToSignals();

    // Обновление графиков
    time_counter_ += 0.1;

    time_data_.append(time_counter_);
    temperature_data_.append(current_temperature_);
    humidity_data_.append(current_humidity_);
    temp_setpoint_data_.append(temperature_setpoint_);
    humid_setpoint_data_.append(humidity_setpoint_);

    // Ограничение количества точек
    if (time_data_.size() > MAX_DATA_POINTS) {
        time_data_.remove(0);
        temperature_data_.remove(0);
        humidity_data_.remove(0);
        temp_setpoint_data_.remove(0);
        humid_setpoint_data_.remove(0);
    }

    // Обновление графика температуры
    temperature_plot_->graph(0)->setData(time_data_, temperature_data_);
    temperature_plot_->graph(1)->setData(time_data_, temp_setpoint_data_);
    temperature_plot_->xAxis->setRange(time_counter_ - 30, time_counter_ + 2);
    temperature_plot_->replot();

    // Обновление графика влажности
    humidity_plot_->graph(0)->setData(time_data_, humidity_data_);
    humidity_plot_->graph(1)->setData(time_data_, humid_setpoint_data_);
    humidity_plot_->xAxis->setRange(time_counter_ - 30, time_counter_ + 2);
    humidity_plot_->replot();

    // Обновление частоты обновления
    update_count++;
    QTime current_time = QTime::currentTime();
    int elapsed = last_rate_time.msecsTo(current_time);

    if (elapsed >= 1000) {
        double rate = (update_count * 1000.0) / elapsed;
        data_rate_label_->setText(QString("Частота обновления: %1 Hz").arg(rate, 0, 'f', 1));
        update_count = 0;
        last_rate_time = current_time;
    }

    // Обновление статуса
    updateStatusDisplay();
}

void MainWindow::applyInertialResponse()
{
    // Инерционный отклик первого порядка для температуры
    double alpha_temp = 1.0 - exp(-0.1 / temperature_time_constant_);
    current_temperature_ += alpha_temp * (temperature_setpoint_ - current_temperature_);

    // Инерционный отклик для влажности
    double alpha_humid = 1.0 - exp(-0.1 / humidity_time_constant_);
    current_humidity_ += alpha_humid * (humidity_setpoint_ - current_humidity_);
}

void MainWindow::addNoiseToSignals()
{
    // Добавляем шум к температуре
    double temp_noise = normal_dist_(rng_) * noise_level_;
    current_temperature_ += temp_noise;

    // Добавляем шум к влажности
    double humid_noise = normal_dist_(rng_) * noise_level_ * 2;
    current_humidity_ += humid_noise;

    // Ограничиваем значения
    current_temperature_ = qBound(15.0, current_temperature_, 35.0);
    current_humidity_ = qBound(30.0, current_humidity_, 80.0);
}

void MainWindow::updateStatusDisplay()
{
    QString status;
    status += "=== ТЕКУЩИЕ ПОКАЗАНИЯ ===\n";
    status += QString("• Температура: %1 °C\n").arg(current_temperature_, 0, 'f', 1);
    status += QString("• Влажность: %1 %%\n").arg(current_humidity_, 0, 'f', 1);
    status += QString("• Заряд АКБ: %1 %%\n\n").arg(battery_level_, 0, 'f', 0);

    status += "=== УСТАВКИ ===\n";
    status += QString("• Температура: %1 °C\n").arg(temperature_setpoint_, 0, 'f', 1);
    status += QString("• Влажность: %1 %%\n\n").arg(humidity_setpoint_, 0, 'f', 1);

    status += "=== СОСТОЯНИЕ СИСТЕМЫ ===\n";
    status += QString("• Светодиодная лента: %1\n").arg(led_strip_on_ ? "ВКЛ" : "ВЫКЛ");
    status += QString("• Нагреватель: %1\n").arg(heater_on_ ? "ВКЛ" : "ВЫКЛ");
    status += QString("• Цвет LED: RGB(%1,%2,%3)\n").arg(led_red_).arg(led_green_).arg(led_blue_);
    status += QString("• Яркость LED: %1%%\n").arg(led_brightness_, 0, 'f', 0);

    status_text_->setPlainText(status);
}

MainWindow::~MainWindow()
{
    delete update_timer_;
}
