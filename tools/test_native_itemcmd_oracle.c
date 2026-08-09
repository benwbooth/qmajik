#include "gstate.h"
#include "records.h"

int qmajik_far_strcpy(char *destination, char *source);
int qmajik_far_strcat(char *destination, char *source);
int qmajik_far_strlen(char *text);
int text_different(char *left, char *right);
int count_record_chain(qmajik_link_node *record);

static int strings_equal(const char *left, const char *right)
{
    while (*left != 0 && *left == *right) {
        ++left;
        ++right;
    }
    return *left == *right;
}

qmajik_host_int main(void)
{
    char buffer[32] = "discarded";
    char first[] = "majik";
    char suffix[] = " game";
    char same[] = "majik game";
    char different[] = "majik games";
    qmajik_link_node one = {0};
    qmajik_link_node two = {0};
    qmajik_link_node three = {0};

    qmajik_far_strcpy(buffer, first);
    qmajik_far_strcat(buffer, suffix);
    if (!strings_equal(buffer, same))
        return 1;
    if (qmajik_far_strlen(buffer) != 10)
        return 2;
    if (text_different(buffer, same) != 0)
        return 3;
    if (text_different(buffer, different) != 1)
        return 4;
    if (count_record_chain(0) != 0)
        return 5;
    one.next = &two;
    two.previous = &one;
    two.next = &three;
    three.previous = &two;
    if (count_record_chain(&one) != 3)
        return 6;
    return 0;
}
