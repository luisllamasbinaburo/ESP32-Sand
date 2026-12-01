// Replaces Sand/SandLink.cpp on the PC. There is no radio: what is sent is lost
// and nothing arrives. The two-device demo in main.cpp moves the grains itself.
#include "SandLink.h"

bool SandLink::Begin() { return true; }
void SandLink::Send(const int8_t*, size_t) {}
bool SandLink::Peek(int8_t&) { return false; }
void SandLink::Pop() {}
