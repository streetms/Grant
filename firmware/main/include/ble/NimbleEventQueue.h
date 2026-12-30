#pragma once

#include <concepts>
#include <utility>

#include <etl/inplace_function.h>
#include <etl/queue_spsc_atomic.h>
#include <nimble/nimble_npl.h>

class NimbleEventQueue {
public:
    using Task = etl::inplace_function<void(), 32>;

    // NimBLE must outlive the queue. Destroy only when no event is pending or running.
    NimbleEventQueue() noexcept;
    ~NimbleEventQueue() noexcept;
    NimbleEventQueue(const NimbleEventQueue&) = delete;
    NimbleEventQueue& operator=(const NimbleEventQueue&) = delete;

    // Single producer. Tasks run on the NimBLE host and must not throw.
    template <typename F = Task>
        requires std::constructible_from<Task, F&&>
    [[nodiscard]] bool post(F&& task)
    {
        if constexpr (requires { task == nullptr; }) {
            if (task == nullptr) {
                return false;
            }
        }

        if (!tasks_.emplace(std::forward<F>(task))) {
            return false;
        }

        notifyHost();
        return true;
    }

private:
    static void handleEvent(ble_npl_event* event) noexcept;
    void notifyHost() noexcept;

    ble_npl_event event_{};
    etl::queue_spsc_atomic<Task, 16> tasks_;
};
