#pragma once
#include <windows.h>
#include <cmath>
#include <thread>
#include <atomic>
#include <string>

static bool useOddNumbers = true;  // Add this as class member or static in UI

class AimOptimizer {
private:
    
    bool enableAimOptimizer;
    int optAimLevel;  // 1-20 (auto drag amount)
    bool isDragging;
    bool isLeftMouseDown;

    // Auto drag settings
    int autoDragAmount;     // Small auto drag value
    int customDragPixels;   // Custom pixel value when using manual mode
    bool useCustomPixels;   // Whether to use custom pixel value instead of calculated
    std::atomic<bool> autoDragActive;
    std::thread autoDragThread;

    // Hook handle
    HHOOK mouseHook;

    // Thread for message loop
    bool isRunning;
    HANDLE hookThread;

    // Target emulator
    std::string targetProcess;
    HWND targetWindow;

public:
    AimOptimizer() {
        enableAimOptimizer = false;
        optAimLevel = 5;
        isDragging = false;
        isLeftMouseDown = false;
        autoDragAmount = 2;
        customDragPixels = 2;    // Default custom value
        useCustomPixels = false;  // Default to auto calculation
        autoDragActive = false;
        mouseHook = NULL;
        isRunning = false;
        hookThread = NULL;
        targetProcess = "HD_Player.exe";
        targetWindow = NULL;
    }

    ~AimOptimizer() {
        if (isRunning) {
            Stop();
        }
    }

    // ========== IMGUI SETTERS ==========

    void SetEnabled(bool enabled) {
        enableAimOptimizer = enabled;

        if (!enabled) {
            StopAutoDrag();
        }
    }

    bool IsEnabled() const { return enableAimOptimizer; }

    

    void SetLevel(int level) {
        optAimLevel = max(1, min(20, level));
        if (!useCustomPixels) {
            // Maps level 1-20 to pixels 1-40 (full range)
            autoDragAmount = optAimLevel * 2;  // Gives 2,4,6...40
            // For Level 1 = 1 pixel:
            if (optAimLevel == 1) autoDragAmount = 1;
            else autoDragAmount = optAimLevel * 2;
        }
    }

    int GetLevel() const { return optAimLevel; }

    int GetLevelPercentage() const { return (optAimLevel * 5); }

    // ========== PIXEL ADJUSTMENT SETTINGS ==========

    // Set custom pixel value (1-50 pixels recommended)
    void SetCustomPixels(int pixels) {
        customDragPixels = max(1, min(50, pixels));
        if (useCustomPixels) {
            autoDragAmount = customDragPixels;
        }
    }

    int GetCustomPixels() const { return customDragPixels; }

    // Enable/disable custom pixel mode
    void SetUseCustomPixels(bool enable) {
        useCustomPixels = enable;
        if (useCustomPixels) {
            autoDragAmount = customDragPixels;
        }
        else {
            // Recalculate from level
            autoDragAmount = 1 + (optAimLevel / 2);
            if (autoDragAmount > 10) autoDragAmount = 10;
        }
    }

    bool IsUsingCustomPixels() const { return useCustomPixels; }

    int GetAutoDragAmount() const {
        return autoDragAmount;
    }

    int GetDragInterval() const {
        return 100 - (optAimLevel * 4.5);
    }

    // ========== CHECK IF HD_PLAYER.EXE IS ACTIVE ==========

    bool IsHDPlayerActive() {
        // Get foreground window
        HWND foreground = GetForegroundWindow();
        if (!foreground) return false;

        // Get process ID of foreground window
        DWORD processId;
        GetWindowThreadProcessId(foreground, &processId);

        // Get process handle
        HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, processId);
        if (!hProcess) return false;

        // Get process name
        char processName[MAX_PATH] = { 0 };
        DWORD size = MAX_PATH;
        QueryFullProcessImageNameA(hProcess, 0, processName, &size);

        CloseHandle(hProcess);

        // Check if process name contains HD-Player.exe
        std::string name(processName);
        bool isHD = (name.find("HD-Player.exe") != std::string::npos);

        // Also check window title for emulator
        if (!isHD) {
            char windowTitle[256];
            GetWindowTextA(foreground, windowTitle, sizeof(windowTitle));
            std::string title(windowTitle);

            // Check for common emulator window titles
            isHD = (title.find("MuMu") != std::string::npos ||
                title.find("HD-Player") != std::string::npos ||
                title.find("Android") != std::string::npos);
        }

        return isHD;
    }

    bool IsCursorHidden() {
        // Only work if HD_Player.exe is active
        if (!IsHDPlayerActive()) {
            return false;
        }

        CURSORINFO cursorInfo;
        cursorInfo.cbSize = sizeof(CURSORINFO);

        if (GetCursorInfo(&cursorInfo)) {
            return (cursorInfo.flags == 0 || cursorInfo.flags & CURSOR_SUPPRESSED);
        }
        return false;
    }

    bool IsDragging() const { return isDragging; }
    bool IsAutoDragActive() const { return autoDragActive; }
    bool IsHDPlayerFocused() { return IsHDPlayerActive(); }

    // ========== AUTO DRAG THREAD ==========

    void StartAutoDrag() {
        if (autoDragActive) return;

        autoDragActive = true;
        if (autoDragThread.joinable()) {
            autoDragThread.join();
        }
        autoDragThread = std::thread(&AimOptimizer::AutoDragLoop, this);
    }

    void StopAutoDrag() {
        autoDragActive = false;
        if (autoDragThread.joinable()) {
            autoDragThread.join();
        }
    }

    void AutoDragLoop() {
        while (autoDragActive && isLeftMouseDown && enableAimOptimizer) {
            if (IsHDPlayerActive() && IsCursorHidden() && isLeftMouseDown) {
                ApplyAutoDrag();
            }

            int interval = GetDragInterval();
            Sleep(interval);
        }
    }

    void ApplyAutoDrag() {
        if (!enableAimOptimizer || !isLeftMouseDown) return;
        if (!IsHDPlayerActive()) return;
        if (!IsCursorHidden()) return;

        int dragAmount = autoDragAmount;

        // Apply small upward movement ONLY
        INPUT input = { 0 };
        input.type = INPUT_MOUSE;
        input.mi.dwFlags = MOUSEEVENTF_MOVE;
        input.mi.dx = 0;
        input.mi.dy = -dragAmount;  // Negative = up movement
        SendInput(1, &input, sizeof(INPUT));
    }

    // ========== MOUSE EVENT HANDLERS ==========

    void OnLeftMouseDown(POINT cursorPos) {
        if (!enableAimOptimizer) return;

        // ONLY work if HD_Player.exe is active AND cursor is hidden
        if (!IsHDPlayerActive()) {
            return;
        }

        if (!IsCursorHidden()) {
            return;
        }

        isLeftMouseDown = true;
        isDragging = true;

        // Start continuous auto drag on hold
        StartAutoDrag();
    }

    void OnLeftMouseUp() {
        if (!enableAimOptimizer) return;

        if (!IsHDPlayerActive()) {
            return;
        }

        isLeftMouseDown = false;
        isDragging = false;

        StopAutoDrag();
    }

    void OnMouseMove(POINT cursorPos) {
        // Auto drag continues regardless of mouse movement
        // No need to handle
    }

    // ========== MOUSE HOOK ==========

    bool Start() {
        if (isRunning) return true;

        isRunning = true;
        hookThread = CreateThread(NULL, 0, HookThreadProc, this, 0, NULL);

        return hookThread != NULL;
    }

    void Stop() {
        isRunning = false;

        StopAutoDrag();

        if (mouseHook) {
            UnhookWindowsHookEx(mouseHook);
            mouseHook = NULL;
        }

        if (hookThread) {
            PostThreadMessage(GetThreadId(hookThread), WM_QUIT, 0, 0);
            WaitForSingleObject(hookThread, 1000);
            CloseHandle(hookThread);
            hookThread = NULL;
        }

        isDragging = false;
        isLeftMouseDown = false;
    }

    static DWORD WINAPI HookThreadProc(LPVOID lpParam) {
        AimOptimizer* instance = (AimOptimizer*)lpParam;

        instance->mouseHook = SetWindowsHookEx(WH_MOUSE_LL, MouseProc, GetModuleHandle(NULL), 0);

        if (!instance->mouseHook) {
            return 1;
        }

        MSG msg;
        while (instance->isRunning && GetMessage(&msg, NULL, 0, 0)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }

        if (instance->mouseHook) {
            UnhookWindowsHookEx(instance->mouseHook);
            instance->mouseHook = NULL;
        }

        return 0;
    }

    static LRESULT CALLBACK MouseProc(int nCode, WPARAM wParam, LPARAM lParam) {
        if (nCode >= 0) {
            MOUSEHOOKSTRUCT* mouseStruct = (MOUSEHOOKSTRUCT*)lParam;
            AimOptimizer* instance = GetInstance();

            if (instance && instance->enableAimOptimizer) {
                switch (wParam) {
                case WM_LBUTTONDOWN:
                    instance->OnLeftMouseDown(mouseStruct->pt);
                    break;

                case WM_MOUSEMOVE:
                    instance->OnMouseMove(mouseStruct->pt);
                    break;

                case WM_LBUTTONUP:
                    instance->OnLeftMouseUp();
                    break;
                }
            }
        }

        return CallNextHookEx(NULL, nCode, wParam, lParam);
    }

    // ========== SINGLETON ==========

    static AimOptimizer* GetInstance() {
        static AimOptimizer instance;
        return &instance;
    }
};