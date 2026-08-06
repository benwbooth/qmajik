#ifndef QMAJIK_MENU_DISPLAY_DATA_H
#define QMAJIK_MENU_DISPLAY_DATA_H

/* Canonical relocation-aware layout for menu state, display tables,
   equipment metadata, prompts, and messages. */
typedef struct menu_display_data_layout menu_display_data_layout;
extern menu_display_data_layout menu_display_data;

enum menu_display_serialized_region_size {
    QMAJIK_MENU_BYTES_BEFORE_LIST_TEXT = 1307,
    QMAJIK_MENU_BYTES_AFTER_LIST_TEXT = 1210
};

struct menu_display_data_layout {
    unsigned char serialized_bytes_0000[8];
    void far *relocated_pointer_0001;
    void far *relocated_pointer_0002;
    void far *relocated_pointer_0003;
    void far *relocated_pointer_0004;
    unsigned char serialized_bytes_0005[90];
    void far *relocated_pointer_0006;
    void far *relocated_pointer_0007;
    void far *relocated_pointer_0008;
    void far *relocated_pointer_0009;
    void far *relocated_pointer_0010;
    void far *relocated_pointer_0011;
    void far *relocated_pointer_0012;
    void far *relocated_pointer_0013;
    void far *relocated_pointer_0014;
    void far *relocated_pointer_0015;
    void far *relocated_pointer_0016;
    void far *relocated_pointer_0017;
    void far *relocated_pointer_0018;
    void far *relocated_pointer_0019;
    void far *relocated_pointer_0020;
    void far *relocated_pointer_0021;
    unsigned char serialized_bytes_0022[3392];
    void far *relocated_pointer_0023;
    void far *relocated_pointer_0024;
    void far *relocated_pointer_0025;
    void far *relocated_pointer_0026;
    void far *relocated_pointer_0027;
    void far *relocated_pointer_0028;
    void far *relocated_pointer_0029;
    void far *relocated_pointer_0030;
    void far *relocated_pointer_0031;
    void far *relocated_pointer_0032;
    void far *relocated_pointer_0033;
    void far *relocated_pointer_0034;
    void far *relocated_pointer_0035;
    void far *relocated_pointer_0036;
    void far *relocated_pointer_0037;
    void far *relocated_pointer_0038;
    void far *relocated_pointer_0039;
    void far *relocated_pointer_0040;
    void far *relocated_pointer_0041;
    void far *relocated_pointer_0042;
    void far *relocated_pointer_0043;
    void far *relocated_pointer_0044;
    void far *relocated_pointer_0045;
    void far *relocated_pointer_0046;
    void far *relocated_pointer_0047;
    void far *relocated_pointer_0048;
    void far *relocated_pointer_0049;
    void far *relocated_pointer_0050;
    void far *relocated_pointer_0051;
    void far *relocated_pointer_0052;
    void far *relocated_pointer_0053;
    void far *relocated_pointer_0054;
    void far *relocated_pointer_0055;
    void far *relocated_pointer_0056;
    void far *relocated_pointer_0057;
    void far *relocated_pointer_0058;
    void far *relocated_pointer_0059;
    void far *relocated_pointer_0060;
    void far *relocated_pointer_0061;
    void far *relocated_pointer_0062;
    void far *relocated_pointer_0063;
    void far *relocated_pointer_0064;
    void far *relocated_pointer_0065;
    void far *relocated_pointer_0066;
    void far *relocated_pointer_0067;
    void far *relocated_pointer_0068;
    void far *relocated_pointer_0069;
    void far *relocated_pointer_0070;
    void far *relocated_pointer_0071;
    void far *relocated_pointer_0072;
    void far *relocated_pointer_0073;
    void far *relocated_pointer_0074;
    unsigned char serialized_bytes_before_menu_list_text[
        QMAJIK_MENU_BYTES_BEFORE_LIST_TEXT];
    /* The compact prompt "[" shares the final two bytes of " [". */
    char menu_list_open_text[sizeof(" [")];
    char menu_list_separator_text[sizeof(" - ")];
    char menu_list_close_text[sizeof(" ? esc] ")];
    char menu_list_entry_format[sizeof("%s")];
    char menu_list_more_text[sizeof(", <SPACE> next pg, - prev pg,")];
    char menu_list_page_close_text[sizeof(" <ESC>]")];
    unsigned char serialized_bytes_after_menu_list_text[
        QMAJIK_MENU_BYTES_AFTER_LIST_TEXT];
};

#endif
