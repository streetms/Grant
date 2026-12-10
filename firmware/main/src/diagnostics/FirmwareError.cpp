#include "diagnostics/FirmwareErrors.h"

#include <esp_cpu_utils.h>
#include <esp_debug_helpers.h>
#include <esp_memory_utils.h>

FirmwareError::FirmwareError(std::int32_t code, const char* operation) noexcept
    : code_(code), operation_(operation)
{
    esp_backtrace_frame_t frame{};
    esp_backtrace_get_start(&frame.pc, &frame.sp, &frame.next_pc);

    const auto firstPc = esp_cpu_process_stack_pc(frame.pc);
    if (!esp_stack_ptr_is_sane(frame.sp) ||
        !esp_ptr_executable(reinterpret_cast<const void*>(firstPc))) {
        return;
    }

    do {
        backtrace_[frameCount_++] = esp_cpu_process_stack_pc(frame.pc);
    } while (frameCount_ < backtrace_.size() && frame.next_pc != 0 &&
             esp_backtrace_get_next_frame(&frame));
}
