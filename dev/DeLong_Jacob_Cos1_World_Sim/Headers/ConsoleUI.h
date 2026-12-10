#pragma once

#include <string>
#include <vector>

namespace ConsoleUI {
    void ClearConsole();
    void MoveCursorWindowTop();
    void SetCursorVisible(bool visible);
    int GetVisibleConsoleWidth();
    int GetVisibleConsoleHeight();

    void AppendWrappedPaddedLine(std::vector<std::string>& lines,
        const std::string& text,
        int width,
        const std::string& wrapIndent = "      ");

    void PauseForEnter(const std::string& prompt = "Press Enter to return...");
    void PrintBoxMenu(const std::string& title,
        const std::string& subtitle,
        const std::vector<std::string>& options);

    bool TryParseChoice(const std::string& input, int min, int max, int& outChoice);
}
