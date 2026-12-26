#pragma once

#include <istream>
#include <string>
#include <vector>

#include "model.h"

namespace dogleg {

struct ParseResult {
    Event event;
    std::vector<ParseError> errors;
    bool ok() const { return errors.empty(); }
};

ParseResult parseEvent(std::istream& in);
ParseResult parseEventString(const std::string& text);

}  // namespace dogleg
