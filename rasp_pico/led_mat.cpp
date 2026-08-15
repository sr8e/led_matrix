#include <cstdio>
#include <chrono>

#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "hardware/sync.h"

#include "Pattern.h"

/* 使用するピン */
static constexpr uint32_t CLK_PIN = 0;
static constexpr uint32_t COMMIT_PIN = 1;
static constexpr uint32_t DAT_PINS[DAT_NUM] = {2, 3, 4};
static constexpr uint32_t ROW_PINS[ROW_NUM] = {16, 17, 18, 19, 20, 21, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6};
static constexpr uint32_t SCENE_PIN = 28;

/* ダイナミック点灯の1行あたり点灯時間 */
static constexpr uint32_t PULSE_LEN_PER_ROW_US = 1000U;
/* ユニットへのデータ転送のクロック周期 */
static constexpr int32_t CLK_CYCLE_US = PULSE_LEN_PER_ROW_US / UNIT_COL_NUM;
/* 行切り替え時のインターバル */
static constexpr uint32_t INTV_BETWEEN_ROW_US = 5U;

/** 現在どのドットを表示しているかを保持する変数 */
static size_t cur_col = 0;
static size_t cur_row = 0;
static size_t scene_idx = 0;

/** ハード割り込みのチャタ防止 */
static constexpr duration DEBOUNCE_THRES = milliseconds(100); // タクトスイッチが長めにチャタる気がする
static steady_clock::time_point debounce_since{};

void gpio_interrupt(uint, uint32_t irq_flag)
{
    // 一応割り込み禁止しておく
    uint32_t state = save_and_disable_interrupts();

    // チャタ防止
    steady_clock::time_point now = steady_clock::now();
    if ((now - debounce_since) < DEBOUNCE_THRES)
    {
        // 割り込みフラグ復元
        restore_interrupts_from_disabled(state);
        return;
    }
    debounce_since = now;

    if (irq_flag == GPIO_IRQ_EDGE_RISE)
    {
        // 立ち上がりの場合は何もしない(ボタンを離した場合のチャタ対策)
        restore_interrupts_from_disabled(state);
        return;
    }

    scene_idx = (scene_idx + 1) % scenes.size();
    scenes[scene_idx].reset();

    restore_interrupts_from_disabled(state);
}

/** タイマー割り込みハンドラ */
bool clk_interrupt(repeating_timer_t *rt)
{
    // 一応割り込み禁止しておく
    uint32_t state = save_and_disable_interrupts();

    // clockを下ろす
    gpio_put(CLK_PIN, 0);
    gpio_put(COMMIT_PIN, 0);

    for (size_t dat_idx = 0; dat_idx < DAT_NUM; dat_idx++)
    {
        gpio_put(DAT_PINS[dat_idx], scenes[scene_idx].get_dot_value(dat_idx, cur_row, cur_col));
    }

    cur_col = (cur_col + 1) % UNIT_COL_NUM;
    if (cur_col == 0)
    {
        // 1行送り終わったのでCOMMITピンを立てる
        gpio_put(COMMIT_PIN, 1);
        // 前の行のピンを下ろす
        gpio_put(ROW_PINS[(cur_row + 15) % 16], 0);

        gpio_put(CLK_PIN, 1);
        // 次の行を出すまで若干待つ(にじみ防止)
        sleep_us(INTV_BETWEEN_ROW_US);
        gpio_put(ROW_PINS[cur_row], 1);
        cur_row = (cur_row + 1) % ROW_NUM;

        if (cur_row == 0)
        {
            // パターン更新
            scenes[scene_idx].update();
        }
    }
    else
    {
        gpio_put(CLK_PIN, 1);
    }

    // 割り込みフラグ復元
    restore_interrupts_from_disabled(state);
    return true;
}

/** GPIOピンの初期化と入出力方向をセットする */
void init_and_set(uint pin, bool dir)
{
    gpio_init(pin);
    gpio_set_dir(pin, dir);
}

int main()
{
    // ピン初期化
    init_and_set(CLK_PIN, GPIO_OUT);
    init_and_set(COMMIT_PIN, GPIO_OUT);
    init_and_set(SCENE_PIN, GPIO_IN);

    for (uint dat_pin : DAT_PINS)
    {
        init_and_set(dat_pin, GPIO_OUT);
    }

    for (uint row_pin : ROW_PINS)
    {
        init_and_set(row_pin, GPIO_OUT);
    }

    /*
     * 割り込みタイマ開始
     * 第一引数は負にしてハンドラの実行時間に依らず割り込みが入るようにする
     */
    repeating_timer_t rt;
    bool ret = add_repeating_timer_us(-CLK_CYCLE_US, clk_interrupt, nullptr, &rt);

    /*
     * ハードウェア割り込み設定
     * SCENE_PINの立上がり、立下りエッジで発動
     */
    gpio_set_irq_enabled_with_callback(SCENE_PIN, GPIO_IRQ_EDGE_RISE | GPIO_IRQ_EDGE_FALL, true, gpio_interrupt);

    while (true)
        ;
}
