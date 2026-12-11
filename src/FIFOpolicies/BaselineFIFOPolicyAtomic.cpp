#include "tp/BaselineFIFOPolicyAtomic.h"

using namespace tpool;

bool BaselineFIFOPolicyAtomic::push(Task&& task)
{
    TaskSlotAtomic& slot = (*m_bufferPtrAtomic)[m_tail % m_capacity];   // TODO: impovement: make m_capacity a power of two and use & instead of %
    auto seqNum = slot.m_seqNum.load(std::memory_order_acquire);

    if (m_tail == seqNum)
    {
        slot.m_taskPtr = std::make_unique<Task>(Task(std::move(task)));
        BaseFIFOPolicy::setTaskState<TaskSlotAtomic>(slot, TaskState::Queued);
        slot.m_seqNum.store(seqNum + 1, std::memory_order_release);
        m_tail++;
        return true;
    }

    return false;   // means the queue is full
}

std::optional<Task> BaselineFIFOPolicyAtomic::pop()
{
    auto head = m_head.load(std::memory_order_relaxed);
#ifdef _DEBUG
    m_maxSize = std::max(m_maxSize, m_tail - head);
#endif

    while (1)
    {
        TaskSlotAtomic& slot = (*m_bufferPtrAtomic)[head % m_capacity];
        auto seqNum = slot.m_seqNum.load(std::memory_order_acquire);
        if (seqNum == head + 1)
        {
            // trying to get data and change head to a desired number head + 1
            if (m_head.compare_exchange_weak(head, head + 1, std::memory_order_relaxed))
            {
                Task task(std::move(*slot.m_taskPtr.get()));
                slot.m_seqNum.store(head + m_capacity, std::memory_order_release);
                return std::optional<Task>(task);
            }
        }
        else if(seqNum < head + 1)
        {
            return std::nullopt;
        }
        else                 // another reader took data. Reload
        {
            head = m_head.load(std::memory_order_relaxed);
        }
    }

    return std::nullopt;
}

bool BaselineFIFOPolicyAtomic::erase(TaskID id)
{
    auto head = m_head.load(std::memory_order_relaxed);

    while (head != m_tail)
    {
        TaskSlotAtomic& slot = (*m_bufferPtrAtomic)[head % m_capacity];
        auto seqNum = slot.m_seqNum.load(std::memory_order_acquire);
        if (seqNum == head + 1 && slot.m_taskPtr->getTaskId() == id)
        {
            BaseFIFOPolicy::setTaskState(slot, TaskState::Cancelled);
            slot.m_seqNum.store(seqNum, std::memory_order_release);
            return true;
        }
        auto headCurrent = m_head.load(std::memory_order_relaxed);
        head = (head < headCurrent) ? headCurrent : (head+1);
    }
    
    return false;
}

std::optional<TaskState> BaselineFIFOPolicyAtomic::getTaskState(TaskID id)
{
    auto head = m_head.load(std::memory_order_relaxed);

    while (head != m_tail)
    {
        TaskSlotAtomic& slot = (*m_bufferPtrAtomic)[head % m_capacity];
        auto seqNum = slot.m_seqNum.load(std::memory_order_acquire);
        if (seqNum == head + 1 && slot.m_taskPtr->getTaskId() == id)
        {
            auto state = std::optional<TaskState>(slot.m_taskPtr->getState());
            slot.m_seqNum.store(seqNum, std::memory_order_release);
            return state;
        }
        auto headCurrent = m_head.load(std::memory_order_relaxed);
        head = (head < headCurrent) ? headCurrent : (head + 1);
    }

    return std::nullopt;
}