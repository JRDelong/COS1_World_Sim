#include "ConsoleUI.h"
#include <iostream>
#include <cstdlib>
#include <windows.h>

namespace ConsoleUI {

    void ClearConsole() {
        system("cls");
    }

    void ClearScreen() {
        system("cls");
    }

    void SetCursorVisible(bool visible) {
        HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
        CONSOLE_CURSOR_INFO cursorInfo;
        if (GetConsoleCursorInfo(out, &cursorInfo)) {
            cursorInfo.bVisible = visible ? TRUE : FALSE;
            SetConsoleCursorInfo(out, &cursorInfo);
        }
    }

    void PauseForEnter(const std::string& prompt) {
        std::cout << prompt;
        std::string dummy;
        std::getline(std::cin, dummy);
    }

    int GetVisibleConsoleWidth() {
        CONSOLE_SCREEN_BUFFER_INFO csbi;
        if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &csbi)) {
            return csbi.srWindow.Right - csbi.srWindow.Left + 1;
        }
        return 80;
    }

    int GetVisibleConsoleHeight() {
        CONSOLE_SCREEN_BUFFER_INFO csbi;
        if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &csbi)) {
            return csbi.srWindow.Bottom - csbi.srWindow.Top + 1;
        }
        return 25;
    }

    void PrintHeader(const std::string& title) {
        std::cout << "============================================================\n";
        std::cout << "  " << title << "\n";
        std::cout << "============================================================\n";
    }

    void PrintDivider() {
        std::cout << "------------------------------------------------------------\n";
    }

    void PauseWithMessage(const std::string& message) {
        if (!message.empty()) {
            std::cout << "\n  " << message << "\n";
        }
        PauseForEnter("  Press Enter to continue...");
    }

    bool TryParseChoice(const std::string& input, int& outChoice) {
        if (input.empty()) {
            return false;
        }

        size_t idx = 0;
        if (input[0] == '-' || input[0] == '+') {
            idx = 1;
        }
        if (idx >= input.size()) {
            return false;
        }

        for (; idx < input.size(); ++idx) {
            if (input[idx] < '0' || input[idx] > '9') {
                return false;
            }
        }

        outChoice = std::stoi(input);
        return true;
    }

    bool TryParseChoice(const std::string& input, int minVal, int maxVal, int& outChoice) {
        int parsed = 0;
        if (!TryParseChoice(input, parsed)) {
            return false;
        }
        if (parsed < minVal || parsed > maxVal) {
            return false;
        }
        outChoice = parsed;
        return true;
    }

}



