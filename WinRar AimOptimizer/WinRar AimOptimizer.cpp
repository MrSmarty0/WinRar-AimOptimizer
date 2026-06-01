#include <iostream>
#include <conio.h>
#include <windows.h>
#include <string>
#include <sstream>
#include "AimOptimizer.h"

void PrintMenu() {
    system("cls");
    std::cout << "======================================" << std::endl;
    std::cout << "     AIM OPTIMIZER - CONSOLE DEMO     " << std::endl;
    std::cout << "======================================" << std::endl;
    std::cout << std::endl;

    AimOptimizer* aim = AimOptimizer::GetInstance();

    // Main status
    std::cout << "[STATUS]" << std::endl;
    std::cout << "  Optimizer Enabled: " << (aim->IsEnabled() ? "YES" : "NO") << std::endl;
    std::cout << "  HD Player Active:  " << (aim->IsHDPlayerActive() ? "YES" : "NO") << std::endl;
    std::cout << "  Cursor Hidden:     " << (aim->IsCursorHidden() ? "YES" : "NO") << std::endl;
    std::cout << "  Left Mouse Down:   " << (aim->IsDragging() ? "YES" : "NO") << std::endl;
    std::cout << "  Auto Drag Active:  " << (aim->IsAutoDragActive() ? "YES" : "NO") << std::endl;
    std::cout << std::endl;

    // Mode settings
    std::cout << "[MODE SETTINGS]" << std::endl;
    std::cout << "  Mode: " << (aim->IsUsingCustomPixels() ? "CUSTOM PIXELS" : "AUTO LEVEL") << std::endl;

    if (aim->IsUsingCustomPixels()) {
        std::cout << "  Current Pixel Value: " << aim->GetCustomPixels() << " pixels" << std::endl;
        std::cout << "  Active Drag Amount:  " << aim->GetAutoDragAmount() << " pixels" << std::endl;
    }
    else {
        std::cout << "  Auto Level: " << aim->GetLevel() << "/20 (" << aim->GetLevelPercentage() << "%)" << std::endl;
        std::cout << "  Auto Drag Amount: " << aim->GetAutoDragAmount() << " pixels" << std::endl;
        std::cout << "  Drag Interval: " << aim->GetDragInterval() << " ms" << std::endl;
    }
    std::cout << std::endl;

    // Instructions
    std::cout << "[CONTROLS]" << std::endl;
    std::cout << "  F1 - Toggle Optimizer ON/OFF" << std::endl;
    std::cout << "  F2 - Switch Mode (Auto Level / Custom Pixels)" << std::endl;
    std::cout << std::endl;
    std::cout << "  [AUTO LEVEL MODE]" << std::endl;
    std::cout << "    UP/DOWN - Increase/Decrease Level (1-20)" << std::endl;
    std::cout << "    1-9     - Quick set level (1=1, 2=2, etc.)" << std::endl;
    std::cout << std::endl;
    std::cout << "  [CUSTOM PIXELS MODE]" << std::endl;
    std::cout << "    UP/DOWN - Increase/Decrease Pixels by 1" << std::endl;
    std::cout << "    S       - Set custom pixel value (type any number)" << std::endl;
    std::cout << std::endl;
    std::cout << "  ESC - Exit Program" << std::endl;
    std::cout << std::endl;
    std::cout << "[INFO]" << std::endl;
    std::cout << "  Hold left mouse button when cursor is hidden" << std::endl;
    std::cout << "  in HD Player to see auto drag effect!" << std::endl;
    std::cout << std::endl;
    std::cout << "======================================" << std::endl;
}

int GetNumberInput(const std::string& prompt) {
    std::cout << prompt;
    std::string input;
    std::getline(std::cin, input);

    try {
        return std::stoi(input);
    }
    catch (...) {
        return -1;
    }
}

int main() {
    std::cout << "Starting Aim Optimizer..." << std::endl;

    // Get instance and start the hook
    AimOptimizer* aim = AimOptimizer::GetInstance();

    if (!aim->Start()) {
        std::cerr << "Failed to start mouse hook!" << std::endl;
        std::cout << "Press any key to exit..." << std::endl;
        _getch();
        return 1;
    }

    // Default settings
    aim->SetEnabled(true);
    aim->SetUseCustomPixels(false);  // Start with auto level mode
    aim->SetLevel(10);  // Default level 10

    std::cout << "Aim Optimizer started successfully!" << std::endl;
    std::cout << "Default mode: AUTO LEVEL (Level 10)" << std::endl;
    std::cout << "Press any key to continue..." << std::endl;
    _getch();

    bool running = true;
    bool waitingForInput = false;

    while (running) {
        if (!waitingForInput) {
            PrintMenu();
        }

        // Check for keyboard input
        if (_kbhit()) {
            int key = _getch();

            // Handle special keys (F1, F2, arrow keys, ESC)
            if (key == 0 || key == 224) {  // Extended key
                key = _getch();

                switch (key) {
                case 59:  // F1 key
                {
                    bool enabled = aim->IsEnabled();
                    aim->SetEnabled(!enabled);
                    std::cout << "\n[ACTION] Aim Optimizer " << (!enabled ? "ENABLED" : "DISABLED") << std::endl;
                    Sleep(500);
                    break;
                }

                case 60:  // F2 key
                {
                    bool useCustom = aim->IsUsingCustomPixels();
                    aim->SetUseCustomPixels(!useCustom);
                    if (!useCustom) {
                        std::cout << "\n[ACTION] Switched to CUSTOM PIXELS mode" << std::endl;
                        std::cout << "Current pixel value: " << aim->GetCustomPixels() << std::endl;
                    }
                    else {
                        std::cout << "\n[ACTION] Switched to AUTO LEVEL mode" << std::endl;
                        std::cout << "Current level: " << aim->GetLevel() << "/20 (" << aim->GetLevelPercentage() << "%)" << std::endl;
                    }
                    Sleep(500);
                    break;
                }

                case 72:  // Up arrow
                {
                    if (aim->IsUsingCustomPixels()) {
                        int pixels = aim->GetCustomPixels();
                        if (pixels < 50) {
                            aim->SetCustomPixels(pixels + 1);
                            std::cout << "\n[ACTION] Custom pixels increased to " << aim->GetCustomPixels() << std::endl;
                        }
                        else {
                            std::cout << "\n[ACTION] Maximum is 50 pixels!" << std::endl;
                        }
                    }
                    else {
                        int level = aim->GetLevel();
                        if (level < 20) {
                            aim->SetLevel(level + 1);
                            std::cout << "\n[ACTION] Auto level increased to " << aim->GetLevel() << "/20 ("
                                << aim->GetLevelPercentage() << "%) - "
                                << aim->GetAutoDragAmount() << " pixels" << std::endl;
                        }
                        else {
                            std::cout << "\n[ACTION] Maximum level is 20!" << std::endl;
                        }
                    }
                    Sleep(500);
                    break;
                }

                case 80:  // Down arrow
                {
                    if (aim->IsUsingCustomPixels()) {
                        int pixels = aim->GetCustomPixels();
                        if (pixels > 1) {
                            aim->SetCustomPixels(pixels - 1);
                            std::cout << "\n[ACTION] Custom pixels decreased to " << aim->GetCustomPixels() << std::endl;
                        }
                        else {
                            std::cout << "\n[ACTION] Minimum is 1 pixel!" << std::endl;
                        }
                    }
                    else {
                        int level = aim->GetLevel();
                        if (level > 1) {
                            aim->SetLevel(level - 1);
                            std::cout << "\n[ACTION] Auto level decreased to " << aim->GetLevel() << "/20 ("
                                << aim->GetLevelPercentage() << "%) - "
                                << aim->GetAutoDragAmount() << " pixels" << std::endl;
                        }
                        else {
                            std::cout << "\n[ACTION] Minimum level is 1!" << std::endl;
                        }
                    }
                    Sleep(500);
                    break;
                }
                }
            }
            else if (key == 27) {  // ESC key
                running = false;
                std::cout << "\n[ACTION] Exiting..." << std::endl;
            }
            else if (key == 's' || key == 'S') {  // 'S' key to set custom value
                if (aim->IsUsingCustomPixels()) {
                    waitingForInput = true;

                    // Temporarily clear screen for input
                    std::cout << "\n======================================" << std::endl;
                    std::cout << "      SET CUSTOM PIXEL VALUE" << std::endl;
                    std::cout << "======================================" << std::endl;
                    std::cout << "Current value: " << aim->GetCustomPixels() << " pixels" << std::endl;
                    std::cout << "Enter any number (1-50): ";

                    std::string input;
                    std::getline(std::cin, input);

                    try {
                        int newValue = std::stoi(input);
                        if (newValue >= 1 && newValue <= 50) {
                            aim->SetCustomPixels(newValue);
                            std::cout << "\n✓ Pixel value set to " << newValue << "!" << std::endl;
                        }
                        else {
                            std::cout << "\n✗ Error: Value must be between 1 and 50!" << std::endl;
                        }
                    }
                    catch (...) {
                        std::cout << "\n✗ Error: Invalid number!" << std::endl;
                    }

                    std::cout << "\nPress any key to continue..." << std::endl;
                    _getch();
                    waitingForInput = false;
                }
                else {
                    std::cout << "\n[INFO] Switch to CUSTOM PIXELS mode first (F2)!" << std::endl;
                    Sleep(1000);
                }
            }
            else if (key >= '1' && key <= '9' && !aim->IsUsingCustomPixels()) {
                // Quick level set for auto level mode
                int level = key - '0';
                aim->SetLevel(level);
                std::cout << "\n[ACTION] Auto level set to " << level << "/20 ("
                    << aim->GetLevelPercentage() << "%) - "
                    << aim->GetAutoDragAmount() << " pixels" << std::endl;
                Sleep(500);
            }
            else if (key >= '0' && key <= '9' && aim->IsUsingCustomPixels()) {
                // Number input for custom pixels mode
                waitingForInput = true;
                std::string number;
                number += key;

                std::cout << "\n[INPUT] Enter pixel value: " << key;

                // Allow more digits
                while (true) {
                    if (_kbhit()) {
                        int nextKey = _getch();
                        if (nextKey >= '0' && nextKey <= '9') {
                            number += nextKey;
                            std::cout << nextKey;
                        }
                        else if (nextKey == 13) {  // Enter key
                            break;
                        }
                        else if (nextKey == 8) {  // Backspace
                            if (number.length() > 1) {
                                number.pop_back();
                                std::cout << "\b \b";
                            }
                        }
                        else {
                            break;
                        }
                    }
                    Sleep(50);
                }

                try {
                    int newValue = std::stoi(number);
                    if (newValue >= 1 && newValue <= 50) {
                        aim->SetCustomPixels(newValue);
                        std::cout << "\n✓ Pixel value set to " << newValue << "!" << std::endl;
                    }
                    else {
                        std::cout << "\n✗ Error: Value must be between 1 and 50!" << std::endl;
                    }
                }
                catch (...) {
                    std::cout << "\n✗ Error: Invalid number!" << std::endl;
                }

                std::cout << "\nPress any key to continue..." << std::endl;
                _getch();
                waitingForInput = false;
            }
        }

        // Refresh every 100ms
        Sleep(100);
    }

    // Cleanup
    std::cout << "Stopping Aim Optimizer..." << std::endl;
    aim->Stop();

    std::cout << "Program terminated. Press any key to exit..." << std::endl;
    _getch();

    return 0;
}