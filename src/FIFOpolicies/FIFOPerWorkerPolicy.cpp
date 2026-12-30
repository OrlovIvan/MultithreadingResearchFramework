#include "tp/FIFOPerWorkerPolicy.h"

using namespace tpool;

bool FIFOPerWorkerPolicy::push(Task&& task)
{
    // if this cell is ready for writing (has seqNum == m_tail)
    TaskSlot& slot = (*m_bufferPtr)[m_tail % m_capacity];
    if (slot.m_seqNum == m_tail)
    {
        slot.m_taskPtr = std::make_unique<Task>(std::move(task));
        BaseFIFOPolicy::setTaskState<TaskSlot>(slot, TaskState::Queued);
        slot.m_seqNum++;
        m_tail++;
        return true;
    }
    
    return false;
}

std::optional<Task> FIFOPerWorkerPolicy::pop()
{
#ifdef _DEBUG
    m_maxSize = std::max(m_maxSize, m_tail - m_head);
#endif
    // if data in this cell are ready for reading (has seqNum == m_head+1)
    TaskSlot& slot = (*m_bufferPtr)[m_head % m_capacity];
    if (slot.m_seqNum == m_head + 1)
    {
        Task task(std::move(*slot.m_taskPtr.get()));
        slot.m_seqNum = m_head + m_capacity;
        m_head++;
        return std::optional<Task>(task);
    }
    return std::nullopt;
}

bool FIFOPerWorkerPolicy::erase(TaskID id)
{
    // we can erase only a task that wasn't popped yet, so search between head and tail
    size_t index{};
    for (auto i = m_head;i < m_tail; ++i)
    {
        index = i % m_capacity;
        // means a cell was not read yet
        if ((*m_bufferPtr)[index].m_taskPtr != nullptr
            && (*m_bufferPtr)[index].m_taskPtr->getTaskId() == id)
        {
            BaseFIFOPolicy::setTaskState((*m_bufferPtr)[index], TaskState::Cancelled);
            return true;
        }
    }
    return false;
}

std::optional<TaskState> FIFOPerWorkerPolicy::getTaskState(TaskID id)
{
    // we can get a task state only for a task that wasn't popped yet, so search between head and tail
    size_t index{};
    for (auto i = m_head;i < m_tail; ++i)
    {
        index = i % m_capacity;
        if ((*m_bufferPtr)[index].m_taskPtr != nullptr
            && (*m_bufferPtr)[index].m_taskPtr->getTaskId() == id)
        {            
            return std::optional<TaskState>((*m_bufferPtr)[index].m_taskPtr->getState());
        }
    }
    return std::nullopt;
}
