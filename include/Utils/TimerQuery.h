#pragma once

#include <vector>

#include "GLTypeDefs.h"

struct TimerQuery
{
    TimerQuery() = default;
    ~TimerQuery();

    TimerQuery(const TimerQuery &other) = delete;
    TimerQuery &operator=(const TimerQuery &other) = delete;
    TimerQuery(TimerQuery &&other) ;
    TimerQuery &operator=(TimerQuery &&other) ;

    void init(uint32_t query_frames_count = 5);
    void begin();
    void end();

    bool queryResult(double &result_ms);

private:
    void release();

private:
    std::size_t current_frame_id = 0;
    std::vector<GLuint> m_start_handles;
    std::vector<GLuint> m_end_handles;
    std::vector<bool> m_issued;
    bool m_first_round = true;
};