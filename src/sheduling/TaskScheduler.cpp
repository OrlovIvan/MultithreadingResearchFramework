#include "tp/TaskScheduler.h"
#include <cassert> // for assert()

namespace tpool
{
    bool TaskScheduler::submit(Task&& task)
    {
        assert(m_taskQueue.get() != nullptr);
        switch (m_pushSchedulingPolicy)
        {
            case TaskPushSchedulingPolicy::commonFIFO:
            {
                m_taskQueue->push(std::move(task));
            }
            break;
            case TaskPushSchedulingPolicy::equalLoad:
            {
            }
            break;
            case TaskPushSchedulingPolicy::idleFirst:
            {
            }
            break;
        }

        return false;
    }

    std::optional<Task> TaskScheduler::pop()
    {
        assert(m_taskQueue.get() != nullptr);
        return std::nullopt;
    }
}
