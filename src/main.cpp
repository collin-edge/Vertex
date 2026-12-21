// this is like really simple HAHA

#include "uci/uci.h"
#include "uci/status.h"

int main()
{
    UCI uci;
    Status status = uci.run();

    return status.successful() ? 0 : 1;
}