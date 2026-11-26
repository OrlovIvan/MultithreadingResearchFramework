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

