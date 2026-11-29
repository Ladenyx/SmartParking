#pragma once

namespace Barrier {
void init();
bool applyAction(const char* action
                , const char*& outState
                , const char*& outError);
const char* currentState();
} // Barrier namespace