#include "ble/NimbleEventQueue.h"

#include <nimble/nimble_port.h>

NimbleEventQueue::NimbleEventQueue() noexcept
{
    ble_npl_event_init(&event_, handleEvent, this);
}

NimbleEventQueue::~NimbleEventQueue() noexcept
{
    ble_npl_event_deinit(&event_);
}

void NimbleEventQueue::notifyHost() noexcept
{
    // NimBLE coalesces repeated posts of the same pending event.
    ble_npl_eventq_put(nimble_port_get_dflt_eventq(), &event_);
}

void NimbleEventQueue::handleEvent(ble_npl_event* event) noexcept
{
    auto& queue = *static_cast<NimbleEventQueue*>(ble_npl_event_get_arg(event));
    Task task;
    if (queue.tasks_.pop(task)) {
        task();
    }

    // Let other host events run between tasks.
    if (!queue.tasks_.empty()) {
        queue.notifyHost();
    }
}
