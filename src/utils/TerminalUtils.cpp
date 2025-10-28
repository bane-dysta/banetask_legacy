#include "utils/TerminalUtils.h"
#include <iostream>
#include <unistd.h>

#ifndef _WIN32
#include <termios.h>
#else
#include <conio.h>
#endif

void TerminalUtils::clearScreen() {
    #ifdef _WIN32
        system("cls");
    #else
        system("clear");
    #endif
}

void TerminalUtils::hideCursor() {
    std::cout << "\033[?25l" << std::flush;
}

void TerminalUtils::showCursor() {
    std::cout << "\033[?25h" << std::flush;
}

void TerminalUtils::moveCursor(int row, int col) {
    std::cout << "\033[" << row << ";" << col << "H" << std::flush;
}

int TerminalUtils::getChar() {
    #ifdef _WIN32
        return _getch();
    #else
        struct termios old, new_;
        tcgetattr(STDIN_FILENO, &old);
        new_ = old;
        new_.c_lflag &= ~(ICANON | ECHO);
        tcsetattr(STDIN_FILENO, TCSANOW, &new_);
        
        int ch = getchar();
        
        // 处理转义序列（方向键等）
        if (ch == 27) { // ESC
            ch = getchar();
            if (ch == 91) { // [
                ch = getchar();
                // 将方向键转换为特殊值
                switch (ch) {
                    case 65: ch = 1001; break; // Up arrow
                    case 66: ch = 1002; break; // Down arrow
                    case 67: ch = 1003; break; // Right arrow
                    case 68: ch = 1004; break; // Left arrow
                    default: ch = 27; break; // 其他情况返回ESC
                }
            } else {
                ch = 27; // 单独的ESC键
            }
        }
        
        tcsetattr(STDIN_FILENO, TCSANOW, &old);
        return ch;
    #endif
}

void TerminalUtils::updateScrollOffset(int currentIndex, int totalItems, int& displayOffset, int maxDisplayLines) {
    // 确保当前选中项在可见区域内
    if (currentIndex < displayOffset) {
        displayOffset = currentIndex;
    } else if (currentIndex >= displayOffset + maxDisplayLines) {
        displayOffset = currentIndex - maxDisplayLines + 1;
    }
    
    // 确保偏移不会超出范围
    if (displayOffset < 0) displayOffset = 0;
    int maxOffset = totalItems - maxDisplayLines;
    if (maxOffset < 0) maxOffset = 0;
    if (displayOffset > maxOffset) displayOffset = maxOffset;
} 