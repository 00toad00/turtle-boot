#include <uacpi/kernel_api.h>

uacpi_info info;

void *uacpi_kernel_map(uacpi_phys_addr addr, uacpi_size len) {
    (void)len;
    return (void*)(uintptr_t)addr;
}

void uacpi_kernel_unmap(void *addr, uacpi_size len) {
    (void)addr; (void)len; return;
}

uacpi_status uacpi_kernel_get_rsdp(uacpi_phys_addr *out_rsdp_address) {
    uint64_t addr = (uint64_t)(uintptr_t)info.rsdp;
    if (!addr) { return UACPI_STATUS_NOT_FOUND; }
    *out_rsdp_address = addr;
    return UACPI_STATUS_OK;
}

static const char *log_to_str(uacpi_log_level level) {
    switch (level) {
        case UACPI_LOG_DEBUG:   return "DEBUG";
        case UACPI_LOG_TRACE:   return "TRACE";
        case UACPI_LOG_INFO:    return "INFO";
        case UACPI_LOG_WARN:    return "WARN";
        case UACPI_LOG_ERROR:   return "ERROR";
        default:                return "UNKNOWN";
    }
}

void uacpi_kernel_log(uacpi_log_level level, const uacpi_char* str) {
    info.con->printf(info.con, "[%s] %s", log_to_str(level), str);
}