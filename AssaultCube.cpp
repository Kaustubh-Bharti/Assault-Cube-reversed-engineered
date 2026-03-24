#include <iostream>
#include <vector>
#include <Windows.h>

// Byte-by-byte pattern scanner for maximum reliability
uintptr_t FindPattern(HANDLE hProcess, unsigned char* pattern, size_t size) {
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    uintptr_t start = (uintptr_t)si.lpMinimumApplicationAddress;
    uintptr_t end = (uintptr_t)si.lpMaximumApplicationAddress;
    unsigned char* chunk = new unsigned char[4096];

    for (uintptr_t i = start; i < end; i += 4096) {
        SIZE_T bytesRead;
        if (ReadProcessMemory(hProcess, (LPVOID)i, chunk, 4096, &bytesRead)) {
            for (size_t j = 0; j <= bytesRead - size; j++) {
                if (memcmp(&chunk[j], pattern, size) == 0) {
                    uintptr_t foundAddr = i + j;
                    delete[] chunk;
                    return foundAddr;
                }
            }
        }
    }
    delete[] chunk;
    return 0;
}

void Patch(HANDLE hProcess, uintptr_t address, unsigned char* bytes, size_t size) {
    if (address == 0) return;
    DWORD oldProtect;
    VirtualProtectEx(hProcess, (LPVOID)address, size, PAGE_EXECUTE_READWRITE, &oldProtect);
    WriteProcessMemory(hProcess, (LPVOID)address, bytes, size, NULL);
    VirtualProtectEx(hProcess, (LPVOID)address, size, oldProtect, &oldProtect);
}

int main() {
    SetConsoleTitleA("Assault Cube Multi-Trainer v1.3");
    HWND hwnd = FindWindowA(NULL, "AssaultCube");
    if (hwnd == NULL) { std::cout << "Assault Cube not found!" << std::endl; return 0; }

    DWORD procId;
    GetWindowThreadProcessId(hwnd, &procId);
    HANDLE hProcess = OpenProcess(PROCESS_ALL_ACCESS, FALSE, procId);

    // Ammo: 8-byte signature remains stable
    unsigned char ammoPattern[] = { 0xFF, 0x08, 0x8D, 0x44, 0x24, 0x1C, 0x50, 0x51 };
    unsigned char ammoOrig[] = { 0xFF, 0x08 };

    // Health: 3-byte precision signature
    unsigned char healthPattern[] = { 0x29, 0x73, 0x04 };
    unsigned char healthOrig[] = { 0x29, 0x73, 0x04 };

    unsigned char nop2[] = { 0x90, 0x90 };
    unsigned char nop3[] = { 0x90, 0x90, 0x90 };

    std::cout << "Searching for signatures..." << std::endl;
    uintptr_t ammoAddr = FindPattern(hProcess, ammoPattern, 8);
    uintptr_t healthAddr = FindPattern(hProcess, healthPattern, 3);

    system("cls");
    std::cout << "--- Assault Cube Multi-Trainer ---" << std::endl;
    std::cout << "[F1] Infinite Ammo: " << (ammoAddr ? "READY" : "NOT FOUND") << std::endl;
    std::cout << "[F3] God Mode:      " << (healthAddr ? "READY" : "NOT FOUND") << std::endl;
    std::cout << "----------------------------------" << std::endl;

    bool ammoEnabled = false, healthEnabled = false;

    while (!GetAsyncKeyState(VK_END)) {
        if (GetAsyncKeyState(VK_F1) & 1) {
            if (ammoAddr) {
                ammoEnabled = !ammoEnabled;
                Patch(hProcess, ammoAddr, ammoEnabled ? nop2 : ammoOrig, 2);
                Beep(ammoEnabled ? 800 : 500, 200);
            }
        }
        if (GetAsyncKeyState(VK_F3) & 1) {
            if (healthAddr) {
                healthEnabled = !healthEnabled;
                Patch(hProcess, healthAddr, healthEnabled ? nop3 : healthOrig, 3);
                Beep(healthEnabled ? 800 : 500, 200);
            }
        }
        Sleep(10);
    }
    CloseHandle(hProcess);
    return 0;
}
