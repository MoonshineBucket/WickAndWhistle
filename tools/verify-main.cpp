#include "verify.hpp"
#include <iostream>
int main(int argc,char** argv){return wick::verify(std::cout,argc>1?argv[1]:"");}
