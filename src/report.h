#pragma once

#include <ostream>

#include "analyze.h"

namespace dogleg {

void renderText(const Report& rep, std::ostream& out);
void renderHtml(const Report& rep, std::ostream& out);

}  // namespace dogleg
