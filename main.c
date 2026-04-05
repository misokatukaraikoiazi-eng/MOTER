#include <stdio.h>
#include <stdlib.h>  // abs関数用
#include "pico/stdlib.h"
#include "hardware/adc.h"
#include "hardware/pwm.h"
#include "hardware/gpio.h"


// ピン定義
#define JOY_X_PIN 26  // ジョイスティックX軸 (ADC0)
#define JOY_Y_PIN 27  // ジョイスティックY軸 (ADC1)
#define SERVO_PIN 0   // サーボモーターPWM出力
#define MOTOR1_FWD 1  // DCモーター1 正転
#define MOTOR1_REV 2  // DCモーター1 反転
#define MOTOR2_FWD 3  // DCモーター2 正転
#define MOTOR2_REV 4  // DCモーター2 反転
#define BUTTON_A 5    // ボタンA
#define BUTTON_B 6    // ボタンB

// デッドゾーン設定 (ADC値の中央2048からの許容範囲)
#define DEADZONE 100

// サーボ設定 (SG90, 50Hz PWM)
#define SERVO_FREQ 50
#define SERVO_MIN_US 500   // 最小パルス幅 (0度)
#define SERVO_MAX_US 2500  // 最大パルス幅 (180度)
#define SERVO_RANGE (SERVO_MAX_US - SERVO_MIN_US)

// ピンの初期化関数
void init_pins() {
    // ADCの初期化
    adc_init();
    adc_gpio_init(JOY_X_PIN);  // X軸ADC入力
    adc_gpio_init(JOY_Y_PIN);  // Y軸ADC入力

    // サーボ用PWMの初期化
    gpio_set_function(SERVO_PIN, GPIO_FUNC_PWM);
    uint slice_num = pwm_gpio_to_slice_num(SERVO_PIN);
    pwm_set_wrap(slice_num, 20000);  // 50Hz (20ms周期)
    pwm_set_enabled(slice_num, true);

    // DCモーター用GPIOの初期化
    gpio_init(MOTOR1_FWD);
    gpio_set_dir(MOTOR1_FWD, GPIO_OUT);
    gpio_init(MOTOR1_REV);
    gpio_set_dir(MOTOR1_REV, GPIO_OUT);
    gpio_init(MOTOR2_FWD);
    gpio_set_dir(MOTOR2_FWD, GPIO_OUT);
    gpio_init(MOTOR2_REV);
    gpio_set_dir(MOTOR2_REV, GPIO_OUT);

    // ボタン用GPIOの初期化 (プルアップ)
    gpio_init(BUTTON_A);
    gpio_set_dir(BUTTON_A, GPIO_IN);
    gpio_pull_up(BUTTON_A);
    gpio_init(BUTTON_B);
    gpio_set_dir(BUTTON_B, GPIO_IN);
    gpio_pull_up(BUTTON_B);
}

// サーボ角度設定関数 (0-180度)
void set_servo_angle(uint slice_num, float angle) {
    // 角度をパルス幅に変換
    uint duty_us = SERVO_MIN_US + (angle / 180.0) * SERVO_RANGE;
    // PWMデューティ比設定 (レベル = パルス幅μs)
    pwm_set_chan_level(slice_num, pwm_gpio_to_channel(SERVO_PIN), duty_us);
}

int main() {
    // 標準入出力の初期化
    stdio_init_all();

    // ピンの初期化
    init_pins();

    // サーボPWMスライス取得
    uint servo_slice = pwm_gpio_to_slice_num(SERVO_PIN);

    // メインループ
    while (true) {
        // ジョイスティックADC値読み取り
        adc_select_input(0);  // X軸
        uint16_t x = adc_read();
        adc_select_input(1);  // Y軸
        uint16_t y = adc_read();

        // デッドゾーン適用 (中央2048からの差分)
        int16_t dx = x - 2048;
        int16_t dy = y - 2048;
        if (abs(dx) < DEADZONE) dx = 0;
        if (abs(dy) < DEADZONE) dy = 0;

        // ジョイスティック位置に基づくサーボ角度計算
        float angle = 90.0;  // 中央位置 (90度)
        if (dx == 0 && dy == 0) {
            // 真中
            angle = 90.0;
        } else if (dx > 0 && dy == 0) {
            // 右
            angle = 90.0;
        } else if (dx < 0 && dy == 0) {
            // 左
            angle = 90.0;  // 左右は同じ角度？ 仕様では上下左右斜めを検出
        } else if (dx == 0 && dy > 0) {
            // 上
            angle = 0.0;
        } else if (dx == 0 && dy < 0) {
            // 下
            angle = 180.0;
        } else if (dx > 0 && dy > 0) {
            // 右上
            angle = 45.0;
        } else if (dx > 0 && dy < 0) {
            // 右下
            angle = 135.0;
        } else if (dx < 0 && dy > 0) {
            // 左上
            angle = 45.0;  // 斜めは同じ？
        } else if (dx < 0 && dy < 0) {
            // 左下
            angle = 135.0;
        }

        // サーボ角度設定
        set_servo_angle(servo_slice, angle);

        // ボタン状態読み取り
        bool a_pressed = !gpio_get(BUTTON_A);  // プルアップなのでLOWで押下
        bool b_pressed = !gpio_get(BUTTON_B);

        // DCモーター制御
        if (a_pressed && !b_pressed) {
            // ボタンA押下: 正転
            gpio_put(MOTOR1_FWD, 1);
            gpio_put(MOTOR1_REV, 0);
            gpio_put(MOTOR2_FWD, 1);
            gpio_put(MOTOR2_REV, 0);
        } else if (b_pressed && !a_pressed) {
            // ボタンB押下: 反転
            gpio_put(MOTOR1_FWD, 0);
            gpio_put(MOTOR1_REV, 1);
            gpio_put(MOTOR2_FWD, 0);
            gpio_put(MOTOR2_REV, 1);
        } else {
            // 停止
            gpio_put(MOTOR1_FWD, 0);
            gpio_put(MOTOR1_REV, 0);
            gpio_put(MOTOR2_FWD, 0);
            gpio_put(MOTOR2_REV, 0);
        }

        // ループ間隔
        sleep_ms(100);
    }

    return 0;
}