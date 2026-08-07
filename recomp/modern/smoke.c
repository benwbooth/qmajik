#ifndef QMAJIK_MODERN
#define QMAJIK_MODERN
#endif
#include "qmajik_modern.h"

int main(void)
{
    int driver;
    int mode;

    driver = 0;
    mode = 1;
    qmajik_host_initgraph(&driver, &mode, 0);
    if (qmajik_host_graphresult() != 0)
        return 1;
    qmajik_host_setcolor(15);
    qmajik_host_rectangle(4, 4, 64, 32);
    qmajik_host_outtextxy(8, 8, "QMAJIK SDL HOST");
    qmajik_host_present();
    qmajik_host_delay(1);
    qmajik_host_shutdown();
    return 0;
}
