#pragma once

#include <string>

namespace ConsoleUI {
    void ClearConsole();
    void ClearScreen();
    void SetCursorVisible(bool visible);
    void PauseForEnter(const std::string& prompt = "  Press Enter to continue...");
    int GetVisibleConsoleWidth();
    int GetVisibleConsoleHeight();

    void PrintHeader(const std::string& title);
    void PrintDivider();
    void PauseWithMessage(const std::string& message = "");

    bool TryParseChoice(const std::string& input, int& outChoice);
    bool TryParseChoice(const std::string& input, int minVal, int maxVal, int& outChoice);
}


