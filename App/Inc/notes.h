//
// Created by 34283 on 2026/11/8.
//

#ifndef DM_DEV_NOTES_H
#define DM_DEV_NOTES_H

/* ============================================================
 * 蜂鸣器频率宏定义（TIM12, 计数时钟 10 MHz）
 * 公式：ARR = round(10^7 / f) - 1
 * 占空比 50%：CCR ≈ (ARR + 1) / 2
 * 音名全部用降号写法，小写 b 代替 ♭
 * 注意：TIM12 为 16 位，ARR 最大 65535。
 *       [超16位] 项在 10 MHz 下不能直接装入，需降计数时钟。
 * ============================================================ */

#define P0 0

/* ---------- C3 ~ B3 ---------- */
#define C3     76446   /* [超16位] */
#define Db3    72154   /* [超16位] */
#define D3     68105   /* [超16位] */
#define Eb3    64283
#define E3     60675
#define F3     57269
#define Gb3    54053
#define G3     51019
#define Ab3    48157
#define A3     45453
#define Bb3    42902
#define B3     40494

/* ---------- C4 ~ B4 ---------- */
#define C4     38220
#define Db4    36076
#define D4     34052
#define Eb4    32139
#define E4     30336
#define F4     28633
#define Gb4    27026
#define G4     25509
#define Ab4    24078
#define A4     22726
#define Bb4    21450
#define B4     20246

/* ---------- C5 ~ B5 ---------- */
#define C5     19110
#define Db5    18037
#define D5     17025
#define Eb5    16070
#define E5     15168
#define F5     14316
#define Gb5    13513
#define G5     12754
#define Ab5    12038
#define A5     11363
#define Bb5    10725
#define B5     10123

/* ---------- C6 ~ B6 ---------- */
#define C6     9555
#define Db6    9018
#define D6     8512
#define Eb6    8034
#define E6     7583
#define F6     7158
#define Gb6    6756
#define G6     6377
#define Ab6    6019
#define A6     5681
#define Bb6    5362
#define B6     5061

/* ---------- C7 ~ B7 ---------- */
#define C7     4777
#define Db7    4509
#define D7     4256
#define Eb7    4017
#define E7     3792
#define F7     3579
#define Gb7    3378
#define G7     3188
#define Ab7    3009
#define A7     2840
#define Bb7    2681
#define B7     2530

/* ---------- C8 ---------- */
#define C8     2388

void Play_Sound(int time, int note);

void Long_March();



#endif //DM_DEV_NOTES_H
