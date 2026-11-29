#include "barrier.h"

// TODO Broooooooo ) (ID 2)

namespace Barrier {
void init() {

}

bool applyAction(const char* action
                , const char*& outState
                , const char*& outError
            ) {
        
    (void)action;
    outState = currentState();
    outError = "NOT_IMPLEMENTED";
    return false;
}

const char* currentState() {
    return "CLOSED";
}
} // Barrier namespace