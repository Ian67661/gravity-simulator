#include <iostream>
#include "rlutil.h"
#include <cmath>
int main() {
rlutil::cls();
rlutil::hidecursor();
const int width = 60;
const int y = 12; // 垂直中心位置
std::cout << "波形顯示 - 按 ESC 離開" << std::endl;
// 繪製座標軸
rlutil::setColor(rlutil::GREY);
for (int i = 1; i <= width; i++) {
rlutil::locate(i, y);
std::cout << "-";
}
// 動畫迴圈
int offset = 0;
while (true) {
// 檢查是否按下 ESC
if (kbhit()) {
int key = rlutil::getkey();
if (key == rlutil::KEY_ESCAPE) break;
}
// 繪製正弦波
rlutil::setColor(rlutil::LIGHTBLUE);
for (int x = 1; x <= width; x++) {
// 計算正弦波的 y 座標
double angle = (x + offset) * 0.2;
int wave_y = y + (int)(5 * sin(angle));
rlutil::locate(x, wave_y);
std::cout << "*";
}
rlutil::msleep(50); // 控制動畫速度
// 清除舊的波形
rlutil::setColor(rlutil::BLACK);
for (int x = 1; x <= width; x++) {
for (int dy = -5; dy <= 5; dy++) {
if (dy != 0) { // 不清除座標軸
rlutil::locate(x, y + dy);
std::cout << " ";
}
}
}
offset++;
}
rlutil::showcursor();
rlutil::cls();
return 0;
}
