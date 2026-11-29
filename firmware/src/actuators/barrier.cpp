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
    (void)outState;
    (void)outError;
    return false;
}

const char* currentState() {
    return "CLOSED";
}
} // Barrier namespace