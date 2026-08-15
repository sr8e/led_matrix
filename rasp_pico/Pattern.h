#include <cstdint>

#include <vector>
#include <chrono>

using namespace std::chrono;
using millis_t = std::chrono::milliseconds::rep;

/* LEDマトリックスユニットの個数 */
constexpr size_t DAT_NUM = 3;
/* ユニットの列数 */
constexpr size_t ROW_NUM = 16;
/* ユニット1個当たりの行数 */
constexpr size_t UNIT_COL_NUM = 16;

class Pattern
{
public:
    // 表示パターンの幅
    size_t pattern_width;
    // パターンの2次元配列
    std::vector<std::vector<uint16_t>> pattern;

    // スクロール関係パラメータ
    millis_t pre_scroll_pause_ms;
    millis_t scroll_interval_ms;
    millis_t post_scroll_pause_ms;

    /**
     * 指定された座標のドットを点灯するかどうかを返す
     * @param dat_idx 何枚目のユニットかを指定するインデックス
     * @param row 行のインデックス
     * @param col 列のインデックス
     * @param scr_ofs スクロール表示のオフセット
     */
    bool get_dot_value(size_t dat_idx, size_t row, size_t col, size_t scr_ofs)
    {
        size_t bit_idx = (dat_idx * UNIT_COL_NUM) + col + scr_ofs;
        if (bit_idx >= pattern_width)
        {
            return false;
        }
        size_t word_idx = bit_idx / 16;
        uint16_t val = pattern[row][word_idx];
        size_t bit_mod = 15 - (bit_idx % 16);
        return (val & (1 << bit_mod)) != 0;
    }

    size_t get_scroll_offset(millis_t time_offset)
    {
        if (pattern_width <= (DAT_NUM * UNIT_COL_NUM))
        {
            // ディスプレイの横幅よりパターンの方が狭いのでスクロール不要
            return 0;
        }
        if (time_offset < pre_scroll_pause_ms)
        {
            return 0;
        }
        size_t max_scroll_ofs = pattern_width - (DAT_NUM * UNIT_COL_NUM);
        millis_t max_scroll_time = pre_scroll_pause_ms + (scroll_interval_ms * (max_scroll_ofs - 1));
        if (time_offset < max_scroll_time)
        {
            return ((time_offset - pre_scroll_pause_ms) / scroll_interval_ms) + 1;
        }
        return max_scroll_ofs;
    }

    bool is_expired(millis_t time_offset)
    {
        size_t max_scroll_ofs = pattern_width - (DAT_NUM * UNIT_COL_NUM);
        millis_t max_scroll_time = pre_scroll_pause_ms + (scroll_interval_ms * (max_scroll_ofs - 1));
        return time_offset > (max_scroll_time + post_scroll_pause_ms);
    }
};

/**
 * 複数個のpatternを切り替えて表示する
 */
class Scene
{
public:
    Scene(std::vector<Pattern> patterns) : patterns(patterns)
    {
        reset();
    }

    void reset()
    {
        current_pattern = 0;
        scroll_offset = 0;
        t_start = steady_clock::now();
    }

    void update()
    {
        auto t_now = steady_clock::now();
        millis_t dur_ms = duration_cast<milliseconds>(t_now - t_start).count();
        if (patterns[current_pattern].is_expired(dur_ms))
        {
            t_start = t_now;
            dur_ms = 0;
            current_pattern = (current_pattern + 1) % patterns.size();
        }
        scroll_offset = patterns[current_pattern].get_scroll_offset(dur_ms);
    }

    bool get_dot_value(size_t dat_idx, size_t row, size_t col)
    {
        return patterns[current_pattern].get_dot_value(dat_idx, row, col, scroll_offset);
    }

private:
    std::vector<Pattern> patterns;
    size_t current_pattern;
    size_t scroll_offset;
    steady_clock::time_point t_start;
};

static std::vector<Scene> scenes = {
    Scene({
        {
            // 電車が
            .pattern_width = 48,
            .pattern = {
                {0x0000, 0x0080, 0x0000},
                {0x3ffc, 0x0080, 0x0802},
                {0x0080, 0x3ffe, 0x0405},
                {0x7ffe, 0x0080, 0x0415},
                {0x4082, 0x0ff8, 0x0408},
                {0x5efa, 0x0888, 0x2784},
                {0x4082, 0x0888, 0x1c44},
                {0x1ef8, 0x0ff8, 0x0442},
                {0x0000, 0x0888, 0x0446},
                {0x1ff8, 0x0888, 0x0842},
                {0x1088, 0x0ff8, 0x0840},
                {0x1ff8, 0x0080, 0x1040},
                {0x1088, 0x7fff, 0x1480},
                {0x1ff9, 0x0080, 0x2280},
                {0x0081, 0x0080, 0x0100},
                {0x007f, 0x0080, 0x0000},
            },
            .pre_scroll_pause_ms = 500,
        },
        {
            // きます
            .pattern_width = 48,
            .pattern = {
                {0x0100, 0x0080, 0x0080},
                {0x0088, 0x0040, 0x0040},
                {0x00b0, 0x1078, 0x207e},
                {0x07c0, 0x0fc0, 0x1fc0},
                {0x0044, 0x0040, 0x0040},
                {0x0078, 0x0040, 0x0040},
                {0x0fa0, 0x1070, 0x03c0},
                {0x0010, 0x0fc0, 0x0640},
                {0x0010, 0x0040, 0x0420},
                {0x03e8, 0x0040, 0x0260},
                {0x0418, 0x07c0, 0x01a0},
                {0x0800, 0x0870, 0x0020},
                {0x0800, 0x104c, 0x0040},
                {0x0600, 0x1840, 0x0040},
                {0x01e0, 0x0780, 0x0080},
                {0x0000, 0x0000, 0x0100},
            },
            .pre_scroll_pause_ms = 500,
        },
    }),
    Scene({
        {
            // はつね
            .pattern_width = 48,
            .pattern = {
                {0x0020, 0x0000, 0x1000},
                {0x2010, 0x0000, 0x0800},
                {0x1010, 0x0000, 0x0800},
                {0x1010, 0x0070, 0x0a70},
                {0x121e, 0x0388, 0x4c88},
                {0x11f0, 0x4c04, 0x3d04},
                {0x1010, 0x3002, 0x0a04},
                {0x2010, 0x0002, 0x0c04},
                {0x2010, 0x0002, 0x0804},
                {0x2010, 0x0004, 0x1804},
                {0x2010, 0x0008, 0x183c},
                {0x29f0, 0x0030, 0x2844},
                {0x321c, 0x01c0, 0x4846},
                {0x1212, 0x0000, 0x1838},
                {0x11e0, 0x0000, 0x0800},
                {0x0000, 0x0000, 0x0000},
            },
            .pre_scroll_pause_ms = 500,
        },
        {
            // みく
            .pattern_width = 32,
            .pattern = {
                {0x0000, 0x0020},
                {0x0000, 0x0020},
                {0x0880, 0x0040},
                {0x0780, 0x0040},
                {0x0100, 0x0080},
                {0x0110, 0x0100},
                {0x0108, 0x0200},
                {0x07c8, 0x0400},
                {0x1a38, 0x0200},
                {0x220c, 0x0100},
                {0x4412, 0x0080},
                {0x4410, 0x0040},
                {0x4820, 0x0040},
                {0x3040, 0x0020},
                {0x0080, 0x0020},
                {0x0000, 0x0000},
            },
            .pre_scroll_pause_ms = 500,
        },
    }),
    Scene({
        {
            // 東７
            .pattern_width = 32,
            .pattern = {
                {0x0080, 0x0000},
                {0x0080, 0x1ff8},
                {0x7fff, 0x1008},
                {0x0080, 0x1010},
                {0x1ffc, 0x1010},
                {0x1084, 0x0020},
                {0x1084, 0x0020},
                {0x1ffc, 0x0040},
                {0x1084, 0x0040},
                {0x1ffc, 0x0080},
                {0x01c0, 0x0080},
                {0x02a0, 0x0080},
                {0x0490, 0x0100},
                {0x188c, 0x0100},
                {0x6083, 0x0100},
                {0x0080, 0x0000},
            },
            .pre_scroll_pause_ms = 1000,
        },
        {
            // Ｗ-14a
            .pattern_width = 48,
            .pattern = {
                {0x0000, 0x0000, 0x0000},
                {0x718e, 0x0010, 0x0800},
                {0x2184, 0x0010, 0x1800},
                {0x2184, 0x0030, 0x1800},
                {0x2184, 0x0050, 0x2800},
                {0x2244, 0x0010, 0x283c},
                {0x1248, 0x0010, 0x4842},
                {0x1248, 0xfe10, 0x4802},
                {0x1428, 0x0010, 0x883e},
                {0x1428, 0x0010, 0xfe42},
                {0x0c28, 0x0010, 0x0882},
                {0x0c30, 0x0010, 0x0882},
                {0x0810, 0x0010, 0x0886},
                {0x0810, 0x0010, 0x087a},
                {0x0000, 0x0000, 0x0000},
                {0x0000, 0x0000, 0x0000},
            },
            .pre_scroll_pause_ms = 1000,
        },
        {
            // めろうすふぃあ
            .pattern_width = 112,
            .pattern = {
                {0x0000, 0x0000, 0x0100, 0x0080, 0x0000, 0x0000, 0x0200},
                {0x0080, 0x04e0, 0x00e0, 0x0040, 0x0200, 0x0000, 0x0100},
                {0x0040, 0x0320, 0x0000, 0x207e, 0x01c0, 0x0000, 0x1160},
                {0x1040, 0x0040, 0x0000, 0x1fc0, 0x0040, 0x0000, 0x0f80},
                {0x11e0, 0x0080, 0x08e0, 0x0040, 0x0080, 0x0000, 0x0200},
                {0x1698, 0x0100, 0x0710, 0x0040, 0x0100, 0x0000, 0x0240},
                {0x1884, 0x03f0, 0x0008, 0x03c0, 0x0100, 0x0800, 0x03f0},
                {0x1884, 0x0608, 0x0008, 0x0640, 0x0080, 0x0400, 0x0448},
                {0x2902, 0x0804, 0x0008, 0x0420, 0x0050, 0x0410, 0x0c44},
                {0x2502, 0x1004, 0x0008, 0x0260, 0x044c, 0x0808, 0x1482},
                {0x4202, 0x0004, 0x0010, 0x01a0, 0x4822, 0x0804, 0x2502},
                {0x4604, 0x0008, 0x0010, 0x0020, 0x3027, 0x080c, 0x2202},
                {0x4904, 0x0010, 0x0020, 0x0040, 0x2420, 0x0504, 0x1504},
                {0x3008, 0x0060, 0x0040, 0x0040, 0x0240, 0x0600, 0x1818},
                {0x0030, 0x0380, 0x0080, 0x0080, 0x0180, 0x0200, 0x0060},
                {0x0000, 0x0000, 0x0100, 0x0100, 0x0000, 0x0000, 0x0000},
            },
            .pre_scroll_pause_ms = 500,
            .scroll_interval_ms = 50,
            .post_scroll_pause_ms = 500,
        },
    }),
    Scene({
        {
            // ｻｰｸﾙ主
            .pattern_width = 48,
            .pattern = {
                {0x0000, 0x0000, 0x0100},
                {0x2400, 0x2008, 0x0080},
                {0x2400, 0x2008, 0x0080},
                {0x2400, 0x3e28, 0x3ffe},
                {0x2400, 0x2228, 0x0080},
                {0xfe00, 0x2228, 0x0080},
                {0x243c, 0x4228, 0x0080},
                {0x2400, 0x4429, 0x0080},
                {0x2400, 0x8429, 0x1ffc},
                {0x2400, 0x082a, 0x0080},
                {0x0400, 0x084a, 0x0080},
                {0x0800, 0x104c, 0x0080},
                {0x1000, 0x2048, 0x0080},
                {0x2000, 0x4080, 0x0080},
                {0x0000, 0x0000, 0x7fff},
                {0x0000, 0x0000, 0x0000},
            },
            .pre_scroll_pause_ms = 1500,
        },
        {
            // 離席中
            .pattern_width = 48,
            .pattern = {
                {0x0824, 0x0040, 0x0080},
                {0x0824, 0x0040, 0x0080},
                {0x7f48, 0x1fff, 0x0080},
                {0x267f, 0x1110, 0x3ffe},
                {0x3ac8, 0x1110, 0x2082},
                {0x2b48, 0x1ffe, 0x2082},
                {0x3648, 0x1110, 0x2082},
                {0x3e7e, 0x1110, 0x2082},
                {0x0848, 0x11f0, 0x2082},
                {0x7f48, 0x1040, 0x3ffe},
                {0x497e, 0x17fc, 0x0080},
                {0x5548, 0x1444, 0x0080},
                {0x7b48, 0x2444, 0x0080},
                {0x4148, 0x2444, 0x0080},
                {0x417f, 0x4458, 0x0080},
                {0x4340, 0x0040, 0x0080},
            },
            .pre_scroll_pause_ms = 1500,
        },
    }),
};