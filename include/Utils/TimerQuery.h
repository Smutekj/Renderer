#pragma once

#include <vector>

#include "GLTypeDefs.h"

struct TimerQuery
{
    ~TimerQuery();

    void init(uint32_t query_frames_count = 5);
    void begin();
    void end();

    bool queryResult(double &result_ms);

private:
    std::size_t current_frame_id = 0;
    std::vector<GLuint> m_handles;
    std::vector<GLint> m_available;
    bool m_first_round = true;
};