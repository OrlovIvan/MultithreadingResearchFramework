#include "tp/BaselineFIFOPolicy.h"

using namespace tpool;

bool BaselineFIFOPolicy::push(Task&& task)
{
    // if this cell is ready for writing (has seqNum == m_tail)
    TaskSlot& slot = (*m_bufferPtr)[m_tail % m_capacity];
    if (slot.m_seqNum == m_tail)
    {
        slot.m_taskPtr = std::make_unique<Task>(std::move(task));
        slot.m_seqNum++;
        m_tail++;
        return true;
    }
    
    return false;
}

std::optional<Task> BaselineFIFOPolicy::pop()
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
