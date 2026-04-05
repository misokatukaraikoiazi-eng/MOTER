# Raspberry Pi Pico SDKのインポート
cmake_minimum_required(VERSION 3.13)
include($ENV{PICO_SDK_PATH}/external/pico_sdk_import.cmake)

# プロジェクト名
project(moter_control C CXX ASM)


# Pico SDKの初期化
pico_sdk_init()

# 実行ファイルの作成
add_executable(moter_control main.c)

# ライブラリのリンク
target_link_libraries(moter_control
    pico_stdlib
    hardware_adc
    hardware_pwm
    hardware_gpio
)

# 追加出力（UF2ファイルなど）の生成
pico_add_extra_outputs(moter_control)