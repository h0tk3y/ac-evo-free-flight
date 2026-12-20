#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <bcrypt.h>
#include <tlhelp32.h>
#include <conio.h>
#include <array>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>

namespace {
static_assert(sizeof(void*) == 8);
using Byte = unsigned char;
constexpr wchar_t game[] = L"AssettoCorsaEVO.exe";
constexpr char expectedHash[] = "a8d671543a04dbe0797c00e762be70a70bd52400d491074c874dea899ce4b3a1";
constexpr DWORD flag = 0x72241fb, distance = 0x72241fc, radius = 0x6750e74;
constexpr DWORD comparison = 0x1db6035;
constexpr Byte guard[] = {
    0xc5,0xfa,0x11,0x15,0xbf,0xe1,0x46,0x05, // store current distance
    0xc5,0xfa,0x10,0x25,0x2f,0xae,0x99,0x04, // read radius
    0x80,0x3d,0xaf,0xe1,0x46,0x05,0x00,      // is the limit enabled?
    0x0f,0x84,0xe9,0x00,0x00,0x00,           // skip if disabled
    0xc5,0xf8,0x2f,0xd4,0x0f,0x86,0xdf,0x00,0x00,0x00
};

[[noreturn]] void fail(const char* what) {
    throw std::system_error(static_cast<int>(GetLastError()), std::system_category(), what);
}

struct Handle {
    HANDLE value;
    Handle(HANDLE h, const char* message) : value(h) {
        if (!h || h == INVALID_HANDLE_VALUE) fail(message);
    }
    Handle(const Handle&) = delete;
    Handle& operator=(const Handle&) = delete;
    ~Handle() { CloseHandle(value); }
};

void verifyFile(const wchar_t* path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("Cannot open the EVO executable for verification.");
    std::vector<Byte> block(1024 * 1024);
    BCRYPT_HASH_HANDLE hash{};
    if (BCryptCreateHash(BCRYPT_SHA256_ALG_HANDLE, &hash, nullptr, 0, nullptr, 0, 0) < 0)
        throw std::runtime_error("Cannot initialize SHA-256.");
    struct Cleanup { BCRYPT_HASH_HANDLE h; ~Cleanup() { BCryptDestroyHash(h); } } cleanup{hash};
    while (in.read(reinterpret_cast<char*>(block.data()), block.size()) || in.gcount()) {
        if (BCryptHashData(hash, block.data(), static_cast<ULONG>(in.gcount()), 0) < 0)
            throw std::runtime_error("Cannot hash EVO.");
    }
    Byte digest[32]{};
    if (!in.eof() || BCryptFinishHash(hash, digest, sizeof digest, 0) < 0)
        throw std::runtime_error("Cannot verify EVO.");
    char result[65]{};
    for (int i = 0; i < 32; ++i) sprintf_s(result + i * 2, 3, "%02x", digest[i]);
    if (strcmp(result, expectedHash) != 0)
        throw std::runtime_error("Unsupported EVO executable. Requires Steam build 27449094.");
}

DWORD findGame() {
    Handle list(CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0), "Cannot list running games");
    PROCESSENTRY32W e{};
    e.dwSize = sizeof e;
    DWORD pid = 0;
    if (!Process32FirstW(list.value, &e)) fail("Cannot read process list");
    do {
        if (_wcsicmp(e.szExeFile, game)) continue;
        if (pid) throw std::runtime_error("Multiple EVO clients found. Run just one.");
        pid = e.th32ProcessID;
    } while (Process32NextW(list.value, &e));
    if (!pid) throw std::runtime_error("Start EVO and enter Free Roam first.");
    return pid;
}

struct Camera {
    Handle process;
    uintptr_t base{};
    bool changed = false;

    Camera(DWORD pid, bool readOnly) :
        process(OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ | SYNCHRONIZE |
               (readOnly ? 0 : PROCESS_VM_WRITE | PROCESS_VM_OPERATION), FALSE, pid),
               "Cannot access EVO. Run both programs as the same user") {
        wchar_t path[32768];
        DWORD size = static_cast<DWORD>(std::size(path));
        if (!QueryFullProcessImageNameW(process.value, 0, path, &size)) fail("Cannot locate EVO");
        verifyFile(path);
        Handle list(CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, pid), "Cannot locate game module");
        MODULEENTRY32W module{};
        module.dwSize = sizeof module;
        if (!Module32FirstW(list.value, &module)) fail("Cannot inspect EVO");
        if (_wcsicmp(module.szModule, game) || module.modBaseSize != 0x7836000)
            throw std::runtime_error("Unexpected main module.");
        base = reinterpret_cast<uintptr_t>(module.modBaseAddr);
        auto bytes = read<std::array<Byte, sizeof guard>>(comparison);
        if (memcmp(bytes.data(), guard, sizeof guard) || read<float>(radius) != 50.0f)
            throw std::runtime_error("Camera code or radius changed. Refusing to modify it.");
        MEMORY_BASIC_INFORMATION page{};
        if (!VirtualQueryEx(process.value, reinterpret_cast<void*>(base + flag), &page, sizeof page)
            || page.State != MEM_COMMIT || page.Type != MEM_IMAGE ||
            reinterpret_cast<uintptr_t>(page.AllocationBase) != base ||
            (page.Protect != PAGE_READWRITE && page.Protect != PAGE_WRITECOPY))
            throw std::runtime_error("Unexpected camera data page.");
    }

    template<typename T> T read(DWORD rva) const {
        T result{};
        SIZE_T n = 0;
        if (!ReadProcessMemory(process.value, reinterpret_cast<void*>(base + rva),
                               &result, sizeof result, &n) || n != sizeof result)
            fail("Cannot read camera data");
        return result;
    }

    bool ended() const { return WaitForSingleObject(process.value, 0) == WAIT_OBJECT_0; }

    Byte limit() const {
        Byte state = read<Byte>(flag);
        if (state > 1) throw std::runtime_error("Unexpected camera state.");
        return state;
    }

    void setLimit(bool enabled) {
        Byte value = enabled ? 1 : 0;
        if (limit() == value) return;
        SIZE_T n = 0;
        if (!WriteProcessMemory(process.value, reinterpret_cast<void*>(base + flag),
                                &value, 1, &n) || n != 1) fail("Cannot change camera limit");
        changed = !enabled;
        if (limit() != value) throw std::runtime_error("Camera state changed during verification.");
    }

    void restore() {
        if (changed && !ended()) setLimit(true);
        changed = false;
    }

    ~Camera() {
        try { restore(); }
        catch (...) { fputs("\nRestore failed. Restart EVO to reset the camera.\n", stderr); }
    }
};

volatile LONG stopping = 0;
BOOL WINAPI onStop(DWORD event) {
    if (event != CTRL_C_EVENT && event != CTRL_BREAK_EVENT) return FALSE;
    InterlockedExchange(&stopping, 1);
    return TRUE;
}

int run(int argc, wchar_t** argv) {
    bool status = argc == 2 && !wcscmp(argv[1], L"--status");
    int seconds = 0;
    if (argc == 3 && !wcscmp(argv[1], L"--check")) {
        verifyFile(argv[2]);
        puts("Supported EVO 0.10.2+release.122 (Steam 27449094).");
        return 0;
    }
    if (argc == 3 && !wcscmp(argv[1], L"--seconds")) {
        wchar_t* end{};
        seconds = wcstol(argv[2], &end, 10);
        if (*end || seconds < 1 || seconds > 3600) throw std::runtime_error("Use 1 to 3600 seconds.");
    } else if (argc != 1 && !status) {
        puts("FreeFlight.exe [--status | --check <game exe> | --seconds <1-3600>]");
        return 2;
    }
    Camera camera(findGame(), status);
    printf("EVO 0.10.2   |   Limit %s   |   Radius 50 m   |   Last distance %.1f m\n",
           camera.limit() ? "on" : "off", camera.read<float>(distance));
    if (status) return 0;
    if (!camera.limit())
        throw std::runtime_error("Limit already off. If you are in the menu, enter Free Roam first.");
    if (!SetConsoleCtrlHandler(onStop, TRUE)) fail("Cannot install stop handler");
    camera.setLimit(false);
    puts("Free flight enabled. Use Free Camera (default F7) in EVO.");
    if (!seconds) puts("Press Enter here to restore the 50 m limit and exit.");
    else printf("Restoring automatically in %d s.\n", seconds);
    ULONGLONG start = GetTickCount64();
    float peak = 0;
    while (!stopping && !camera.ended()) {
        if (camera.limit()) {
            puts("\nEVO reset the camera limit. Run again in the new session.");
            break;
        }
        float d = camera.read<float>(distance);
        if (std::isfinite(d) && d > peak) peak = d;
        printf("\rLast camera distance %9.1f m    Peak %9.1f m", d, peak);
        fflush(stdout);
        if (seconds ? GetTickCount64() - start >= 1000ULL * seconds : (_kbhit() && _getch() == 13))
            break;
        Sleep(200);
    }
    camera.restore();
    printf("\n%s   Peak %.1f m\n", camera.ended() ? "EVO closed." : "50 m limit restored.", peak);
    return 0;
}
} // namespace

int wmain(int argc, wchar_t** argv) {
    try { return run(argc, argv); }
    catch (const std::exception& e) {
        fprintf(stderr, "\n%s\n", e.what());
        if (argc == 1) { puts("Press Enter to close."); (void)getchar(); }
        return 1;
    }
}
