#include "ConsoleUI.h"
#include <cctype>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <sstream>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace ConsoleUI {

    void ClearConsole() {
#ifdef _WIN32
        std::system("cls");
#else
        std::system("clear");
#endif
    }

    void ClearScreen() {
        ClearConsole();
    }

    void SetCursorVisible(bool visible) {
#ifdef _WIN32
        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        if (hOut != INVALID_HANDLE_VALUE) {
            CONSOLE_CURSOR_INFO cursorInfo;
            if (GetConsoleCursorInfo(hOut, &cursorInfo)) {
                cursorInfo.bVisible = visible ? TRUE : FALSE;
                SetConsoleCursorInfo(hOut, &cursorInfo);
            }
        }
#else
        std::cout << (visible ? "\033[?25h" : "\033[?25l");
#endif
    }

    int GetVisibleConsoleWidth() {
#ifdef _WIN32
        CONSOLE_SCREEN_BUFFER_INFO csbi;
        if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &csbi)) {
            int width = csbi.srWindow.Right - csbi.srWindow.Left + 1;
            if (width > 20) {
                return width;
            }
        }
#endif
        return 80;
    }

    int GetVisibleConsoleHeight() {
#ifdef _WIN32
        CONSOLE_SCREEN_BUFFER_INFO csbi;
        if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &csbi)) {
            int height = csbi.srWindow.Bottom - csbi.srWindow.Top + 1;
            if (height > 10) {
                return height;
            }
        }
#endif
        return 25;
    }

    void PrintHeader(const std::string& title) {
        std::cout << "=================================================================\n";
        std::cout << "  " << title << "\n";
        std::cout << "=================================================================\n\n";
    }

    void PrintDivider() {
        std::cout << "-----------------------------------------------------------------\n";
    }

    void PrintWrapped(const std::string& text, int indent, int maxWidth) {
        int effectiveWidth = maxWidth > 0 ? maxWidth : (GetVisibleConsoleWidth() - 2);
        if (effectiveWidth <= indent + 10) {
            effectiveWidth = 78;
        }

        std::string pad(static_cast<std::size_t>(indent > 0 ? indent : 0), ' ');
        std::istringstream words(text);
        std::string word;
        std::string currentLine = pad;

        while (words >> word) {
            if (currentLine.size() > pad.size() &&
                currentLine.size() + 1 + word.size() > static_cast<std::size_t>(effectiveWidth)) {
                std::cout << currentLine << "\n";
                currentLine = pad + word;
            }
            else {
                if (currentLine.size() > pad.size()) {
                    currentLine += " ";
                }
                currentLine += word;
            }
        }

        if (currentLine.size() > pad.size() || text.empty()) {
            std::cout << currentLine << "\n";
        }
    }

    void PauseForEnter(const std::string& prompt) {
        std::cout << "\n" << prompt;
        std::string dummy;
        std::getline(std::cin, dummy);
    }

    void PauseWithMessage(const std::string& message) {
        if (!message.empty()) {
            std::cout << "\n  >> " << message << "\n";
        }
        PauseForEnter();
    }

    std::string FormatAgentLabel(const Agent& agent) {
        return agent.name + " (" + agent.species + ")";
    }

    bool TryParseChoice(const std::string& input, int& outChoice) {
        std::size_t start = 0;
        while (start < input.size() && std::isspace(static_cast<unsigned char>(input[start]))) {
            ++start;
        }
        std::size_t end = input.size();
        while (end > start && std::isspace(static_cast<unsigned char>(input[end - 1]))) {
            --end;
        }

        std::string trimmed = input.substr(start, end - start);
        if (trimmed.empty()) {
            return false;
        }

        try {
            std::size_t processedChars = 0;
            int parsed = std::stoi(trimmed, &processedChars);
            if (processedChars != trimmed.size()) {
                return false;
            }
            outChoice = parsed;
            return true;
        }
        catch (const std::invalid_argument&) {
            return false;
        }
        catch (const std::out_of_range&) {
            return false;
        }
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







