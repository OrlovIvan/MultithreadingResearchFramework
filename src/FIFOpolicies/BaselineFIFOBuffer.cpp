#include "tp/BaselineFIFOBuffer.h"

using namespace tpool;

bool BaselineFIFOBuffer::push(Task&& task)
{
    try
    {
        m_taskQueue.push(std::move(task));
    }
    catch (std::exception& e)
    {
        throw(e.what());
        return false;
    }
    return true;
}

std::optional<Task> BaselineFIFOBuffer::pop()
{
    if (!m_taskQueue.empty())
    {
        Task task{ m_taskQueue.front() };
        m_taskQueue.pop();
        return std::optional<Task>(task);
    }
    return std::nullopt;
}

bool BaselineFIFOPolicy::push(Task&& task)
{
    // if this cell is ready for writing (has seqNum == m_tail)
    TaskSlot& slot = (*m_bufferPtr)[m_tail % m_capacity];
    if (slot.m_seqNum == m_tail)
    {
        slot.m_taskPtr = std::make_unique<Task>(Task(task));
        slot.m_seqNum++;
        m_tail++;
        return true;
    }
    
    return false;
}

std::optional<Task> BaselineFIFOPolicy::pop()
{
    // if data in this cell are ready for reading (has seqNum == m_head+1)
    TaskSlot& slot = (*m_bufferPtr)[m_head % m_capacity];
    if (slot.m_seqNum == m_head + 1)
    {
        Task task{ *slot.m_taskPtr.get() };
        slot.m_seqNum = m_head + m_capacity;
        m_head++;
        return std::optional<Task>(task);
    }
    return std::nullopt;
}
