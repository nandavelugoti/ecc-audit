#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* --- Platform Detection --- */
#if defined(_WIN32) || defined(_WIN64)
    #define IS_WIN 1
    #define POPEN _popen
    #define PCLOSE _pclose
#else
    #define IS_WIN 0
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
void fetch(char* buf, int size, const char* win_cmd) {
    FILE* pipe = POPEN(win_cmd, "r");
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

int fetch_int(const char* win_cmd) {
    char buf[64] = {0};
    fetch(buf, 64, win_cmd);
    return atoi(buf);
}

int main() {
    char m1[128], p1[128], m2[128], p2[128], m3[128], p3[128];
    char cL[WL+1], cM[WM+1], cP[WP+1], cS[WS+1], cD[WD+1];

    /* 1. Dynamic Hardware Collection */
    fetch(m1, 128, "powershell.exe -NoProfile \"(Get-CimInstance Win32_PhysicalMemory | Select-Object -First 1).Manufacturer\"");
    fetch(p1, 128, "powershell.exe -NoProfile \"(Get-CimInstance Win32_PhysicalMemory | Select-Object -First 1).PartNumber\"");
    fetch(m2, 128, "powershell.exe -NoProfile \"(Get-CimInstance Win32_BaseBoard).Manufacturer\"");
    fetch(p2, 128, "powershell.exe -NoProfile \"(Get-CimInstance Win32_BaseBoard).Product\"");
    fetch(m3, 128, "powershell.exe -NoProfile \"(Get-CimInstance Win32_Processor).Manufacturer\"");
    fetch(p3, 128, "powershell.exe -NoProfile \"(Get-CimInstance Win32_Processor).Name\"");

    /* 2. Debug & Logic Extraction */
    int tw = fetch_int("powershell.exe -NoProfile \"(Get-CimInstance Win32_PhysicalMemory | Select-Object -First 1).TotalWidth\"");
    int dw = fetch_int("powershell.exe -NoProfile \"(Get-CimInstance Win32_PhysicalMemory | Select-Object -First 1).DataWidth\"");
    int ecc_m = fetch_int("powershell.exe -NoProfile \"(Get-CimInstance Win32_PhysicalMemoryArray).MemoryErrorCorrection\"");
    int cpu_cores = fetch_int("powershell.exe -NoProfile \"(Get-CimInstance Win32_Processor).NumberOfCores\"");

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
