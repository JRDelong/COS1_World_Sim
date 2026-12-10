#define NOMINMAX
#include <windows.h>

#include "ConsoleUI.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include "DiplomacySystem.h"

namespace ConsoleUI {

    void ClearConsole() {
        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        CONSOLE_SCREEN_BUFFER_INFO csbi;
        DWORD written = 0;

        if (GetConsoleScreenBufferInfo(hOut, &csbi)) {
            DWORD cellCount = static_cast<DWORD>(csbi.dwSize.X) * static_cast<DWORD>(csbi.dwSize.Y);
            COORD home = { 0, 0 };
            FillConsoleOutputCharacterA(hOut, ' ', cellCount, home, &written);
            FillConsoleOutputAttribute(hOut, csbi.wAttributes, cellCount, home, &written);
            SetConsoleCursorPosition(hOut, home);
        }
    }

    void MoveCursorWindowTop() {
        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        CONSOLE_SCREEN_BUFFER_INFO csbi;
        if (GetConsoleScreenBufferInfo(hOut, &csbi)) {
            COORD topLeft = { csbi.srWindow.Left, csbi.srWindow.Top };
            SetConsoleCursorPosition(hOut, topLeft);
        }
    }

    void SetCursorVisible(bool visible) {
        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        CONSOLE_CURSOR_INFO cursorInfo;
        if (GetConsoleCursorInfo(hOut, &cursorInfo)) {
            cursorInfo.bVisible = visible ? TRUE : FALSE;
            SetConsoleCursorInfo(hOut, &cursorInfo);
        }
    }

    int GetVisibleConsoleWidth() {
        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        CONSOLE_SCREEN_BUFFER_INFO csbi;
        if (GetConsoleScreenBufferInfo(hOut, &csbi)) {
            int width = csbi.srWindow.Right - csbi.srWindow.Left + 1;
            if (width > 20) {
                return width - 1;
            }
        }
        return 119;
    }

    int GetVisibleConsoleHeight() {
        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        CONSOLE_SCREEN_BUFFER_INFO csbi;
        if (GetConsoleScreenBufferInfo(hOut, &csbi)) {
            int height = csbi.srWindow.Bottom - csbi.srWindow.Top + 1;
            if (height > 10) {
                return height;
            }
        }
        return 30;
    }

    void AppendWrappedPaddedLine(std::vector<std::string>& lines,
        const std::string& text,
        int width,
        const std::string& wrapIndent) {
        if (text.empty()) {
            lines.push_back(std::string(static_cast<std::size_t>(width), ' '));
            return;
        }

        std::size_t pos = 0;
        bool firstLine = true;
        while (pos < text.size()) {
            std::string prefix = firstLine ? "" : wrapIndent;
            int avail = width - static_cast<int>(prefix.size());
            if (avail <= 10) {
                avail = width;
                prefix.clear();
            }

            std::size_t take = std::min<std::size_t>(static_cast<std::size_t>(avail), text.size() - pos);
            if (pos + take < text.size()) {
                std::size_t lastSpace = text.rfind(' ', pos + take);
                if (lastSpace != std::string::npos && lastSpace > pos) {
                    take = lastSpace - pos;
                }
            }

            std::string row = prefix + text.substr(pos, take);
            if (static_cast<int>(row.size()) < width) {
                row.append(static_cast<std::size_t>(width - static_cast<int>(row.size())), ' ');
            }
            lines.push_back(row);

            pos += take;
            while (pos < text.size() && text[pos] == ' ') {
                ++pos;
            }
            firstLine = false;
        }
    }

    void PauseForEnter(const std::string& prompt) {
        std::cout << "\n" << prompt;
        std::string dummy;
        std::getline(std::cin, dummy);
    }

    void PrintBoxMenu(const std::string& title,
        const std::string& subtitle,
        const std::vector<std::string>& options) {
        ClearConsole();
        std::cout << "===============================================\n";
        std::cout << "  " << title << "\n";
        if (!subtitle.empty()) {
            std::cout << "  " << subtitle << "\n";
        }
        std::cout << "===============================================\n";
        for (size_t i = 0; i < options.size(); ++i) {
            std::cout << "  [" << (i + 1) << "] " << options[i] << "\n";
        }
        std::cout << "-----------------------------------------------\n";
        std::cout << "Select an option: ";
    }

    bool TryParseChoice(const std::string& input, int min, int max, int& outChoice) {
        if (input.empty()) {
            return false;
        }
        char* endPtr = nullptr;
        long val = std::strtol(input.c_str(), &endPtr, 10);
        if (endPtr != input.c_str() && *endPtr == '\0' && val >= min && val <= max) {
            outChoice = static_cast<int>(val);
            return true;
        }
        return false;
    }

}
