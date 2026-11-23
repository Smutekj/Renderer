#include "Utils/TimerQuery.h"
#include "IncludesGl.h"
#include <utility>

void TimerQuery::release()
{
    if (!m_start_handles.empty())
    {
        glDeleteQueries((GLsizei)m_start_handles.size(), m_start_handles.data());
        glDeleteQueries((GLsizei)m_end_handles.size(), m_end_handles.data());
    }
    m_start_handles.clear();
    m_end_handles.clear();
    m_issued.clear();
}

TimerQuery::~TimerQuery() { release(); }

TimerQuery::TimerQuery(TimerQuery &&other) 
    : m_start_handles(std::exchange(other.m_start_handles, {})),
      m_end_handles(std::exchange(other.m_end_handles, {})),
      m_issued(std::exchange(other.m_issued, {})),
      current_frame_id(other.current_frame_id)
{
}

TimerQuery &TimerQuery::operator=(TimerQuery &&other) 
{
    if (this != &other)
    {
        release();
        m_start_handles = std::exchange(other.m_start_handles, {});
        m_end_handles = std::exchange(other.m_end_handles, {});
        m_issued = std::exchange(other.m_issued, {});
        current_frame_id = other.current_frame_id;
    }
    return *this;
}

void TimerQuery::init(uint32_t query_frames_count)
{
    release();
    m_start_handles.resize(query_frames_count);
    m_end_handles.resize(query_frames_count);
    m_issued.assign(query_frames_count, 0);
    glGenQueries(query_frames_count, m_start_handles.data());
    glGenQueries(query_frames_count, m_end_handles.data());
    current_frame_id = 0;
}

void TimerQuery::begin()
{
    if (m_start_handles.empty())
    {
        return;
    }
    glQueryCounter(m_start_handles[current_frame_id], GL_TIMESTAMP);
    m_issued[current_frame_id] = true;
}

void TimerQuery::end()
{
    if (m_start_handles.empty() || !m_issued[current_frame_id])
    {
        return;
    }
    glQueryCounter(m_end_handles[current_frame_id], GL_TIMESTAMP);
}

bool TimerQuery::queryResult(double &result_ms)
{
    if (m_start_handles.empty())
    {
        return false;
    }

    // read the oldest slot, then advance (same ring logic as before)
    current_frame_id = (current_frame_id + 1) % m_start_handles.size();
    const std::size_t id = current_frame_id;

    if (!m_issued[id])
    {
        return false;
    }

    GLuint available = 0;
    glGetQueryObjectuiv(m_end_handles[id], GL_QUERY_RESULT_AVAILABLE, &available);
    if (!available)
    {
        return false;
    }

    GLuint64 start = 0;
    GLuint64 end = 0;
    glGetQueryObjectui64v(m_start_handles[id], GL_QUERY_RESULT, &start);
    glGetQueryObjectui64v(m_end_handles[id], GL_QUERY_RESULT, &end);
    m_issued[id] = false;

    result_ms = (double)(end - start) / 1e6;
    return true;
}