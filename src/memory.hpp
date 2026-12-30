#pragma once
#include <windows.h>
#include <tlhelp32.h>
#include <string>
#include <cstring>
#include <cstdint>

class Memory {
public:
    DWORD pid = 0;
    HANDLE handle = nullptr;

    bool attach(const std::string& process_name) {
        pid = find_pid(process_name);
        if (!pid) return false;
        handle = OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION,
                             FALSE, pid);
        return handle != nullptr;
    }

    ~Memory() { if (handle) CloseHandle(handle); }

    template <typename T>
    T read(uintptr_t addr) const {
        T val{};
        if (!addr || !handle) return val;
        SIZE_T read = 0;
        ReadProcessMemory(handle, (LPCVOID)addr, &val, sizeof(T), &read);
        return val;
    }

    // leitura de string no processo (nome do player etc)
    std::string read_string(uintptr_t addr, size_t max_len = 64) const {
        char buf[64]{};
        SIZE_T read = 0;
        ReadProcessMemory(handle, (LPCVOID)addr, buf, max_len, &read);
        buf[read < 64 ? read : 63] = 0;
        return std::string(buf);
    }

    // modulo base
    uintptr_t module_base(const std::string& module) const {
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, pid);
        if (snap == INVALID_HANDLE_VALUE) return 0;
        MODULEENTRY32 me{};
        me.dwSize = sizeof(me);
        uintptr_t base = 0;
        if (Module32First(snap, &me)) {
            do {
                if (module == me.szModule) {
                    base = (uintptr_t)me.modBaseAddr;
                    break;
                }
            } while (Module32Next(snap, &me));
        }
        CloseHandle(snap);
        return base;
    }

private:
    static DWORD find_pid(const std::string& process_name) {
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snap == INVALID_HANDLE_VALUE) return 0;
        PROCESSENTRY32 pe{};
        pe.dwSize = sizeof(pe);
        DWORD found = 0;
        if (Process32First(snap, &pe)) {
            do {
                if (process_name == pe.szExeFile) {
                    found = pe.th32ProcessID;
                    break;
                }
            } while (Process32Next(snap, &pe));
        }
        CloseHandle(snap);
        return found;
    }
};
