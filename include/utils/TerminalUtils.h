#ifndef TERMINAL_UTILS_H
#define TERMINAL_UTILS_H

/**
 * @class TerminalUtils
 * @brief 提供终端控制相关的工具函数
 * 
 * 此类提供了清屏、光标控制、按键获取等终端操作功能
 */
class TerminalUtils {
public:
    /**
     * 清屏
     */
    static void clearScreen();
    
    /**
     * 隐藏光标
     */
    static void hideCursor();
    
    /**
     * 显示光标
     */
    static void showCursor();
    
    /**
     * 移动光标到指定位置
     * @param row 行号
     * @param col 列号
     */
    static void moveCursor(int row, int col);
    
    /**
     * 获取单个按键输入（无需回车）
     * @return 按键码，方向键转换为特殊值（1001-1004）
     */
    static int getChar();
    
    /**
     * 更新滚动窗口的显示偏移量
     * @param currentIndex 当前选中项的索引
     * @param totalItems 总项目数
     * @param displayOffset 当前的显示偏移量（将被更新）
     * @param maxDisplayLines 最大显示行数
     */
    static void updateScrollOffset(int currentIndex, int totalItems, int& displayOffset, int maxDisplayLines = 20);
};

#endif // TERMINAL_UTILS_H 