#pragma once

#include <string>
#include "SimTypes.h"

namespace ConsoleUI {
    void ClearConsole();
    void ClearScreen();
    void SetCursorVisible(bool visible);
    void PauseForEnter(const std::string& prompt = "  Press Enter to continue...");
    int GetVisibleConsoleWidth();
    int GetVisibleConsoleHeight();

    void PrintHeader(const std::string& title);
    void PrintDivider();
    void PrintWrapped(const std::string& text, int indent = 2, int maxWidth = 0);
    void PauseWithMessage(const std::string& message = "");

    std::string FormatAgentLabel(const Agent& agent);

    bool TryParseChoice(const std::string& input, int& outChoice);
    bool TryParseChoice(const std::string& input, int minVal, int maxVal, int& outChoice);
}



