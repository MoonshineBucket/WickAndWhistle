#pragma once
#include "ink.hpp"
#include <iosfwd>
namespace wick {
Input demoInput(const Game&);
int verify(std::ostream&,const std::string& screenshotDir={});
}

