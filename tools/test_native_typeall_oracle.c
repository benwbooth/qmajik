#include <string.h>

#include "items.h"

int count_link_groups(qmajik_item far *record);
int clamp_map_row(int row);
int clamp_map_column(int column);

qmajik_host_int main(void)
{
    qmajik_item first;
    qmajik_item second;
    qmajik_item third;
    qmajik_item fourth;

    memset(&first, 0, sizeof(first));
    memset(&second, 0, sizeof(second));
    memset(&third, 0, sizeof(third));
    memset(&fourth, 0, sizeof(fourth));
    first.flags = QMAJIK_ITEM_CHAINED;
    first.next = &second;
    second.next = &third;
    third.flags = QMAJIK_ITEM_CHAINED;
    third.next = &fourth;

    if (count_link_groups(&first) != 2)
        return 1;
    if (count_link_groups(0) != 0)
        return 2;
    if (clamp_map_row(-7) != 0 || clamp_map_row(47) != 47 ||
        clamp_map_row(120) != 99)
        return 3;
    if (clamp_map_column(-3) != 0 || clamp_map_column(28) != 28 ||
        clamp_map_column(80) != 49)
        return 4;
    return 0;
}
