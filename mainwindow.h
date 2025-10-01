#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTimer>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QSlider>
#include <QCheckBox>
#include <QDoubleSpinBox>
#include <QStatusBar>
#include <QTextEdit>
#include <QTime>
#include <random>
#include "qcustomplot.h"

class MainWindow : public QMainWindow
{
public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    void setupUI();
    void setupCharts();
    void setupConnections();
    void updateData();
    void applyInertialResponse();
    void addNoiseToSignals();
    void updateStatusDisplay();

    // Данные имитатора
    double current_temperature_;
    double current_humidity_;
    double temperature_setpoint_;
    double humidity_setpoint_;
    double battery_level_;
    double led_brightness_;
    double temperature_time_constant_;
    double humidity_time_constant_;
    double noise_level_;

    // Состояния компонентов
    bool temp_sensor_ok_;
    bool heater_ok_;
    bool humidity_sensor_ok_;
    bool battery_ok_;
    bool power_3v3_ok_;
    bool power_5v_ok_;
    bool power_12v_ok_;

    // Состояния нагрузок
    bool led_strip_on_;
    bool heater_on_;

    // Цвет LED
    int led_red_;
    int led_green_;
    int led_blue_;

    // Таймер
    QTimer *update_timer_;
    QTime start_time_;

    // Генератор случайных чисел
    std::mt19937 rng_;
    std::normal_distribution<double> normal_dist_;

    // Графические элементы
    QStatusBar *status_bar_;

    // Элементы управления - компоненты
    QCheckBox *temp_sensor_check_;
    QCheckBox *heater_check_;
    QCheckBox *humidity_sensor_check_;
    QCheckBox *battery_check_;
    QCheckBox *power_3v3_check_;
    QCheckBox *power_5v_check_;
    QCheckBox *power_12v_check_;

    // Элементы управления - нагрузки
    QCheckBox *led_strip_check_;
    QCheckBox *heater_load_check_;

    // Элементы управления - уставки
    QDoubleSpinBox *temp_setpoint_spin_;
    QDoubleSpinBox *humid_setpoint_spin_;

    // Элементы управления - батарея
    QSlider *battery_slider_;
    QLabel *battery_label_;

    // Элементы управления - LED
    QSlider *led_brightness_slider_;
    QLabel *led_brightness_label_;
    QSpinBox *led_red_spin_;
    QSpinBox *led_green_spin_;
    QSpinBox *led_blue_spin_;
    QLabel *led_color_preview_;

    // Элементы управления - симуляция
    QCheckBox *manual_control_check_;
    QSlider *noise_slider_;
    QLabel *noise_label_;
    QSlider *time_constant_slider_;
    QLabel *time_constant_label_;

    // Графики
    QCustomPlot *temperature_plot_;
    QCustomPlot *humidity_plot_;
    QVector<double> time_data_;
    QVector<double> temperature_data_;
    QVector<double> humidity_data_;
    QVector<double> temp_setpoint_data_;
    QVector<double> humid_setpoint_data_;

    // Статус
    QTextEdit *status_text_;
    QLabel *data_rate_label_;

    static const int MAX_DATA_POINTS = 200;
    double time_counter_;
};

#endif // MAINWINDOW_H
