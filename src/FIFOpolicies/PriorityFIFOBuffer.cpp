#include "tp/PriorityFIFOBuffer.h"

using namespace tpool;

/*bool PriorityFIFOBuffer::push(Task&& task)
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

std::optional<Task> PriorityFIFOBuffer::pop()
{
    if (!m_taskQueue.empty())
    {
        Task task{ m_taskQueue.top() };
        m_taskQueue.pop();
        return std::optional<Task>(task);
    }
    return std::nullopt;
}*/

