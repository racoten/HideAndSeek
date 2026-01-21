#pragma once
#include <Windows.h>
#include <cstdint>
#include <cstdio>
#include <vector>
#include <string>

// Function metadata structure
struct FunctionMeta {
    const char* name;
    uint8_t* address;
    size_t size;
    uint8_t xorKey;
    bool isMasked;
};

// Global registry of masked functions
inline std::vector<FunctionMeta> g_registeredFunctions;

// Console colors for pretty output
namespace Color {
    inline void Red()     { SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), FOREGROUND_RED | FOREGROUND_INTENSITY); }
    inline void Green()   { SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), FOREGROUND_GREEN | FOREGROUND_INTENSITY); }
    inline void Yellow()  { SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY); }
    inline void Cyan()    { SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), FOREGROUND_BLUE | FOREGROUND_GREEN | FOREGROUND_INTENSITY); }
    inline void White()   { SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE); }
    inline void Reset()   { SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE); }
}

// XOR mask/unmask a memory region
inline bool XorMemoryRegion(uint8_t* address, size_t size, uint8_t key) {
    if (!address || size == 0 || size > 4096) {
        printf("[!] Invalid address or size (addr=%p, size=%zu)\n", address, size);
        return false;
    }

    DWORD oldProtect;

    // Make memory writable
    if (!VirtualProtect(address, size, PAGE_EXECUTE_READWRITE, &oldProtect)) {
        printf("[!] VirtualProtect failed: %lu\n", GetLastError());
        return false;
    }

    // XOR the bytes
    for (size_t i = 0; i < size; i++) {
        address[i] ^= key;
    }

    // Flush instruction cache after modifying code
    FlushInstructionCache(GetCurrentProcess(), address, size);

    // Restore original protection
    VirtualProtect(address, size, oldProtect, &oldProtect);
    return true;
}

// Display hex dump of memory region
inline void HexDump(const char* label, uint8_t* address, size_t size, size_t maxBytes = 64) {
    Color::Cyan();
    printf("\n  [%s] ", label);
    Color::Yellow();
    printf("@ 0x%p", address);
    Color::White();
    printf(" (%zu bytes):\n  ", size);

    size_t displaySize = (size < maxBytes) ? size : maxBytes;
    for (size_t i = 0; i < displaySize; i++) {
        if (i > 0 && i % 16 == 0) printf("\n  ");
        printf("%02X ", address[i]);
    }
    if (displaySize < size) {
        Color::Yellow();
        printf("... (%zu more bytes)", size - displaySize);
    }
    Color::Reset();
    printf("\n");
}

// Register a function for masking
inline void RegisterFunction(const char* name, void* func, size_t size, uint8_t xorKey = 0x55) {
    FunctionMeta meta;
    meta.name = name;
    meta.address = reinterpret_cast<uint8_t*>(func);
    meta.size = size;
    meta.xorKey = xorKey;
    meta.isMasked = false;
    g_registeredFunctions.push_back(meta);
}

// Mask a specific function
inline bool MaskFunction(size_t index) {
    if (index >= g_registeredFunctions.size()) return false;

    FunctionMeta& meta = g_registeredFunctions[index];
    if (meta.isMasked) {
        printf("[*] Function '%s' is already masked\n", meta.name);
        return true;
    }

    if (XorMemoryRegion(meta.address, meta.size, meta.xorKey)) {
        meta.isMasked = true;
        Color::Green();
        printf("[+] Masked function '%s'\n", meta.name);
        Color::Reset();
        return true;
    }
    return false;
}

// Unmask a specific function
inline bool UnmaskFunction(size_t index) {
    if (index >= g_registeredFunctions.size()) return false;

    FunctionMeta& meta = g_registeredFunctions[index];
    if (!meta.isMasked) {
        printf("[*] Function '%s' is already unmasked\n", meta.name);
        return true;
    }

    if (XorMemoryRegion(meta.address, meta.size, meta.xorKey)) {
        meta.isMasked = false;
        Color::Green();
        printf("[+] Unmasked function '%s'\n", meta.name);
        Color::Reset();
        return true;
    }
    return false;
}

// Mask all registered functions
inline void MaskAllFunctions() {
    for (size_t i = 0; i < g_registeredFunctions.size(); i++) {
        if (!g_registeredFunctions[i].isMasked) {
            MaskFunction(i);
        }
    }
}

// Unmask all registered functions
inline void UnmaskAllFunctions() {
    for (size_t i = 0; i < g_registeredFunctions.size(); i++) {
        if (g_registeredFunctions[i].isMasked) {
            UnmaskFunction(i);
        }
    }
}

// Display status of all functions
inline void DisplayFunctionStatus() {
    printf("\n");
    Color::Cyan();
    printf("========== REGISTERED FUNCTIONS ==========\n");
    Color::Reset();

    for (size_t i = 0; i < g_registeredFunctions.size(); i++) {
        const FunctionMeta& meta = g_registeredFunctions[i];

        printf("\n  [%zu] ", i);
        Color::Yellow();
        printf("%s\n", meta.name);
        Color::Reset();

        printf("      Address:  ");
        Color::Cyan();
        printf("0x%p\n", meta.address);
        Color::Reset();

        printf("      Size:     ");
        Color::White();
        printf("%zu bytes\n", meta.size);
        Color::Reset();

        printf("      XOR Key:  ");
        Color::Yellow();
        printf("0x%02X\n", meta.xorKey);
        Color::Reset();

        printf("      Status:   ");
        if (meta.isMasked) {
            Color::Red();
            printf("MASKED (encrypted)\n");
        } else {
            Color::Green();
            printf("UNMASKED (executable)\n");
        }
        Color::Reset();

        // Show hex dump
        HexDump(meta.isMasked ? "Encrypted bytes" : "Original bytes", meta.address, meta.size);
    }

    Color::Cyan();
    printf("\n==========================================\n");
    Color::Reset();
}

// RAII wrapper for auto unmask/remask during function call
class ScopedUnmask {
public:
    ScopedUnmask(size_t funcIndex) : m_index(funcIndex), m_wasMasked(false) {
        if (funcIndex < g_registeredFunctions.size()) {
            m_wasMasked = g_registeredFunctions[funcIndex].isMasked;
            if (m_wasMasked) {
                Color::Yellow();
                printf("\n[>] Auto-unmasking '%s' for execution...\n",
                       g_registeredFunctions[funcIndex].name);
                Color::Reset();
                UnmaskFunction(funcIndex);
            }
        }
    }

    ~ScopedUnmask() {
        if (m_wasMasked && m_index < g_registeredFunctions.size()) {
            Color::Yellow();
            printf("[<] Auto-remasking '%s' after execution...\n",
                   g_registeredFunctions[m_index].name);
            Color::Reset();
            MaskFunction(m_index);
        }
    }

private:
    size_t m_index;
    bool m_wasMasked;
};

// Macro to easily call a masked function with auto unmask/remask
#define CALL_MASKED(index, func_call) \
    do { \
        ScopedUnmask _guard(index); \
        func_call; \
    } while(0)
