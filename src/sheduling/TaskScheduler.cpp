#include "tp/TaskScheduler.h"
#include <cassert> // for assert()

namespace tpool
{
    TaskScheduler::TaskScheduler(TaskPushSchedulingPolicy policy, const QueueSettings& queueSettings, unsigned int workerCount)
        : m_pushSchedulingPolicy(policy)
    {
        createQueue(m_taskQueuesVector, queueSettings, workerCount);
    }

    bool TaskScheduler::submit(Task&& task, unsigned int workerIndex /* = 0*/)
    {
        assert(!m_taskQueuesVector.empty());
        switch (m_pushSchedulingPolicy)
        {
            case TaskPushSchedulingPolicy::commonFIFO:
            {
                return m_taskQueuesVector[workerIndex]->push(std::move(task));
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

    // pop from the queue that belongs the particular worker. By default there is one queue, so workerIndex is 0
    std::optional<Task> TaskScheduler::pop(unsigned int workerIndex /* = 0*/)
    {
        assert(!m_taskQueuesVector.empty());
        if(m_taskQueuesVector.size() > 1)
            return m_taskQueuesVector[workerIndex]->pop();
        return m_taskQueuesVector[0]->pop();
    }

    bool TaskScheduler::taskQueueEmpty() const
    {
        for (auto queue : m_taskQueuesVector)
        {
            if (!queue->empty())
                return false;
        }
        return true;
    }

    const common::FIFOPolicy TaskScheduler::getFIFOPolicy() const 
    {
        // all queues in the vector have the same FIFO policy, so read the first one if exists
        if (m_taskQueuesVector[0] != nullptr)
            return m_taskQueuesVector[0]->getPolicy();
        return common::FIFOPolicy::noPolicy;
    }

    const size_t TaskScheduler::getTaskQueueSize() const
    {
        size_t size{};

        // collect all queues sizes and return the sum
        for (auto queue : m_taskQueuesVector)
        {
            size += queue->size();
        }
        return size; 
    }

    const TaskQueueType TaskScheduler::taskQueueType() const
    {
        // all queues in the vector have the same type, so read the first one if exists
        if (m_taskQueuesVector[0] != nullptr)
            return m_taskQueuesVector[0]->getQueueType();
        return TaskQueueType::NoType;
    }

    std::optional<TaskState> TaskScheduler::getTaskState(TaskID id)
    {
        // search through all queues. If found, return it's state immediately
        for (auto queue : m_taskQueuesVector)
        {
            if (auto stateOpt = queue->getTaskState(id); stateOpt.has_value())
                return stateOpt;
        }
        return std::nullopt;
    }

    bool TaskScheduler::erase(TaskID id)
    {
        // try to erase a task in every queue. If it will be syccessfully erased, return true and don't search anymore 
        for (auto queue : m_taskQueuesVector)
        {
            if (queue->erase(id))
                return true;
        }
        return false;
    }
}
