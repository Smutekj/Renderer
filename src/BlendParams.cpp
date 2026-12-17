#include "BlendParams.h"

#include "IncludesGl.h"
#include "Errors.h"



//! \brief does GL calls for setting the blend function parameters
//! \param params   OpenGL blend equation parameters
void setBlendParams(BlendParams params)
{
    auto df = getGLCode(params.dst_factor);
    auto da = getGLCode(params.dst_alpha);
    auto sf = getGLCode(params.src_factor);
    auto sa = getGLCode(params.src_alpha);

    glBlendFuncSeparate(sf, df, sa, da);
    glCheckErrorMsg("Error in glBlendFuncSeparate!");
}
