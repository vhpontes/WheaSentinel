// Compat: ImPlot 0.16 usa IM_OFFSETOF, (e IM_FLOOR/IM_ROUND) removidos do Dear ImGui >= 1.90.
// Incluido a forca (-include / /FI) apenas nos fontes do ImPlot.
#pragma once
#include <cstddef>
#ifndef IM_OFFSETOF
#define IM_OFFSETOF(_TYPE, _MEMBER) offsetof(_TYPE, _MEMBER)
#endif
#ifndef IM_FLOOR
#define IM_FLOOR(_VAL) ((float)(int)(_VAL))
#endif
#ifndef IM_ROUND
#define IM_ROUND(_VAL) ((float)(int)((_VAL) + 0.5f))
#endif
