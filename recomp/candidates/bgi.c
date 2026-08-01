/*
 * Recovered Turbo C source for all 57 Borland Graphics Interface code publics,
 * including the private routines that fall inside their public object ranges.
 *
 * The ten 26-byte records agree with GRAPHICS.H's ten named drivers and with
 * the registry layout recovered independently from MAJIK.  The _ds cast is
 * significant: it reproduces Turbo C's offset-only indexing within the
 * module data segment.  Names, order, and function boundaries are also checked
 * against the GRAPHC object extracted from Turbo C 2.01 GRAPHICS.LIB.  This
 * source deliberately uses no inline assembly: byte identity must be earned
 * from C and the compiler configuration.
 */

extern int cdecl close();
extern int cdecl bdosptr();
extern long cdecl lseek();
extern int cdecl open();
extern int cdecl read();

static unsigned current_x;
static unsigned current_y;

struct driver_state {
    unsigned char reserved;
    unsigned char kind;
    unsigned max_x;
    unsigned max_y;
    unsigned char reserved_state[8];
    unsigned x_aspect;
    unsigned char suffix[3];
};

static struct driver_state _ds *active_driver;
static struct driver_state driver_state_storage;
static unsigned char driver_workspace[69];
static unsigned char _ds *active_driver_workspace;
static unsigned driver_state_offset;
static unsigned driver_state_segment;

struct driver_entry {
    char name[9];
    char file_name[9];
    int (far *detect)(void);
    void far *allocation;
};

struct palette_type {
    unsigned char size;
    signed char colors[16];
};

struct driver_palette_type {
    struct palette_type palette;
    unsigned char trailer;
};

struct driver_file_header {
    unsigned char reserved[4];
    unsigned driver_data_offset;
    unsigned char minimum_driver_version;
    unsigned char reserved_version;
    unsigned char format_version;
    unsigned char reserved_name[2];
    char name[9];
};

static unsigned current_driver;
static unsigned registry_mode;
static int maximum_mode;
static int driver_count;
static struct driver_entry driver_entries[10];
static unsigned char graph_active;
static int current_mode;
static void far *active_driver_image;
static void far *saved_driver_image;
static void far *detected_driver_image;
extern unsigned char far default_driver_image[];
static void far *driver_allocation;
static unsigned driver_allocation_size;
static void far *graphics_buffer;
static unsigned graphics_buffer_size;
static char mode_name[80];
static unsigned char current_color;
static unsigned char current_background_color;
static struct palette_type current_palette;
static unsigned char palette_trailer;

struct line_settings {
    int style;
    unsigned pattern;
    int thickness;
};

struct fill_settings {
    int pattern;
    int color;
};

struct text_settings {
    int font;
    int direction;
    int char_size;
    int horizontal_justify;
    int vertical_justify;
};

struct viewport_type {
    int left;
    int top;
    int right;
    int bottom;
    int clip;
};

struct font_entry {
    void far *allocation;
    void far *font;
    unsigned allocation_size;
    char name[5];
};

struct font_file_header {
    unsigned char reserved[6];
    unsigned font_data_offset;
    unsigned char minimum_character;
    unsigned char reserved_character;
    unsigned char format_version;
};

union far_pointer {
    void far *pointer;
    struct {
        unsigned offset;
        unsigned segment;
    } words;
};

static struct line_settings current_line_settings;
static struct fill_settings current_fill_settings;
static struct text_settings current_text_settings;
static struct viewport_type current_viewport;
static unsigned char current_fill_pattern[8];
static int xasp;
static int yasp;
static int graphics_error;
static int origin_x;
static int origin_y;
static int font_count = 10;
static int loaded_font;
static void far *active_font;
static int driver_status;
static char driver_name[100];
static char font_name[100];
static char font_path[100];
static char driver_extension[] = ".BGI";
static char font_extension[] = ".CHR";
static char not_in_graphics_mode[] =
    "\r\nBGI Error: Not in graphics mode\r\n\r\n$";
static char graphics_not_initialized[] =
    "\r\nBGI Error: Graphics not initialized (use 'initgraph')\r\n\r\n$";
static char graph_error_message[100] = "No Error";
static char error_no_error[] = "No error";
static char error_not_installed[] = "(BGI) graphics not installed";
static char error_hardware_not_detected[] =
    "Graphics hardware not detected";
static char error_driver_not_found[] = "Device driver file not found (";
static char error_invalid_driver[] = "Invalid device driver file (";
static char error_driver_memory[] = "Not enough memory to load driver";
static char error_scan_fill_memory[] = "Out of memory in scan fill";
static char error_flood_fill_memory[] = "Out of memory in flood fill";
static char error_font_not_found[] = "Font file not found (";
static char error_font_memory[] = "Not enough memory to load font";
static char error_invalid_mode[] =
    "Invalid graphics mode for selected driver";
static char error_graphics[] = "Graphics error";
static char error_graphics_io[] = "Graphics I/O error";
static char error_invalid_font[] = "Invalid font file (";
static char error_invalid_font_number[] = "Invalid font number";
static char error_invalid_printer[] = "Invalid Printer Initialize";
static char error_printer_not_linked[] = "Printer Module Not Linked";
static char error_invalid_version[] = "Invalid File Version Number";
static char error_number_prefix[] = "Graphics error (";
static char error_close_parenthesis[] = ")";
static char error_number_buffer[6];
static unsigned graphics_file_handle;
static unsigned char default_fill_pattern[8] = {
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff
};
static struct font_entry font_entries[20] = {
    {0, 0, 0, "TRIP"},
    {0, 0, 0, "LITT"},
    {0, 0, 0, "SANS"},
    {0, 0, 0, "GOTH"},
    {0, 0, 0, "SCRI"},
    {0, 0, 0, "SIMP"},
    {0, 0, 0, "TSCR"},
    {0, 0, 0, "LCOM"},
    {0, 0, 0, "EURO"},
    {0, 0, 0, "BOLD"}
};

extern void far driver_move_to(int x, int y);
extern void far driver_line_to(int x, int y);
extern void far driver_draw_line(int x1, int y1, int x2, int y2);
extern void far driver_set_line_style(
    int style,
    unsigned pattern,
    int thickness);
extern void far driver_set_fill_style(int pattern, int color);
extern void far _gr_cleardevice(void);
extern void far _gr_restorecrtmode(void);
extern void far _gr_setviewport(
    int left,
    int top,
    int right,
    int bottom,
    int clip);
extern void far bar(int left, int top, int right, int bottom);
extern int far getmaxcolor(void);
extern int far getmaxmode(void);
extern struct palette_type far *far getdefaultpalette(void);
extern int far getpalettesize(void);
extern void far setcolor(int color);
extern void far setwritemode(int mode);
extern void far _graphexit(int error);
extern void far *far _graphgetmem(unsigned size);
extern void far _graphfreemem(void far *memory, unsigned size);
extern void far _gr_detectgraph(
    int far *graph_driver,
    int far *graph_mode);
extern void far _gr_setfillpattern(char far *pattern, int color);
extern void far _gr_setgraphmode(int mode);
extern void far _gr_setbkcolor(int color);
extern void far _gr_setallpalette(struct driver_palette_type far *palette);
extern void far _gr_setpalette(int color_number, int color);
extern unsigned far _gr_imagesize(int left, int top, int right, int bottom);
extern void far _gr_putimage(
    int left,
    int top,
    void far *bitmap,
    int operation);
extern void far outtextxy(int x, int y, char far *text);
extern int far textwidth(char far *text);
extern void far _gr_settextjustify(
    int horizontal_justify,
    int vertical_justify);
extern void far _gr_setusercharsize(
    int multiplier_x,
    int divisor_x,
    int multiplier_y,
    int divisor_y);
extern int far _gr_textheight(void);
static char far *near pascal concatenate_far_strings(
    char far *destination,
    char far *first,
    char far *second);
static int near pascal compare_far_bytes(
    const void far *first,
    const void far *second,
    unsigned length);
static void near pascal uppercase_far_string(char far *text);
static char far *near pascal find_far_string_end(char far *text);
extern char _ds *near pascal format_graphics_error_number(unsigned error);
static void near pascal write_graphics_message(char far *message);
static int near pascal open_graphics_file(
    char far *path,
    char far *name,
    unsigned far *size,
    int error);
static int near pascal open_graphics_file_name(
    char far *name,
    unsigned far *size,
    int error);
extern int near allocate_graphics_memory(
    void far *far *pointer,
    unsigned size);
extern void near release_graphics_memory(
    void far *far *pointer,
    unsigned size);
static int near pascal read_graphics_file(
    unsigned offset,
    unsigned size,
    void far *destination);
static void near close_graphics_file(void);
extern void far *near pascal initialize_stroked_font(
    void far *font,
    struct font_file_header far *header,
    unsigned font_data_offset);
extern void far *near pascal initialize_graphics_driver(
    void far *driver,
    struct driver_file_header far *header,
    unsigned driver_data_offset);
extern void far *far memchr(
    const void far *memory,
    int value,
    unsigned length);
extern void far _gr_settextstyle(int font, int direction, int char_size);
extern void far *far _BGI_ovr;
extern void near __move(
    void far *destination,
    const void far *source,
    unsigned length);
extern void far _autodetect(
    int far *current,
    int far *graph_driver,
    int far *graph_mode);
extern void far _installdevice(unsigned char far *workspace);
extern void far _reinstalldevice(unsigned char far *workspace);
extern void far _initdevice(unsigned char far *workspace);
extern void far ellipse(
    int x,
    int y,
    int start_angle,
    int end_angle,
    int x_radius,
    int y_radius);
extern void far sector(
    int x,
    int y,
    int start_angle,
    int end_angle,
    int x_radius,
    int y_radius);
extern char far *far driver_get_mode_name(int mode);
static char far *near pascal copy_far_string(
    char far *destination,
    const char far *source);

void huge moveto(int x, int y);
void huge setfillstyle(int pattern, int color);
void huge setfillpattern(char far *pattern, int color);
void huge setviewport(
    int left,
    int top,
    int right,
    int bottom,
    int clip);
void huge setallpalette(struct palette_type far *palette);
void huge setbkcolor(int color);
void huge setlinestyle(int style, unsigned pattern, int thickness);
void huge settextstyle(int font, int direction, int char_size);
void huge settextjustify(
    int horizontal_justify,
    int vertical_justify);
void huge graphdefaults(void);
int huge registerfarbgidriver(void far *driver);

char _ds *near pascal format_graphics_error_number(
    register unsigned error)
{
    register char _ds *cursor;

    cursor = error_number_buffer + sizeof(error_number_buffer) - 1;
    error_number_buffer[sizeof(error_number_buffer) - 1] = '\0';
    do {
        --cursor;
        *cursor = error % 10 + '0';
        error /= 10;
    } while (error != 0);
    return cursor;
}

static char far *near pascal copy_far_string(
    char far *destination,
    const char far *source)
{
    register char far *output;

    output = destination;
    while ((*output++ = *source++) != '\0') {
    }
    return destination;
}

static int near pascal compare_far_bytes(
    const void far *first,
    const void far *second,
    unsigned length)
{
    const unsigned char far *left;
    const unsigned char far *right;

    left = first;
    right = second;
    while (length-- != 0) {
        if (*left != *right) {
            return (signed char)(*left - *right);
        }
        ++left;
        ++right;
    }
    return 0;
}

static void near pascal uppercase_far_string(char far *text)
{
    while (*text != '\0') {
        if (*text >= 'a' && *text <= 'z') {
            *text &= 0x5f;
        }
        ++text;
    }
}

static char far *near pascal find_far_string_end(char far *text)
{
    while (*text != '\0') {
        ++text;
    }
    return text;
}

static char far *near pascal concatenate_far_strings(
    char far *destination,
    char far *first,
    char far *second)
{
    char far *output;

    output = destination;
    if (first != 0) {
        while ((*output++ = *first++) != '\0') {
        }
        --output;
    }
    while ((*output++ = *second++) != '\0') {
    }
    return output - 1;
}

static void near pascal write_graphics_message(char far *message)
{
    bdosptr(9, message, 0);
}

static void near close_graphics_file(void)
{
    close(graphics_file_handle);
}

static int near pascal open_graphics_file_name(
    char far *name,
    unsigned far *size,
    int error)
{
    long file_size;
    int handle;

    handle = open(name, 0x8001);
    if (handle < 0) {
        return -3;
    }
    graphics_file_handle = handle;
    file_size = lseek(handle, 0L, 2);
    if (file_size <= 0 || file_size > 0x7fffL) {
        close_graphics_file();
        return error;
    }
    *size = (unsigned)file_size;
    return 0;
}

static int near pascal read_graphics_file(
    unsigned offset,
    unsigned size,
    void far *destination)
{
    if (lseek(graphics_file_handle, offset, 0) >= 0
            && read(graphics_file_handle, destination, size) >= 0) {
        return 0;
    }
    close_graphics_file();
    graphics_error = -12;
    return 1;
}

void near __move(
    void far *destination,
    const void far *source,
    unsigned length)
{
    unsigned char far *output;
    const unsigned char far *input;

    output = destination;
    input = source;
    while (length-- != 0) {
        *output++ = *input++;
    }
}

char far *huge grapherrormsg(int error)
{
    char far *message;
    char far *prefix;

    prefix = 0;
    switch (error) {
    case 0:
        message = error_no_error;
        break;
    case -1:
        message = error_not_installed;
        break;
    case -2:
        message = error_hardware_not_detected;
        break;
    case -3:
        message = error_driver_not_found;
        goto driver_file_error;
    case -4:
        message = error_invalid_driver;
driver_file_error:
        prefix = driver_name;
        break;
    case -5:
        message = error_driver_memory;
        break;
    case -6:
        message = error_scan_fill_memory;
        break;
    case -7:
        message = error_flood_fill_memory;
        break;
    case -8:
        message = error_font_not_found;
        goto font_file_error;
    case -9:
        message = error_font_memory;
        break;
    case -10:
        message = error_invalid_mode;
        break;
    case -11:
        message = error_graphics;
        break;
    case -12:
        message = error_graphics_io;
        break;
    case -13:
        message = error_invalid_font;
font_file_error:
        prefix = font_name;
        break;
    case -14:
        message = error_invalid_font_number;
        break;
    case -16:
        message = error_invalid_printer;
        break;
    case -17:
        message = error_printer_not_linked;
        break;
    case -18:
        message = error_invalid_version;
        break;
    default:
        message = error_number_prefix;
        prefix = format_graphics_error_number(error);
        break;
    }

    if (prefix != 0) {
        copy_far_string(
            concatenate_far_strings(
                graph_error_message,
                message,
                prefix),
            error_close_parenthesis);
        return graph_error_message;
    }
    return copy_far_string(graph_error_message, message);
}

int huge graphresult(void)
{
    register int result;

    result = graphics_error;
    graphics_error = 0;
    return result;
}

/*
 * This private far helper is also present before the first public in GRAPHC.
 * Keeping it in C reproduces the two message branches and the fatal BGI exit.
 */
void far _GraphNotInstalled(void)
{
    if (registry_mode != 0)
        write_graphics_message(not_in_graphics_mode);
    else
        write_graphics_message(graphics_not_initialized);
    _graphexit(-1);
}

static int near recovered_allocate_graphics_memory(
    void far *far *pointer,
    unsigned size)
{
    return (*pointer = _graphgetmem(size)) == 0L;
}

static void near recovered_release_graphics_memory(
    void far *far *pointer,
    unsigned size)
{
    if (*pointer != 0 && size != 0)
        _graphfreemem(*pointer, size);
    *pointer = 0;
}

static int near pascal recovered_relocate_graphics_image(
    unsigned target_segment,
    unsigned source_offset,
    void far *base,
    unsigned length)
{
    union far_pointer source;
    union far_pointer destination;
    unsigned misalignment;

    source_offset += *(unsigned far *)base;
    misalignment = source_offset & 0x0f;
    *(unsigned far *)base -= misalignment;
    target_segment += source_offset >> 4;
    source_offset &= 0x0f;

    if (source_offset != 0) {
        source.words.segment = target_segment;
        source.words.offset = source_offset;
        destination.words.segment = target_segment;
        destination.words.offset = 0;
        __move(destination.pointer, source.pointer, length);
    }
    return 0;
}

int huge registerfarbgidriver(void far *driver)
{
    struct driver_file_header far *header;
    register int index;

    header = (struct driver_file_header far *)
        ((char far *)driver + 128);
    if (registry_mode == 3)
        goto no_registry_slot;
    if (*(unsigned far *)driver != 0x6b70)
        return graphics_error = -4;
    if (header->minimum_driver_version < 2
        || header->format_version > 1)
        return graphics_error = -18;

    for (index = 0; index < driver_count; ++index) {
        if (compare_far_bytes(
                header->name,
                ((struct driver_entry _ds *)driver_entries)[index]
                    .file_name,
                8) == 0) {
            ((struct driver_entry _ds *)driver_entries)[index]
                .allocation =
                initialize_graphics_driver(
                    driver,
                    header,
                    header->driver_data_offset);
            graphics_error = 0;
            return index;
        }
    }

no_registry_slot:
    return graphics_error = -11;
}

int huge registerfarbgifont(void far *font)
{
    struct font_file_header far *header;
    void far *font_data;
    unsigned char far *cursor;
    char _ds *registered_name;
    unsigned index;
    struct font_entry _ds *entry;

    if (*(unsigned far *)font == 0x4b50) {
        cursor = font;
        while (*cursor++ != 0x1a) {
        }
        header = (struct font_file_header far *)cursor;
        if (header->minimum_character >= 1
            && header->format_version <= 1)
            goto valid_font;
    }
    return graphics_error = -13;

valid_font:
    font_data = (char far *)header + 2;
    registered_name =
        ((struct font_entry _ds *)font_entries)[0].name;
    for (index = 0; index < 20; ++index) {
        if (*(unsigned long far *)font_data
            == *(unsigned long far *)registered_name) {
            entry =
                &((struct font_entry _ds *)font_entries)[index];
            release_graphics_memory(
                &entry->allocation,
                entry->allocation_size);
            entry->allocation = 0;
            entry->font = initialize_stroked_font(
                font,
                header,
                header->font_data_offset);
            entry->allocation_size = 0;
            return index + 1;
        }
        registered_name += sizeof(struct font_entry);
    }
    return graphics_error = -11;
}

unsigned huge setgraphbufsize(unsigned size)
{
    register unsigned previous_size = graphics_buffer_size;

    if (registry_mode != 0 || size < 256)
        graphics_error = -11;
    else
        graphics_buffer_size = size;
    return previous_size;
}

void huge getmoderange(
    int driver,
    int far *low_mode,
    int far *high_mode)
{
    *low_mode = 0;
    switch (driver) {
    case 1:
        *high_mode = 4;
        break;
    case 2:
    case 8:
        *high_mode = 5;
        break;
    case 9:
        *high_mode = 2;
        break;
    case 5:
        *low_mode = 3;
        *high_mode = 3;
        break;
    case 7:
    case 10:
        *high_mode = 0;
        break;
    case 3:
    case 4:
    case 6:
        *high_mode = 1;
        break;
    case -1:
        *high_mode = getmaxmode();
        break;
    default:
        *low_mode = -1;
        *high_mode = -1;
        break;
    }
}

void huge detectgraph(
    int far *graph_driver,
    int far *graph_mode)
{
    _gr_detectgraph(graph_driver, graph_mode);
    if (*graph_driver < 0)
        graphics_error = *graph_driver = -2;
}

static void near close_driver(void)
{
    detected_driver_image = default_driver_image;
    saved_driver_image = default_driver_image;
    active_driver_workspace = driver_workspace;
    active_driver_image = 0;
    active_font = 0;
    driver_allocation = 0;
    graphics_buffer = 0;

    *(unsigned _ds *)(active_driver_workspace + 14) = 0;
    *(unsigned _ds *)(active_driver_workspace + 12) = 0;
    *(unsigned _ds *)(active_driver_workspace + 16) = 0;
    *(unsigned _ds *)(active_driver_workspace + 40) = 0;
    *(unsigned _ds *)(active_driver_workspace + 38) = 0;
    *(unsigned _ds *)(active_driver_workspace + 42) = 0;
    active_driver_workspace[22] = 0;

    yasp = xasp = 1;
    driver_status = 0;
    registry_mode = 0;
}

static int near pascal open_graphics_file(
    char far *path,
    char far *name,
    unsigned far *size,
    int error)
{
    char full_name[100];

    *size = 0;
    concatenate_far_strings(full_name, path, name);
    if ((graphics_error =
            open_graphics_file_name(full_name, size, error)) != 0) {
        concatenate_far_strings(full_name, 0, name);
        if ((graphics_error =
                open_graphics_file_name(
                    full_name,
                    size,
                    error)) != 0)
            goto failure;
    }
    return 0;

failure:
    return 1;
}

static int near pascal load_graphics_driver(
    int driver,
    char far *path)
{
    concatenate_far_strings(
        driver_name,
        ((struct driver_entry _ds *)driver_entries)[driver].name,
        driver_extension);
    if ((detected_driver_image =
            ((struct driver_entry _ds *)driver_entries)[driver]
                .allocation) != 0) {
        driver_allocation = 0;
        driver_allocation_size = 0;
        goto success;
    }

    if (open_graphics_file(
            path,
            driver_name,
            &driver_allocation_size,
            -4) != 0)
        goto failure;

    if (allocate_graphics_memory(
            &driver_allocation,
            driver_allocation_size) != 0) {
        close_graphics_file();
        graphics_error = -5;
        goto failure;
    }

    if (read_graphics_file(
            0,
            driver_allocation_size,
            driver_allocation) != 0)
        goto release_driver;
    if (registerfarbgidriver(driver_allocation) == driver)
        goto registered;

    close_graphics_file();
    graphics_error = -4;

release_driver:
    release_graphics_memory(
        &driver_allocation,
        driver_allocation_size);

failure:
    return 0;

registered:
    detected_driver_image =
        ((struct driver_entry _ds *)driver_entries)[driver].allocation;
    close_graphics_file();

success:
    return 1;
}

void huge graphdefaults(void)
{
    struct palette_type far *default_palette;

    if (registry_mode == 0)
        _GraphNotInstalled();

    setviewport(
        0,
        0,
        active_driver->max_x,
        active_driver->max_y,
        1);
    default_palette = getdefaultpalette();

    current_palette = *default_palette;

    setallpalette(&current_palette);
    if (getpalettesize() != 1)
        setbkcolor(0);
    current_color = 0;
    setcolor(getmaxcolor());
    setfillpattern(default_fill_pattern, getmaxcolor());
    setfillstyle(1, getmaxcolor());
    setlinestyle(0, 0, 1);
    settextstyle(0, 0, 1);
    settextjustify(0, 2);
    setwritemode(0);
    moveto(0, 0);
}

void huge initgraph(
    int far *graph_driver,
    int far *graph_mode,
    char far *path)
{
    char far *end;
    union far_pointer overlay;
    unsigned index;
    int detected_mode;
    int driver;

    driver = 0;
    overlay.pointer = _BGI_ovr;
    driver_state_segment =
        overlay.words.segment + ((overlay.words.offset + 32) >> 4);
    driver_state_offset = 0;

    if (*graph_driver == 0) {
        while (driver < driver_count && *graph_driver == 0) {
            if (((struct driver_entry _ds *)driver_entries)[driver]
                    .detect != 0) {
                detected_mode =
                    ((struct driver_entry _ds *)driver_entries)[driver]
                        .detect();
                if (detected_mode >= 0) {
                    current_driver = driver;
                    *graph_driver = driver + 128;
                    *graph_mode = detected_mode;
                    break;
                }
            }
            ++driver;
        }
    }

    _autodetect((int far *)&current_driver, graph_driver, graph_mode);
    if (*graph_driver < 0) {
        graphics_error = -2;
        *graph_driver = -2;
        goto failure;
    }

    current_mode = *graph_mode;
    if (path == 0) {
        font_path[0] = '\0';
    } else {
        copy_far_string(font_path, path);
        if (font_path[0] != '\0') {
            end = find_far_string_end(font_path);
            if (*(end - 1) != ':' && *(end - 1) != '\\') {
                *end++ = '\\';
                *end = '\0';
            }
        }
    }

    if (*graph_driver > 128)
        current_driver = *graph_driver & 127;
    if (!load_graphics_driver(current_driver, font_path)) {
        *graph_driver = graphics_error;
        goto failure;
    }

    for (index = 0; index < sizeof(driver_workspace); ++index) {
        driver_workspace[index] = 0;
    }

    if (recovered_allocate_graphics_memory(
            (void far *far *)(driver_workspace + 12),
            graphics_buffer_size) != 0) {
        graphics_error = -5;
        *graph_driver = -5;
        recovered_release_graphics_memory(
            &driver_allocation,
            driver_allocation_size);
        goto failure;
    }

    driver_workspace[1] = 0;
    driver_workspace[22] = 0;
    graphics_buffer =
        *(void far * _ds *)(driver_workspace + 12);
    *(void far * _ds *)(driver_workspace + 38) = graphics_buffer;
    *(unsigned _ds *)(driver_workspace + 16) = graphics_buffer_size;
    *(unsigned _ds *)(driver_workspace + 42) = graphics_buffer_size;
    *(int far * _ds *)(driver_workspace + 26) = &graphics_error;

    if (graph_active != 0)
        _reinstalldevice(driver_workspace);
    else
        _installdevice(driver_workspace);

    __move(
        &driver_state_storage,
        (void far *)(
            ((unsigned long)(unsigned)(
                (unsigned long)detected_driver_image >> 16) << 16)
            | (unsigned)detected_driver_image),
        sizeof(driver_state_storage));
    _initdevice(driver_workspace);
    if (driver_state_storage.reserved != 0) {
        graphics_error = driver_state_storage.reserved;
failure:
        close_driver();
    } else {
        active_driver_workspace = driver_workspace;
        active_driver = &driver_state_storage;
        maximum_mode = getmaxmode();
        xasp = driver_state_storage.x_aspect;
        yasp = 10000;
        registry_mode = graph_active = 3;
        graphdefaults();
        graphics_error = 0;
    }
}

int huge installuserdriver(
    char far *name,
    int (far *detect)(void))
{
    char far *end;
    register int index;

    end = find_far_string_end(name) - 1;
    while (*end == ' ' && (unsigned)end >= (unsigned)name) {
        *end = '\0';
        --end;
    }
    uppercase_far_string(name);

    for (index = 0; index < driver_count; ++index) {
        if (compare_far_bytes(
                name,
                ((struct driver_entry _ds *)driver_entries)[index].name,
                8) == 0) {
            ((struct driver_entry _ds *)driver_entries)[index].detect =
                detect;
            return index + 1;
        }
    }

    if (driver_count >= 10) {
        return graphics_error = -11;
    }

    copy_far_string(
        ((struct driver_entry _ds *)driver_entries)[driver_count].name,
        name);
    copy_far_string(
        ((struct driver_entry _ds *)driver_entries)[driver_count]
            .file_name,
        name);
    ((struct driver_entry _ds *)driver_entries)[driver_count].detect =
        detect;
    return driver_count++;
}

int huge installuserfont(char far *name)
{
    char far *end;
    register int index;

    end = find_far_string_end(name) - 1;
    while (*end == ' ' && (unsigned)end >= (unsigned)name) {
        *end = '\0';
        --end;
    }
    uppercase_far_string(name);

    for (index = 0; index < font_count; ++index) {
        if (compare_far_bytes(
                name,
                ((struct font_entry _ds *)font_entries)[index].name,
                4) == 0)
            return index + 1;
    }

    if (font_count >= 20) {
        return graphics_error = -11;
    }

    *(unsigned long _ds *)
        ((struct font_entry _ds *)font_entries)[font_count].name =
        *(unsigned long _ds *)name;
    ++font_count;
    return font_count;
}

/* The fixed-length state copy is shared with initgraph's recovered helper. */
void huge setgraphmode(register int mode)
{
    if (registry_mode == 2)
        return;
    if (mode > maximum_mode) {
        graphics_error = -10;
        return;
    }
    if (active_driver_image != 0) {
        saved_driver_image = active_driver_image;
        active_driver_image = 0;
    }
    current_mode = mode;
    _gr_setgraphmode(mode);
    __move(
        &driver_state_storage,
        (void far *)(
            ((unsigned long)driver_state_segment << 16)
            | driver_state_offset),
        sizeof(driver_state_storage));
    active_driver = &driver_state_storage;
    active_driver_workspace = driver_workspace;
    xasp = driver_state_storage.x_aspect;
    yasp = 10000;
    graphdefaults();
}

int huge getgraphmode(void)
{
    if (!graph_active) {
        graphics_error = -1;
        return -1;
    }
    return current_mode;
}

void huge restorecrtmode(void)
{
    _gr_restorecrtmode();
    if (active_driver_image == 0) {
        active_driver_image = saved_driver_image;
        saved_driver_image = default_driver_image;
    }
}

void huge closegraph(void)
{
    register unsigned index;
    register struct font_entry _ds *entry;

    if (!graph_active) {
        graphics_error = -1;
        return;
    }
    graph_active = 0;
    restorecrtmode();
    release_graphics_memory(&graphics_buffer, graphics_buffer_size);
    if (driver_allocation != 0) {
        release_graphics_memory(
            &driver_allocation,
            driver_allocation_size);
        ((struct driver_entry _ds *)driver_entries)
            [current_driver].allocation = 0;
    }
    close_driver();
    index = 0;
    entry = (struct font_entry _ds *)font_entries;
    while (index < 20) {
        if (entry->name[0] != '\0'
            && entry->allocation_size != 0) {
            release_graphics_memory(
                &entry->allocation,
                entry->allocation_size);
            entry->allocation = 0;
            entry->font = 0;
            entry->allocation_size = 0;
        }
        ++index;
        ++entry;
    }
}

void huge cleardevice(void)
{
    _gr_cleardevice();
    moveto(0, 0);
}

void huge setviewport(
    register int left,
    register int top,
    int right,
    int bottom,
    int clip)
{
    if (left < 0
        || top < 0
        || right > active_driver->max_x
        || bottom > active_driver->max_y
        || right < left
        || bottom < top) {
        graphics_error = -11;
    } else {
        current_viewport.left = left;
        current_viewport.top = top;
        current_viewport.right = right;
        current_viewport.bottom = bottom;
        current_viewport.clip = clip;
        _gr_setviewport(left, top, right, bottom, clip);
        moveto(0, 0);
    }
}

void huge getviewsettings(struct viewport_type far *settings)
{
    *settings = current_viewport;
}

void huge clearviewport(void)
{
    struct fill_settings saved = current_fill_settings;

    setfillstyle(0, 0);
    bar(
        0,
        0,
        current_viewport.right - current_viewport.left,
        current_viewport.bottom - current_viewport.top);
    if (saved.pattern == 12)
        setfillpattern(current_fill_pattern, saved.color);
    else
        setfillstyle(saved.pattern, saved.color);
    moveto(0, 0);
}

void huge moveto(int x, int y)
{
    driver_move_to(x, y);
    current_x = x;
    current_y = y;
}

void huge moverel(int dx, int dy)
{
    moveto(current_x + dx, current_y + dy);
}

int huge getx(void)
{
    return current_x;
}

int huge gety(void)
{
    return current_y;
}

int huge getmaxx(void)
{
    return active_driver->max_x;
}

int huge getmaxy(void)
{
    return active_driver->max_y;
}

char far *huge getdrivername(void)
{
    if (registry_mode != 3)
        return (char far *)0;
    return (char far *)
        ((struct driver_entry _ds *)driver_entries + current_driver);
}

char far *huge getmodename(int mode)
{
    copy_far_string(mode_name, driver_get_mode_name(mode));
    return mode_name;
}

void huge lineto(int x, int y)
{
    driver_line_to(x, y);
    moveto(x, y);
}

void huge linerel(int dx, int dy)
{
    driver_line_to(current_x + dx, current_y + dy);
    moveto(current_x + dx, current_y + dy);
}

void huge getlinesettings(struct line_settings far *settings)
{
    *settings = current_line_settings;
}

void huge setlinestyle(int style, unsigned pattern, int thickness)
{
    if ((unsigned)style > 4 || (unsigned)thickness > 3) {
        graphics_error = -11;
        return;
    }
    current_line_settings.style = style;
    current_line_settings.pattern = pattern;
    current_line_settings.thickness = thickness;
    driver_set_line_style(style, pattern, thickness);
}

void huge rectangle(int left, int top, int right, int bottom)
{
    driver_draw_line(left, top, right, top);
    driver_draw_line(right, top, right, bottom);
    driver_draw_line(right, bottom, left, bottom);
    driver_draw_line(left, bottom, left, top);
}

void huge getfillsettings(struct fill_settings far *settings)
{
    *settings = current_fill_settings;
}

void huge setfillstyle(int pattern, int color)
{
    if ((unsigned)pattern > 11) {
        graphics_error = -11;
        return;
    }
    current_fill_settings.pattern = pattern;
    current_fill_settings.color = color;
    driver_set_fill_style(pattern, color);
}

void huge getfillpattern(char far *pattern)
{
    __move(pattern, current_fill_pattern, sizeof(current_fill_pattern));
}

void huge setfillpattern(char far *pattern, int color)
{
    if ((unsigned)color > getmaxcolor()) {
        graphics_error = -11;
        return;
    }
    current_fill_settings.pattern = 12;
    current_fill_settings.color = color;

    __move(current_fill_pattern, pattern, sizeof(current_fill_pattern));

    _gr_setfillpattern(pattern, color);
}

static int near pascal scale_radius(unsigned radius)
{
    return radius * (long)xasp / yasp;
}

void huge arc(
    int x,
    int y,
    int start_angle,
    int end_angle,
    int radius)
{
    ellipse(
        x,
        y,
        start_angle,
        end_angle,
        radius,
        scale_radius(radius));
}

void huge circle(int x, int y, int radius)
{
    ellipse(x, y, 0, 360, radius, scale_radius(radius));
}

void huge getaspectratio(int far *x_aspect, int far *y_aspect)
{
    *x_aspect = xasp;
    *y_aspect = yasp;
}

void huge setaspectratio(int x_aspect, int y_aspect)
{
    xasp = x_aspect;
    yasp = y_aspect;
}

void huge pieslice(
    int x,
    int y,
    int start_angle,
    int end_angle,
    int radius)
{
    sector(
        x,
        y,
        start_angle,
        end_angle,
        radius,
        scale_radius(radius));
}

void huge setbkcolor(int color)
{
    if ((unsigned)color > 15)
        return;
    current_background_color = color;
    if (color == 0)
        current_palette.colors[0] = 0;
    else
        current_palette.colors[0] = current_palette.colors[color];
    _gr_setbkcolor(current_palette.colors[0]);
}

int huge getcolor(void)
{
    return current_color;
}

int huge getbkcolor(void)
{
    return current_background_color;
}

void huge setallpalette(struct palette_type far *palette)
{
    unsigned index;
    unsigned count;
    struct palette_type far *source = palette;
    struct driver_palette_type driver_palette;

    if (registry_mode == 0)
        return;
    count = source->size > 16 ? 16 : source->size;
    for (index = 0; index < count; ++index) {
        if (source->colors[index] > -1)
            current_palette.colors[index] = source->colors[index];
    }
    if (source->colors[0] != -1)
        current_background_color = 0;

    driver_palette.palette = current_palette;

    driver_palette.trailer = palette_trailer;
    _gr_setallpalette(&driver_palette);
}

void huge setpalette(int color_number, int color)
{
    if (registry_mode != 0
        && (unsigned)color_number <= current_palette.size - 1
        && color >= 0) {
        current_palette.colors[color_number] = color;
        if (color_number == 0)
            current_background_color = 0;
        _gr_setpalette(color_number, color);
    }
}

void huge getpalette(struct palette_type far *palette)
{
    *palette = current_palette;
}

unsigned huge imagesize(int left, int top, int right, int bottom)
{
    unsigned result = _gr_imagesize(left, top, right, bottom);
    if (result == (unsigned)-1)
        graphics_error = -11;
    return result;
}

void huge putimage(
    int left,
    int top,
    void far *bitmap,
    int operation)
{
    unsigned width;
    unsigned height;
    unsigned original_height;

    width = *(unsigned far *)bitmap;
    original_height = height = *((unsigned far *)bitmap + 1);
    height = active_driver->max_y - (top + origin_y);
    if (height > original_height)
        height = original_height;
    if (left + origin_x + width > active_driver->max_x
        || left + origin_x < 0
        || height < 0
        || top + origin_y < 0)
        return;
    *((unsigned far *)bitmap + 1) = height;
    _gr_putimage(left, top, bitmap, operation);
    *((unsigned far *)bitmap + 1) = original_height;
}

void huge gettextsettings(struct text_settings far *settings)
{
    *settings = current_text_settings;
}

void huge outtext(char far *text)
{
    outtextxy(current_x, current_y, text);
    if (current_text_settings.horizontal_justify == 0
        && current_text_settings.direction == 0)
        moveto(current_x + textwidth(text), current_y);
}

void huge settextjustify(
    int horizontal_justify,
    int vertical_justify)
{
    if (horizontal_justify < 0
        || horizontal_justify > 2
        || vertical_justify < 0
        || vertical_justify > 2) {
        graphics_error = -11;
    } else {
        current_text_settings.horizontal_justify = horizontal_justify;
        current_text_settings.vertical_justify = vertical_justify;
        _gr_settextjustify(horizontal_justify, vertical_justify);
    }
}

void huge settextstyle(
    register int font,
    int direction,
    int char_size)
{
    unsigned font_size;
    void far *allocated_font;
    void far *aligned_font;
    struct font_entry _ds *old_entry;
    register struct font_entry _ds *entry;

    if (active_driver->kind == 3 || font == 0)
        goto set_style;
    if (font < 0 || font > font_count) {
        graphics_error = -14;
        goto use_default;
    }
    if (font == current_text_settings.font)
        goto set_style;

    entry = &((struct font_entry _ds *)font_entries)[font - 1];
    if (font == loaded_font)
        goto select_font;

    if (((struct font_entry _ds *)font_entries)
            [loaded_font - 1].allocation_size != 0) {
        old_entry =
            &((struct font_entry _ds *)font_entries)[loaded_font - 1];
        release_graphics_memory(
            &old_entry->allocation,
            old_entry->allocation_size);
        old_entry->allocation = 0;
        old_entry->font = 0;
        old_entry->allocation_size = 0;
    }

    if (entry->font == 0) {
        concatenate_far_strings(
            font_name,
            entry->name,
            font_extension);
        if (open_graphics_file(
                font_path,
                font_name,
                &font_size,
                -13) != 0) {
            if (graphics_error == -3)
                graphics_error = -8;
            goto use_default;
        }
        if (allocate_graphics_memory(
                &allocated_font,
                font_size + 16) != 0) {
            close_graphics_file();
            graphics_error = -9;
            goto use_default;
        }
        aligned_font = (void far *)
            (((unsigned long)(
                (unsigned)((unsigned long)allocated_font >> 16)
                + (((unsigned)allocated_font + 15) / 16))
              << 16)
             | (unsigned)0);
        if (read_graphics_file(
                0,
                font_size,
                aligned_font) != 0) {
            release_graphics_memory(
                &allocated_font,
                font_size + 16);
            goto use_default;
        }
        close_graphics_file();
        if (registerfarbgifont(aligned_font) != font) {
            release_graphics_memory(
                &allocated_font,
                font_size + 16);
            goto invalid_font;
        }
        entry->allocation = allocated_font;
        entry->allocation_size = font_size + 16;
    }
    loaded_font = font;

select_font:
    active_font = entry->font;
    goto set_style;

invalid_font:
    graphics_error = -13;

use_default:
    font = 0;
    char_size = 1;

set_style:
    current_text_settings.font = font;
    current_text_settings.direction = direction;
    current_text_settings.char_size = char_size;
    _gr_settextstyle(font, direction, char_size);
}

void huge setusercharsize(
    int multiplier_x,
    int divisor_x,
    int multiplier_y,
    int divisor_y)
{
    if ((unsigned)multiplier_x <= active_driver->max_x
        && (unsigned)divisor_x <= active_driver->max_x
        && (unsigned)multiplier_y <= active_driver->max_y
        && (unsigned)divisor_y <= active_driver->max_y) {
        _gr_setusercharsize(
            multiplier_x,
            divisor_x,
            multiplier_y,
            divisor_y);
    }
    current_text_settings.char_size = 0;
}

int huge textheight(char far *text)
{
    return _gr_textheight();
}
