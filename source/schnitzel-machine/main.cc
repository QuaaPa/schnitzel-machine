#include <cstdlib>

#include "core/core.h"
#include "core/Log.h"

int main(int argc, char *argv[]) {
    SM_LOG_INITIALIZE("SM_LOGGER");
    
    SM::Engine::getInstance()->run(argc, argv);    
    
    return EXIT_SUCCESS;
}
