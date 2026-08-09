#include "gstate.h"

int parse_number(unsigned char *text);
int decode_rumor(char *text);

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
    unsigned char decimal[] = "1234";
    unsigned char hexadecimal[] = "0x1f";
    unsigned char decimal_with_alpha[] = "1A";
    unsigned char bad_prefix[] = "0X1f";
    unsigned char invalid[] = "12?";
    char encoded[] = " ANz!";

    if (parse_number(decimal) != 1234)
        return 1;
    if (parse_number(hexadecimal) != 31)
        return 2;
    if (parse_number(decimal_with_alpha) != 20)
        return 3;
    if (parse_number(bad_prefix) != 0)
        return 4;
    if (parse_number(invalid) != 0)
        return 5;
    decode_rumor(encoded);
    if (!strings_equal(encoded, " nAm!"))
        return 6;
    return 0;
}
