#include "tp/TaskScheduler.h"
#include <cassert> // for assert()

namespace tpool
{
    TaskScheduler::TaskScheduler(TaskPushSchedulingPolicy policy, const QueueSettings& queueSettings, unsigned int workerCount)
        : m_pushSchedulingPolicy(policy)
    {
        createQueue(m_taskQueue, queueSettings);
    }

    bool TaskScheduler::submit(Task&& task)
    {
        assert(m_taskQueue.get() != nullptr);
        switch (m_pushSchedulingPolicy)
        {
            case TaskPushSchedulingPolicy::commonFIFO:
            {
                return m_taskQueue->push(std::move(task));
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
        return m_taskQueue->pop();
    }

    const TaskQueueType TaskScheduler::taskQueueType() const
    {
        if (m_taskQueue != nullptr)
            return m_taskQueue->getQueueType();
        return TaskQueueType::NoType;
    }

    std::optional<TaskState> TaskScheduler::getTaskState(TaskID id)
    {
        return m_taskQueue->getTaskState(id);
    }

    bool TaskScheduler::erase(TaskID id)
    {
        return m_taskQueue->erase(id);
    }
}
