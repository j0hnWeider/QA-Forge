// Mede um único PID. O tempo de CPU soma todas as threads do processo.
#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct sample {
    double wall_ms, cpu_ms, rss;
};

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <psapi.h>

static HANDLE process;

static int attach(unsigned pid) {
    process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_VM_READ, FALSE, pid);
    return process != NULL;
}

static double milliseconds(FILETIME time) {
    ULARGE_INTEGER ticks;
    ticks.LowPart = time.dwLowDateTime;
    ticks.HighPart = time.dwHighDateTime;
    return ticks.QuadPart / 10000.0;
}

static int snapshot(struct sample *out) {
    FILETIME start, end, kernel, user;
    PROCESS_MEMORY_COUNTERS mem;
    LARGE_INTEGER now, frequency;
    DWORD status;
    if (!GetExitCodeProcess(process, &status) || status != STILL_ACTIVE ||
        !GetProcessTimes(process, &start, &end, &kernel, &user) ||
        !GetProcessMemoryInfo(process, &mem, sizeof mem) ||
        !QueryPerformanceCounter(&now) || !QueryPerformanceFrequency(&frequency)) return 0;
    out->wall_ms = 1000.0 * now.QuadPart / frequency.QuadPart;
    out->cpu_ms = milliseconds(kernel) + milliseconds(user);
    out->rss = (double)mem.WorkingSetSize;
    return 1;
}

static void pause_ms(unsigned ms) { Sleep(ms); }
static void detach(void) { CloseHandle(process); }
#else
#include <time.h>
#include <unistd.h>

static char path[64];
static long hz, page;
static unsigned long long started;
static int initialized;

static int attach(unsigned pid) {
    snprintf(path, sizeof path, "/proc/%u/stat", pid);
    hz = sysconf(_SC_CLK_TCK);
    page = sysconf(_SC_PAGESIZE);
    return hz > 0 && page > 0;
}

static int snapshot(struct sample *out) {
    char buf[4096];
    struct timespec now;
    FILE *file = fopen(path, "r");
    if (!file) return 0;
    size_t size = fread(buf, 1, sizeof buf - 1, file);
    fclose(file);
    buf[size] = 0;
    // O nome do processo pode conter espaços e parênteses.
    char *end = strrchr(buf, ')');
    unsigned long long user, kernel, start;
    long long rss;
    char state;
    if (!end || sscanf(end + 1,
        " %c %*s %*s %*s %*s %*s %*s %*s %*s %*s %*s %llu %llu"
        " %*s %*s %*s %*s %*s %*s %llu %*s %lld",
        &state, &user, &kernel, &start, &rss) != 5 ||
        state == 'Z' || rss < 0 || (initialized && start != started) ||
        clock_gettime(CLOCK_MONOTONIC, &now)) return 0;
    // Evita atribuir métricas a outro processo que reutilizou o PID.
    started = start;
    initialized = 1;
    out->wall_ms = now.tv_sec * 1000.0 + now.tv_nsec / 1e6;
    out->cpu_ms = 1000.0 * (user + kernel) / hz;
    out->rss = (double)rss * page;
    return 1;
}

static void pause_ms(unsigned ms) {
    struct timespec delay = { ms / 1000, (long)(ms % 1000) * 1000000 };
    while (nanosleep(&delay, &delay) && errno == EINTR) {}
}
static void detach(void) {}
#endif

static unsigned number(const char *s, unsigned max) {
    char *end;
    errno = 0;
    unsigned long value = strtoul(s, &end, 10);
    return errno || *s < '0' || *s > '9' || *end || value > max ? 0 : (unsigned)value;
}

int main(int argc, char **argv) {
    unsigned pid = argc > 1 ? number(argv[1], 2147483647) : 0;
    unsigned interval = argc > 2 ? number(argv[2], 60000) : 1000;
    unsigned count = argc > 3 ? number(argv[3], 1000000) : 10;
    if (!pid || interval < 10 || !count || argc > 4) {
        fputs("Usage: qa-monitor PID [interval_ms=1000] [count=10]\n", stderr);
        return 2;
    }
    struct sample prev, current;
    if (!attach(pid)) {
        fputs("Cannot open process\n", stderr);
        return 1;
    }
    int ok = snapshot(&prev);
    for (unsigned i = 0; ok && i < count; ++i) {
        pause_ms(interval);
        ok = snapshot(&current);
        if (!ok) break;
        double elapsed = current.wall_ms - prev.wall_ms;
        if (elapsed <= 0 || current.cpu_ms < prev.cpu_ms) {
            ok = 0;
            break;
        }
        double cpu = 100.0 * (current.cpu_ms - prev.cpu_ms) / elapsed;
        ok = printf("{\"type\":\"resource\",\"pid\":%u,\"interval_ms\":%.3f,"
                    "\"cpu_pct\":%.3f,\"rss_bytes\":%.0f}\n",
                    pid, elapsed, cpu, current.rss) > 0 && fflush(stdout) == 0;
        prev = current;
    }
    detach();
    if (!ok) fputs("Incomplete collection: check PID, permissions and output\n", stderr);
    return ok ? 0 : 1;
}
