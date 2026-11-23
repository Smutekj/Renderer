#include "Utils/TimerQuery.h"

#include "IncludesGl.h"

#include <utility>

TimerQuery::~TimerQuery()
{
    if (m_handles.size() > 0)
    {
        glDeleteQueries(m_handles.size(), m_handles.data());
    }
}

TimerQuery::TimerQuery(TimerQuery &&other)
{
    m_handles = std::exchange(other.m_handles, std::vector<GLuint>{});
}

TimerQuery &TimerQuery::operator=(TimerQuery &&other)
{
    m_handles = std::exchange(other.m_handles, std::vector<GLuint>{});
    return *this;
}

void TimerQuery::init(uint32_t query_frames_count)
{
    m_handles.resize(query_frames_count);
    m_available.resize(query_frames_count);
    glGenQueries(query_frames_count, m_handles.data());
}

void TimerQuery::begin()
{
    if (m_handles.size() > 0)
    {
        glBeginQuery(GL_TIME_ELAPSED, m_handles.at(current_frame_id));
    }
}

void TimerQuery::end()
{
    if (m_handles.size() > 0)
    {
        glEndQuery(GL_TIME_ELAPSED);
    }
}

bool TimerQuery::queryResult(double &result_ms)
{
    if (m_handles.size() == 0)
    {
        return false;
    }

    std::size_t query_frames_count = m_handles.size();
    std::size_t query_frame_id = (current_frame_id + (query_frames_count) - (query_frames_count - 1)) % query_frames_count;
    current_frame_id = (current_frame_id + 1) % (query_frames_count);
    if (m_first_round)
    {
        if (current_frame_id > 0u)
        {
            return false;
        }
        m_first_round = false;
    }

    glGetQueryObjectiv(m_handles.at(query_frame_id), GL_QUERY_RESULT_AVAILABLE, &m_available.at(query_frame_id));
    if (m_available.at(query_frame_id))
    {
        GLuint64 result;
        glGetQueryObjectui64v(m_handles.at(query_frame_id), GL_QUERY_RESULT, &result);
        result_ms = (double)result / 1e6;
        return true;
    }
    return false;
}