#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* --- Platform Detection --- */
#if defined(_WIN32) || defined(_WIN64)
    #define IS_WIN 1
    #define IS_LINUX 0
    #define IS_MACOS 0
    #define POPEN _popen
    #define PCLOSE _pclose
#elif defined(__linux__)
    #define IS_WIN 0
    #define IS_LINUX 1
    #define IS_MACOS 0
    #define POPEN popen
    #define PCLOSE pclose
#elif defined(__APPLE__) && defined(__MACH__)
    #define IS_WIN 0
    #define IS_LINUX 0
    #define IS_MACOS 1
    #define POPEN popen
    #define PCLOSE pclose
#else
    #define IS_WIN 0
    #define IS_LINUX 0
    #define IS_MACOS 0
    #define POPEN popen
    #define PCLOSE pclose
#endif

/* --- ANSI Color Codes --- */
#define RESET   "\033[0m"
#define CYAN    "\033[36m"
#define YELLOW  "\033[33m"
#define GREEN   "\033[32m"
#define RED     "\033[31m"
#define WHITE   "\033[37m"

/* --- Table Configuration --- */
#define WL 18
#define WM 15
#define WP 30
#define WS 10
#define WD 45
#define TOTAL_W (WL + WM + WP + WS + WD + 12)

/* --- Helper: Manual Cell Padding --- */
void pad_cell(char* buf, const char* src, int width) {
    int i = 0, j = 0;
    if (src != NULL) {
        while (isspace(src[i])) i++;
        while (src[i] != '\0' && j < width) {
            if (isprint(src[i])) buf[j++] = src[i];
            i++;
        }
    }
    while (j < width) {
        buf[j++] = ' ';
    }
    buf[width] = '\0';
}

/* --- Helper: Column Separator Drawing --- */
void print_sep(char border_char, char joint_char) {
    printf(CYAN);
    for (int i = 0; i < WL; i++) { printf("%c", border_char); }
    printf("%c%c%c", border_char, joint_char, border_char);
    
    for (int i = 0; i < WM; i++) { printf("%c", border_char); }
    printf("%c%c%c", border_char, joint_char, border_char);
    
    for (int i = 0; i < WP; i++) { printf("%c", border_char); }
    printf("%c%c%c", border_char, joint_char, border_char);
    
    for (int i = 0; i < WS; i++) { printf("%c", border_char); }
    printf("%c%c%c", border_char, joint_char, border_char);
    
    for (int i = 0; i < WD; i++) { printf("%c", border_char); }
    printf("\n" RESET);
}

/* --- Helper: Hardware Data Fetch --- */
void fetch(char* buf, int size, const char* cmd) {
    FILE* pipe = POPEN(cmd, "r");
    if (pipe) {
        if (fgets(buf, size, pipe) == NULL) {
            strncpy(buf, "0", size);
        }
        PCLOSE(pipe);
    }
    int len = strlen(buf);
    while(len > 0 && isspace(buf[len-1])) {
        buf[len-1] = '\0';
        len--;
    }
}

int fetch_int(const char* cmd) {
    char buf[64] = {0};
    fetch(buf, 64, cmd);
    return atoi(buf);
}

/* --- Platform-specific command builders --- */
void get_memory_manufacturer(char* buf, int size) {
    if (IS_WIN) {
        fetch(buf, size, "powershell.exe -NoProfile \"(Get-CimInstance Win32_PhysicalMemory | Select-Object -First 1).Manufacturer\"");
    } else if (IS_LINUX) {
        // For Linux, use system vendor as fallback since detailed memory vendor requires root access
        fetch(buf, size, "cat /sys/class/dmi/id/sys_vendor 2>/dev/null || echo 'Linux System'");
    } else if (IS_MACOS) {
        fetch(buf, size, "system_profiler SPMemoryDataType | grep 'Manufacturer:' | head -1 | cut -d: -f2 | xargs 2>/dev/null || echo 'Apple'");
    } else {
        strncpy(buf, "Unknown Platform", size);
    }
}

void get_memory_partnumber(char* buf, int size) {
    if (IS_WIN) {
        fetch(buf, size, "powershell.exe -NoProfile \"(Get-CimInstance Win32_PhysicalMemory | Select-Object -First 1).PartNumber\"");
    } else if (IS_LINUX) {
        // For Linux, show memory size info since detailed part numbers need root
        fetch(buf, size, "lshw -c memory 2>/dev/null | grep 'size:' | cut -d: -f2 | xargs || "
                         "grep MemTotal /proc/meminfo | awk '{print $2\" \"$3}' | xargs || "
                         "echo 'Unknown'");
    } else if (IS_MACOS) {
        fetch(buf, size, "system_profiler SPMemoryDataType | grep 'Part Number:' | head -1 | cut -d: -f2 | xargs 2>/dev/null || echo 'Unknown'");
    } else {
        strncpy(buf, "Unknown Platform", size);
    }
}

void get_board_manufacturer(char* buf, int size) {
    if (IS_WIN) {
        fetch(buf, size, "powershell.exe -NoProfile \"(Get-CimInstance Win32_BaseBoard).Manufacturer\"");
    } else if (IS_LINUX) {
        // Use /sys/class/dmi/id which doesn't require privileges
        fetch(buf, size, "cat /sys/class/dmi/id/board_vendor 2>/dev/null || lshw -c motherboard 2>/dev/null | grep -m1 'vendor:' | cut -d: -f2 | xargs || echo 'Unknown'");
    } else if (IS_MACOS) {
        fetch(buf, size, "system_profiler SPHardwareDataType | grep 'Model Name:' | cut -d: -f2 | xargs 2>/dev/null || echo 'Apple'");
    } else {
        strncpy(buf, "Unknown Platform", size);
    }
}

void get_board_product(char* buf, int size) {
    if (IS_WIN) {
        fetch(buf, size, "powershell.exe -NoProfile \"(Get-CimInstance Win32_BaseBoard).Product\"");
    } else if (IS_LINUX) {
        // Use /sys/class/dmi/id which doesn't require privileges
        fetch(buf, size, "cat /sys/class/dmi/id/board_name 2>/dev/null || lshw -c motherboard 2>/dev/null | grep -m1 'product:' | cut -d: -f2 | xargs || echo 'Unknown'");
    } else if (IS_MACOS) {
        fetch(buf, size, "system_profiler SPHardwareDataType | grep 'Model Identifier:' | cut -d: -f2 | xargs 2>/dev/null || echo 'Unknown'");
    } else {
        strncpy(buf, "Unknown Platform", size);
    }
}

void get_cpu_manufacturer(char* buf, int size) {
    if (IS_WIN) {
        fetch(buf, size, "powershell.exe -NoProfile \"(Get-CimInstance Win32_Processor).Manufacturer\"");
    } else if (IS_LINUX) {
        fetch(buf, size, "grep -m1 'vendor_id' /proc/cpuinfo | cut -d: -f2 | xargs 2>/dev/null || echo 'Unknown'");
    } else if (IS_MACOS) {
        fetch(buf, size, "sysctl -n machdep.cpu.vendor 2>/dev/null || echo 'Unknown'");
    } else {
        strncpy(buf, "Unknown Platform", size);
    }
}

void get_cpu_name(char* buf, int size) {
    if (IS_WIN) {
        fetch(buf, size, "powershell.exe -NoProfile \"(Get-CimInstance Win32_Processor).Name\"");
    } else if (IS_LINUX) {
        fetch(buf, size, "grep -m1 'model name' /proc/cpuinfo | cut -d: -f2 | xargs 2>/dev/null || echo 'Unknown'");
    } else if (IS_MACOS) {
        fetch(buf, size, "sysctl -n machdep.cpu.brand_string 2>/dev/null || echo 'Unknown'");
    } else {
        strncpy(buf, "Unknown Platform", size);
    }
}

int get_memory_total_width() {
    if (IS_WIN) {
        return fetch_int("powershell.exe -NoProfile \"(Get-CimInstance Win32_PhysicalMemory | Select-Object -First 1).TotalWidth\"");
    } else if (IS_LINUX) {
        // For Linux, check for ECC indicators in kernel messages and memory info
        char buf[256];
        fetch(buf, sizeof(buf), "dmesg 2>/dev/null | grep -qi 'ecc.*enabled\\|edac.*loaded\\|memory.*ecc' && echo '72' || "
                                "lshw -c memory 2>/dev/null | grep -qi ecc && echo '72' || "
                                "echo '64'"); // Assume standard 64-bit if no ECC found
        return atoi(buf);
    } else if (IS_MACOS) {
        // macOS doesn't expose ECC info easily, return 64 as standard
        return 64;
    }
    return 64;
}

int get_memory_data_width() {
    if (IS_WIN) {
        return fetch_int("powershell.exe -NoProfile \"(Get-CimInstance Win32_PhysicalMemory | Select-Object -First 1).DataWidth\"");
    } else if (IS_LINUX) {
        // Standard data width is 64 bits for modern systems
        return 64;
    } else if (IS_MACOS) {
        return 64;
    }
    return 64;
}

int get_memory_error_correction() {
    if (IS_WIN) {
        return fetch_int("powershell.exe -NoProfile \"(Get-CimInstance Win32_PhysicalMemoryArray).MemoryErrorCorrection\"");
    } else if (IS_LINUX) {
        // Check multiple sources for ECC indicators on Linux
        char buf[256];
        fetch(buf, sizeof(buf), "dmesg 2>/dev/null | grep -qi 'ecc.*enabled\\|edac.*loaded' && echo '6' || "
                                "lshw -c memory 2>/dev/null | grep -qi ecc && echo '6' || "
                                "ls /sys/devices/system/edac/mc/ 2>/dev/null | grep -q mc && echo '6' || "
                                "echo '3'"); // 6=ECC, 3=None
        return atoi(buf);
    } else if (IS_MACOS) {
        // macOS doesn't expose ECC info easily, return 3 (None) as fallback
        return 3;
    }
    return 3;
}

int get_cpu_cores() {
    if (IS_WIN) {
        return fetch_int("powershell.exe -NoProfile \"(Get-CimInstance Win32_Processor).NumberOfCores\"");
    } else if (IS_LINUX) {
        return fetch_int("nproc --all 2>/dev/null || grep -c '^processor' /proc/cpuinfo || echo '0'");
    } else if (IS_MACOS) {
        return fetch_int("sysctl -n hw.physicalcpu 2>/dev/null || echo '0'");
    }
    return 0;
}

int main() {
    char m1[128], p1[128], m2[128], p2[128], m3[128], p3[128];
    char cL[WL+1], cM[WM+1], cP[WP+1], cS[WS+1], cD[WD+1];

    /* 1. Dynamic Hardware Collection */
    get_memory_manufacturer(m1, 128);
    get_memory_partnumber(p1, 128);
    get_board_manufacturer(m2, 128);
    get_board_product(p2, 128);
    get_cpu_manufacturer(m3, 128);
    get_cpu_name(p3, 128);

    /* 2. Debug & Logic Extraction */
    int tw = get_memory_total_width();
    int dw = get_memory_data_width();
    int ecc_m = get_memory_error_correction();
    int cpu_cores = get_cpu_cores();

    int is_ecc_ram = (tw > dw && tw != 0);
    int is_ecc_mb  = (ecc_m == 5 || ecc_m == 6);
    int is_pro_cpu = (strstr(p3, "Ryzen") || strstr(p3, "Xeon") || strstr(p3, "EPYC") || strstr(p3, "Threadripper"));

    /* 3. Header Rendering */
    printf("\n" CYAN);
    for (int i = 0; i < TOTAL_W; i++) { printf("="); }
    printf("\n" WHITE);
    printf("%*s%s\n" CYAN, (int)(TOTAL_W - 28) / 2, "", "END-TO-END ECC HARDWARE AUDIT");
    for (int i = 0; i < TOTAL_W; i++) { printf("="); }
    printf("\n" RESET);

    pad_cell(cL, "LAYER", WL); pad_cell(cM, "MANUFACTURER", WM); pad_cell(cP, "PRODUCT NAME", WP);
    pad_cell(cS, "STATUS", WS); pad_cell(cD, "TECHNICAL DETAILS", WD);
    printf(YELLOW "%s | %s | %s | %s | %s\n" RESET, cL, cM, cP, cS, cD);

    print_sep('-', '+');

    /* 4. Row Rendering */
    // DRAM Row
    char d_debug[45]; sprintf(d_debug, "Width: %dT/%dD | Ratio: %.3f", tw, dw, (dw > 0 ? (float)tw/dw : 0));
    pad_cell(cL, "DRAM (Physical)", WL); pad_cell(cM, m1, WM); pad_cell(cP, p1, WP); 
    pad_cell(cS, is_ecc_ram ? "Active" : "Inactive", WS); pad_cell(cD, d_debug, WD);
    printf("%s | %s | %s | %s%s%s | %s\n", cL, cM, cP, is_ecc_ram ? GREEN : RED, cS, RESET, cD);

    // Motherboard Row
    char m_debug[45]; sprintf(m_debug, "SMBIOS Correction Code: %d (5/6=ECC)", ecc_m);
    pad_cell(cL, "Motherboard", WL); pad_cell(cM, m2, WM); pad_cell(cP, p2, WP); 
    pad_cell(cS, is_ecc_mb ? "Active" : "Inactive", WS); pad_cell(cD, m_debug, WD);
    printf("%s | %s | %s | %s%s%s | %s\n", cL, cM, cP, is_ecc_mb ? GREEN : RED, cS, RESET, cD);

    // CPU Row
    char c_debug[45]; sprintf(c_debug, "Cores: %d | Sig: %s", cpu_cores, (is_pro_cpu ? "PRO/ENT" : "CONS"));
    pad_cell(cL, "CPU (IMC)", WL); pad_cell(cM, m3, WM); pad_cell(cP, p3, WP); 
    pad_cell(cS, is_pro_cpu ? "Active" : "Inactive", WS); pad_cell(cD, c_debug, WD);
    printf("%s | %s | %s | %s%s%s | %s\n", cL, cM, cP, is_pro_cpu ? GREEN : RED, cS, RESET, cD);

    print_sep('-', '+');

    /* 5. Final Verdict Rendering */
    int pass = (is_ecc_ram && is_ecc_mb && is_pro_cpu);
    const char* v = pass ? "FINAL VERDICT: PASS - End-to-End ECC is operational." : "FINAL VERDICT: FAIL - Hardware chain is non-ECC or incomplete.";
    
    printf("%*s%s%s%s\n", (int)(TOTAL_W - (int)strlen(v)) / 2, "", pass ? GREEN : RED, v, RESET);
    printf(CYAN);
    for (int i = 0; i < TOTAL_W; i++) { printf("="); }
    printf("\n\n" RESET);

    return 0;
}
