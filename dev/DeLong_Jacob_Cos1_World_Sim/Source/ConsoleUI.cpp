#include "ConsoleUI.h"
#include <iostream>
#include <cstdlib>
#include <windows.h>
#include "PersonalitySystem.h"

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
            int width = csbi.srWindow.Right - csbi.srWindow.Left + 1;
            return width > 20 ? width : 80;
        }
        return 80;
    }

    int GetVisibleConsoleHeight() {
        CONSOLE_SCREEN_BUFFER_INFO csbi;
        if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &csbi)) {
            int height = csbi.srWindow.Bottom - csbi.srWindow.Top + 1;
            return height > 10 ? height : 25;
        }
        return 25;
    }

    void PrintHeader(const std::string& title) {
        int width = GetVisibleConsoleWidth();
        int barLen = (width > 80) ? 80 : (width - 1);
        if (barLen < 20) barLen = 20;

        std::string bar(barLen, '=');
        std::cout << bar << "\n";
        PrintWrapped(title, 2, barLen);
        std::cout << bar << "\n";
    }

    void PrintDivider() {
        int width = GetVisibleConsoleWidth();
        int barLen = (width > 80) ? 80 : (width - 1);
        if (barLen < 20) barLen = 20;

        std::cout << std::string(barLen, '-') << "\n";
    }

    void PrintWrapped(const std::string& text, int indent, int maxWidth) {
        int consoleWidth = GetVisibleConsoleWidth();
        int limit = (maxWidth > 0 && maxWidth < consoleWidth) ? maxWidth : (consoleWidth - 1);
        if (limit <= indent + 10) {
            limit = indent + 10;
        }

        int usableWidth = limit - indent;
        std::string pad(indent > 0 ? indent : 0, ' ');

        size_t start = 0;
        while (start < text.size()) {
            // Respect explicit newlines first
            size_t newlinePos = text.find('\n', start);
            size_t segmentEnd = (newlinePos != std::string::npos) ? newlinePos : text.size();

            size_t pos = start;
            while (pos < segmentEnd) {
                size_t remaining = segmentEnd - pos;
                if (static_cast<int>(remaining) <= usableWidth) {
                    std::cout << pad << text.substr(pos, remaining) << "\n";
                    pos = segmentEnd;
                }
                else {
                    size_t breakPos = text.rfind(' ', pos + usableWidth);
                    if (breakPos == std::string::npos || breakPos <= pos) {
                        // Word is longer than usableWidth; hard-break cleanly
                        std::cout << pad << text.substr(pos, usableWidth) << "\n";
                        pos += usableWidth;
                    }
                    else {
                        std::cout << pad << text.substr(pos, breakPos - pos) << "\n";
                        pos = breakPos + 1; // Skip the space
                    }
                }
            }

            if (newlinePos != std::string::npos) {
                if (newlinePos == start) {
                    std::cout << "\n";
                }
                start = newlinePos + 1;
            }
            else {
                break;
            }
        }
    }

    void PauseWithMessage(const std::string& message) {
        if (!message.empty()) {
            std::cout << "\n";
            PrintWrapped(message, 2);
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
    std::string FormatAgentLabel(const Agent& agent) {
        std::string label = agent.name + " (" + agent.species + ")";
        std::string moodTag = PersonalitySystem::GetStatusTag(agent);
        if (!moodTag.empty()) {
            label += " " + moodTag;
        }
        if (agent.grudgeCount > 0) {
            label += " [Grudges: " + std::to_string(agent.grudgeCount) + "]";
        }
        return label;
    }

}





