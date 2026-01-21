#include <Windows.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "selfmask.h"

// =============================================================================
// DEMO FUNCTIONS - These will be masked/unmasked at runtime
// =============================================================================

// We use naked functions with inline asm to have precise control over size
// Each function has a known, fixed size for reliable masking

// Function sizes - conservative fixed size
// These simple printf functions compile to ~25-40 bytes typically
// Using 32 as a safe value that covers the function but not beyond
constexpr size_t FUNC1_SIZE = 32;
constexpr size_t FUNC2_SIZE = 32;
constexpr size_t FUNC3_SIZE = 32;
constexpr size_t FUNC4_SIZE = 32;

// Simple stub functions that just print and return
// Using extern "C" to avoid name mangling
extern "C" {

__declspec(noinline) void SecretFunction1() {
    printf("    [SecretFunction1] The password is: hunter2\n");
    system("pause");
}

__declspec(noinline) void SecretFunction2() {
    printf("    [SecretFunction2] API Key: sk-1337-deadbeef\n");
    system("pause");
}

__declspec(noinline) void SecretFunction3() {
    printf("    [SecretFunction3] Target: 192.168.1.100:4444\n");
    system("pause");
}

__declspec(noinline) void SecretFunction4() {
    printf("    [SecretFunction4] Secret value: 0xDEADBEEF\n");
    system("pause");
}

} // extern "C"

// =============================================================================
// FUNCTION SIZE CALCULATION
// =============================================================================

// Use fixed sizes - more reliable than scanning
void CalculateFunctionSizes(size_t& size1, size_t& size2, size_t& size3, size_t& size4) {
    size1 = FUNC1_SIZE;
    size2 = FUNC2_SIZE;
    size3 = FUNC3_SIZE;
    size4 = FUNC4_SIZE;

    // Debug output
    Color::Yellow();
    printf("[*] Function addresses and sizes:\n");
    printf("    SecretFunction1: %zu bytes @ 0x%p\n", size1, (void*)&SecretFunction1);
    printf("    SecretFunction2: %zu bytes @ 0x%p\n", size2, (void*)&SecretFunction2);
    printf("    SecretFunction3: %zu bytes @ 0x%p\n", size3, (void*)&SecretFunction3);
    printf("    SecretFunction4: %zu bytes @ 0x%p\n", size4, (void*)&SecretFunction4);
    Color::Reset();
}

// =============================================================================
// MENU SYSTEM
// =============================================================================

void PrintBanner() {
    Color::Cyan();
    printf(R"(
   _____ ______ _      ______   __  __           _____ _  __
  / ____|  ____| |    |  ____| |  \/  |   /\    / ____| |/ /
 | (___ | |__  | |    | |__    | \  / |  /  \  | (___ | ' /
  \___ \|  __| | |    |  __|   | |\/| | / /\ \  \___ \|  <
  ____) | |____| |____| |      | |  | |/ ____ \ ____) | . \
 |_____/|______|______|_|      |_|  |_/_/    \_\_____/|_|\_\

    )");
    Color::Yellow();
    printf("         Function Peekaboo - Self-Masking PoC\n");
    Color::White();
    printf("         Use Process Hacker to inspect memory!\n\n");
    Color::Reset();
}

void PrintMenu() {
    Color::Cyan();
    printf("\n============= MAIN MENU =============\n");
    Color::Reset();
    printf("  [1] Show all function status\n");
    printf("  [2] Mask ALL functions\n");
    printf("  [3] Unmask ALL functions\n");
    Color::Yellow();
    printf("  --- Individual Functions ---\n");
    Color::Reset();
    printf("  [4] Call SecretFunction1 (auto unmask/remask)\n");
    printf("  [5] Call SecretFunction2 (auto unmask/remask)\n");
    printf("  [6] Call SecretFunction3 (auto unmask/remask)\n");
    printf("  [7] Call SecretFunction4 (auto unmask/remask)\n");
    Color::Yellow();
    printf("  --- Manual Control ---\n");
    Color::Reset();
    printf("  [8] Manually mask a function\n");
    printf("  [9] Manually unmask a function\n");
    Color::Yellow();
    printf("  --- Inspection ---\n");
    Color::Reset();
    printf("  [P] PAUSE - Inspect memory in Process Hacker\n");
    printf("  [D] Dump current bytes of all functions\n");
    Color::Red();
    printf("  [0] Exit\n");
    Color::Cyan();
    printf("=====================================\n");
    Color::Reset();
    printf("\nChoice: ");
}

void PrintProcessInfo() {
    Color::Green();
    printf("\n[+] Process Information:\n");
    Color::Reset();
    printf("    PID: %lu\n", GetCurrentProcessId());
    printf("    Use this PID in Process Hacker to find the process\n");
    printf("    Then go to Memory tab and search for the function addresses\n\n");
}

void DumpAllFunctionBytes() {
    Color::Cyan();
    printf("\n========== CURRENT MEMORY STATE ==========\n");
    Color::Reset();

    for (size_t i = 0; i < g_registeredFunctions.size(); i++) {
        const FunctionMeta& meta = g_registeredFunctions[i];
        printf("\n");
        Color::Yellow();
        printf("[%zu] %s ", i, meta.name);
        if (meta.isMasked) {
            Color::Red();
            printf("[MASKED]");
        } else {
            Color::Green();
            printf("[CLEAR]");
        }
        Color::Reset();
        HexDump("Bytes", meta.address, meta.size, 96);
    }

    Color::Cyan();
    printf("\n==========================================\n");
    Color::Reset();
}

void ManualMaskPrompt() {
    printf("\nEnter function index to MASK (0-%zu): ", g_registeredFunctions.size() - 1);
    int idx;
    if (scanf("%d", &idx) == 1 && idx >= 0 && (size_t)idx < g_registeredFunctions.size()) {
        MaskFunction(idx);
    } else {
        Color::Red();
        printf("[!] Invalid index\n");
        Color::Reset();
    }
    while (getchar() != '\n'); // Clear input buffer
}

void ManualUnmaskPrompt() {
    printf("\nEnter function index to UNMASK (0-%zu): ", g_registeredFunctions.size() - 1);
    int idx;
    if (scanf("%d", &idx) == 1 && idx >= 0 && (size_t)idx < g_registeredFunctions.size()) {
        UnmaskFunction(idx);
    } else {
        Color::Red();
        printf("[!] Invalid index\n");
        Color::Reset();
    }
    while (getchar() != '\n'); // Clear input buffer
}

// =============================================================================
// MAIN
// =============================================================================

int main() {
    // Set console title
    SetConsoleTitleA("SelfMask PoC - Function Peekaboo");

    PrintBanner();
    PrintProcessInfo();

    // Calculate function sizes
    size_t size1, size2, size3, size4;
    CalculateFunctionSizes(size1, size2, size3, size4);

    // Show raw bytes at startup so we can verify/tune sizes
    printf("\n[*] Raw function bytes (first 48 bytes each):\n");
    HexDump("SecretFunction1", (uint8_t*)&SecretFunction1, 48, 48);
    HexDump("SecretFunction2", (uint8_t*)&SecretFunction2, 48, 48);
    HexDump("SecretFunction3", (uint8_t*)&SecretFunction3, 48, 48);
    HexDump("SecretFunction4", (uint8_t*)&SecretFunction4, 48, 48);
    printf("\n");

    // Register our secret functions with different XOR keys
    RegisterFunction("SecretFunction1", (void*)&SecretFunction1, size1, 0x55);
    RegisterFunction("SecretFunction2", (void*)&SecretFunction2, size2, 0xAA);
    RegisterFunction("SecretFunction3", (void*)&SecretFunction3, size3, 0x37);
    RegisterFunction("SecretFunction4", (void*)&SecretFunction4, size4, 0xCC);

    Color::Green();
    printf("[+] Registered %zu functions for masking\n", g_registeredFunctions.size());
    Color::Reset();

    // Show initial status
    DisplayFunctionStatus();

    printf("\n");
    Color::Yellow();
    printf(">>> TIP: Note the function addresses above, then use Process Hacker <<<\n");
    printf(">>>      to view those memory regions as you mask/unmask them!     <<<\n");
    Color::Reset();

    // Main loop
    bool running = true;
    while (running) {
        PrintMenu();

        char choice = 0;
        scanf(" %c", &choice);
        while (getchar() != '\n'); // Clear input buffer

        switch (choice) {
            case '1':
                DisplayFunctionStatus();
                break;

            case '2':
                Color::Yellow();
                printf("\n[*] Masking all functions...\n");
                Color::Reset();
                MaskAllFunctions();
                printf("\n[*] All functions are now MASKED. Inspect memory to see encrypted bytes!\n");
                break;

            case '3':
                Color::Yellow();
                printf("\n[*] Unmasking all functions...\n");
                Color::Reset();
                UnmaskAllFunctions();
                printf("\n[*] All functions are now UNMASKED. Ready to execute!\n");
                break;

            case '4':
                Color::Cyan();
                printf("\n[*] Calling SecretFunction1...\n");
                Color::Reset();
                CALL_MASKED(0, SecretFunction1());
                break;

            case '5':
                Color::Cyan();
                printf("\n[*] Calling SecretFunction2...\n");
                Color::Reset();
                CALL_MASKED(1, SecretFunction2());
                break;

            case '6':
                Color::Cyan();
                printf("\n[*] Calling SecretFunction3...\n");
                Color::Reset();
                CALL_MASKED(2, SecretFunction3());
                break;

            case '7':
                Color::Cyan();
                printf("\n[*] Calling SecretFunction4...\n");
                Color::Reset();
                CALL_MASKED(3, SecretFunction4());
                break;

            case '8':
                ManualMaskPrompt();
                break;

            case '9':
                ManualUnmaskPrompt();
                break;

            case 'p':
            case 'P':
                Color::Yellow();
                printf("\n========================================\n");
                printf("  PAUSED - Inspect memory now!\n");
                printf("  PID: %lu\n", GetCurrentProcessId());
                printf("========================================\n");
                Color::Reset();
                DisplayFunctionStatus();
                printf("\n");
                system("pause");
                break;

            case 'd':
            case 'D':
                DumpAllFunctionBytes();
                break;

            case '0':
                running = false;
                Color::Yellow();
                printf("\n[*] Exiting...\n");
                Color::Reset();
                break;

            default:
                Color::Red();
                printf("\n[!] Invalid choice. Try again.\n");
                Color::Reset();
                break;
        }
    }

    return 0;
}
