/*
 * @Author       : yyl
 * @Date         : 2026-02-28 22:59:04
 * @LastEditors  : yyl
 * @FilePath     : \test1\components\cemera\cemera.h
 * @LastEditTime : 2026-03-10 20:54:18
 * @Descripttion :
 * code bless us
 */
#ifndef CAMERA_H
#define CAMERA_H

void camera_init(void);
void camera_capture(void);

#define XCLK_FREQ_HZ 15000000 // GC2145不能调高

#endif // CEMERA_H
