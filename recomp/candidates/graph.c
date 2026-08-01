/*
 * Semantic Turbo C recovery of GRAPH from Turbo C 2.x GRAPHICS.LIB.
 *
 * The archived GRAPH object is 2,587 code bytes long and all 49 public
 * ranges match MAJIK.EXE at load-image offset 0x1A0B.  The original object
 * talks to BGI drivers through Borland's private register ABI.  That ABI is
 * represented here by one typed call boundary so that every recovered public
 * routine remains ordinary C and can be translated mechanically to Rust.
 */

struct word_registers {
    unsigned ax;
    unsigned bx;
    unsigned cx;
    unsigned dx;
    unsigned si;
    unsigned di;
    unsigned cflag;
    unsigned flags;
};

struct byte_registers {
    unsigned char al;
    unsigned char ah;
    unsigned char bl;
    unsigned char bh;
    unsigned char cl;
    unsigned char ch;
    unsigned char dl;
    unsigned char dh;
};

union bios_registers {
    struct word_registers x;
    struct byte_registers h;
};

struct bgi_call {
    unsigned ax;
    unsigned bx;
    unsigned cx;
    unsigned dx;
    void far *pointer;
};

struct palette_type {
    unsigned char size;
    signed char colors[16];
};

struct arc_coords {
    int x;
    int y;
    int x_start;
    int y_start;
    int x_end;
    int y_end;
};

struct mode_info {
    unsigned char reserved[8];
    unsigned bytes_per_scanline_offset;
    unsigned char active_page_entry[2];
    unsigned active_page;
    unsigned visual_page;
    unsigned write_mode;
};

struct font_info {
    unsigned char reserved;
    unsigned char kind;
    unsigned char reserved_state[14];
    unsigned char x_scale;
    unsigned char y_scale;
};

union far_pointer {
    void far *pointer;
    struct {
        unsigned offset;
        unsigned segment;
    } words;
};

extern int cdecl int86(
    int interrupt_number,
    union bios_registers *input,
    union bios_registers *output);
extern unsigned char cdecl inportb(int port);

/*
 * Portable semantic boundary for the private BGI register protocol.
 * A later DOS backend can implement this from the original BGI drivers;
 * the Rust port can implement the same command contract natively.
 */
extern void far _bgi_driver_call(
    unsigned command,
    struct bgi_call far *call);
extern void far _bgi_mode_call(
    unsigned mode_entry,
    int value);

extern unsigned _StatOfs;
extern unsigned _StatSeg;
extern unsigned char _drawcolor;
extern unsigned char _fillcolor;
extern unsigned char _linestyle;
extern unsigned char _fillstyle;
extern void far *_BGI_ADD;
extern void far *_FON_ADD;
extern unsigned char _BGI_auto;

void far _reinstalldevice(unsigned char far *workspace);

static signed char internal_driver = -1;
static unsigned char graph_mode;
static signed char graph_driver;
static unsigned char maximum_mode;
static unsigned char line_thickness;
static void far *device_workspace;
static unsigned char saved_video_mode = 0xff;
static unsigned char saved_equipment;

static unsigned char internal_driver_map[14] = {
    0, 0, 0, 1, 1, 1, 2, 3, 4, 1, 5, 6, 7, 0xff
};

static unsigned char default_mode_map[14] = {
    0, 4, 5, 1, 0, 0, 0, 0, 5, 2, 0, 0, 0, 0
};

static unsigned char maximum_mode_map[14] = {
    4, 5, 1, 1, 0, 1, 0, 5, 2, 0, 0, 0, 0, 0x7f
};

static void near clear_call(struct bgi_call *call)
{
    call->ax = 0;
    call->bx = 0;
    call->cx = 0;
    call->dx = 0;
    call->pointer = 0;
}

static void near driver_call(unsigned command, struct bgi_call *call)
{
    _bgi_driver_call(command, call);
}

static unsigned near absolute_distance(int first, int second)
{
    int distance;

    distance = second - first;
    if (distance < 0)
        distance = -distance;
    return (unsigned)distance;
}

static unsigned near far_string_length(const char far *text)
{
    unsigned length;

    length = 0;
    while (text[length] != '\0')
        ++length;
    return length;
}

static void near save_text_mode(void)
{
    union bios_registers input;
    union bios_registers output;
    unsigned char far *equipment;

    if (saved_video_mode != 0xff)
        return;

    if (_BGI_auto == 0xa5) {
        saved_video_mode = 0;
        return;
    }

    input.x.ax = 0x0f00;
    int86(0x10, &input, &output);
    saved_video_mode = output.h.al;

    equipment = (unsigned char far *)0x00400010L;
    saved_equipment = *equipment;
    if (graph_driver != 5 && graph_driver != 7)
        *equipment = (unsigned char)((saved_equipment & 0xcf) | 0x20);
}

void far postdevice(void)
{
    struct bgi_call call;

    clear_call(&call);
    driver_call(6, &call);
}

void far _installdevice(unsigned char far *workspace)
{
    saved_video_mode = 0xff;
    _reinstalldevice(workspace);
}

void far _reinstalldevice(unsigned char far *workspace)
{
    struct bgi_call call;
    union far_pointer state;
    unsigned high_mode;

    clear_call(&call);
    high_mode = maximum_mode;
    if (graph_driver == 5)
        high_mode = 3;

    call.cx = (high_mode << 8) | graph_mode;
    if (workspace[22] != 0) {
        call.ax = 0x0100;
        call.pointer = workspace;
    } else {
        call.pointer = _BGI_ADD;
    }

    driver_call(0, &call);
    state.pointer = call.pointer;
    _StatOfs = state.words.offset;
    _StatSeg = state.words.segment;
}

void far _gr_setviewport(
    int left,
    int top,
    int right,
    int bottom,
    int clip)
{
    struct bgi_call call;

    clear_call(&call);
    call.ax = (unsigned)left;
    call.bx = (unsigned)top;
    call.cx = (unsigned)right;
    call.dx = (unsigned)bottom;
    if (!clip)
        call.ax |= 0x8000;
    driver_call(0x38, &call);
}

void far _gr_setgraphmode(int mode)
{
    struct bgi_call call;

    save_text_mode();
    if ((unsigned)mode < 10) {
        graph_mode = (unsigned char)mode;
        _reinstalldevice((unsigned char far *)device_workspace);
    }

    clear_call(&call);
    call.pointer = (void far *)((((unsigned long)_StatSeg) << 16) |
                               _StatOfs);
    driver_call(2, &call);
}

void far _gr_restorecrtmode(void)
{
    union bios_registers input;
    union bios_registers output;
    unsigned char far *equipment;
    struct bgi_call call;

    if (saved_video_mode == 0xff)
        return;

    clear_call(&call);
    driver_call(6, &call);
    if (_BGI_auto != 0xa5) {
        equipment = (unsigned char far *)0x00400010L;
        *equipment = saved_equipment;
        input.x.ax = saved_video_mode;
        int86(0x10, &input, &output);
    }
    saved_video_mode = 0xff;
}

void far setvisualpage(int page)
{
    _bgi_mode_call(12, page);
}

void far setactivepage(int page)
{
    _bgi_mode_call(10, page);
}

void far setwritemode(int mode)
{
    _bgi_mode_call(14, mode);
}

void far _gr_setfillpattern(char far *pattern, int color)
{
    struct bgi_call call;

    _fillcolor = (unsigned char)color;
    clear_call(&call);
    call.ax = ((unsigned)_fillcolor << 8) | _drawcolor;
    driver_call(0x1e, &call);

    _fillstyle = 12;
    clear_call(&call);
    call.ax = 0xffff;
    call.pointer = pattern;
    driver_call(0x20, &call);
}

void far _gr_settextjustify(int horizontal, int vertical)
{
    struct bgi_call call;

    clear_call(&call);
    call.ax = ((unsigned)(unsigned char)vertical << 8) |
              (unsigned char)horizontal;
    driver_call(0x2a, &call);
}

unsigned far _gr_imagesize(int left, int top, int right, int bottom)
{
    struct bgi_call call;
    struct mode_info far *mode;
    union far_pointer mode_address;
    union far_pointer bytes_per_scanline;
    unsigned width;
    unsigned height;
    unsigned long size;

    clear_call(&call);
    driver_call(0x32, &call);
    mode = (struct mode_info far *)call.pointer;
    mode_address.pointer = mode;
    bytes_per_scanline.words.offset = mode->bytes_per_scanline_offset;
    bytes_per_scanline.words.segment = mode_address.words.segment;

    width = (absolute_distance(left, right) + 1 + 7) >> 3;
    height = absolute_distance(top, bottom) + 1;
    size = (unsigned long)width *
           ((unsigned (far *)(void))bytes_per_scanline.pointer)() *
           height + 6;
    if (size > 0xffffL)
        return 0;
    return (unsigned)size;
}

static int near ega_information(union bios_registers *result)
{
    union bios_registers input;

    input.x.ax = 0x1200;
    input.h.bl = 0x10;
    input.h.bh = 0xff;
    input.h.cl = 0x0f;
    int86(0x10, &input, result);
    return result->h.cl < 12 &&
           result->h.bh <= 1 &&
           result->h.bl <= 3;
}

static int near vga_present(void)
{
    union bios_registers input;
    union bios_registers output;

    input.x.ax = 0x1a00;
    int86(0x10, &input, &output);
    if (output.h.al != 0x1a)
        return 0;
    return output.h.bl == 7 ||
           output.h.bl == 8 ||
           (output.h.bl >= 11 && output.h.bl <= 12);
}

static int near ega_switch_setting(unsigned char setting)
{
    return setting < 2 || (setting >= 6 && setting < 8);
}

static void near refine_ega(union bios_registers *ega)
{
    unsigned far *signature;

    graph_driver = 4;
    if (ega->h.bh == 1) {
        graph_driver = 5;
        return;
    }
    if (ega_switch_setting(ega->h.cl) || ega->h.bl == 0)
        return;

    graph_driver = 3;
    if (vga_present()) {
        graph_driver = 9;
        return;
    }

    signature = (unsigned far *)0xc0000039L;
    if (signature[0] == 0x345a && signature[1] == 0x3934)
        graph_driver = 9;
}

static int near hercules_kind(void)
{
    unsigned count;
    unsigned changes;
    unsigned char previous;
    unsigned char current;

    changes = 0;
    previous = inportb(0x3ba) & 0x80;
    for (count = 0; count != 0x8000; ++count) {
        current = inportb(0x3ba) & 0x80;
        if (current != previous) {
            previous = current;
            ++changes;
            if (changes >= 10)
                break;
        }
    }
    if (changes < 10)
        return 0;

    for (count = 0; count != 0x8000; ++count) {
        current = inportb(0x3ba) & 0x30;
        if (current != 0x10)
            return 1;
    }
    return 2;
}

static int near pc3270_present(void)
{
    union bios_registers input;
    union bios_registers output;
    unsigned char far *description;

    input.x.ax = 0x3006;
    input.x.cx = 0;
    input.x.dx = 0;
    int86(0x10, &input, &output);
    if ((output.x.cx | output.x.dx) == 0)
        return 0;

    description = (unsigned char far *)
        ((((unsigned long)output.x.cx) << 16) | output.x.dx);
    if (description[2] != 0 && description[2] != 2)
        return 0;
    return (inportb(0x188) & 4) != 0;
}

static int near color_memory_present(void)
{
    unsigned far *cell;
    unsigned inverted;

    cell = (unsigned far *)0xb8000000L;
    inverted = ~*cell;
    *cell = inverted;
    return *cell == inverted;
}

static void near detect_hardware(void)
{
    union bios_registers input;
    union bios_registers output;

    input.x.ax = 0x0f00;
    int86(0x10, &input, &output);
    if (output.h.al == 7) {
        if (ega_information(&output)) {
            refine_ega(&output);
            return;
        }
        if (hercules_kind() != 0) {
            graph_driver = 7;
            return;
        }
        if (color_memory_present())
            graph_driver = 1;
        return;
    }

    if (ega_information(&output)) {
        refine_ega(&output);
        return;
    }
    if (pc3270_present()) {
        graph_driver = 10;
        return;
    }

    graph_driver = 1;
    if (vga_present())
        graph_driver = 2;
}

static void near apply_detected_driver(void)
{
    unsigned driver;

    driver = (unsigned char)graph_driver;
    if (driver >= 14)
        return;
    internal_driver = (signed char)internal_driver_map[driver];
    graph_mode = default_mode_map[driver];
    maximum_mode = maximum_mode_map[driver];
}

static void near apply_explicit_driver(void)
{
    unsigned driver;

    driver = (unsigned char)graph_driver;
    if (driver >= 14)
        return;
    maximum_mode = maximum_mode_map[driver];
    internal_driver = (signed char)internal_driver_map[driver];
}

static void near autodetect_result(
    int far *graph_driver_result,
    int far *graph_mode_result)
{
    detect_hardware();
    apply_detected_driver();
    *graph_driver_result = graph_driver;
    *graph_mode_result = graph_mode;
}

void far _autodetect(
    int far *current,
    int far *graph_driver_result,
    int far *graph_mode_result)
{
    internal_driver = -1;
    graph_mode = 0;
    maximum_mode = 10;
    graph_driver = (signed char)*graph_driver_result;

    if (graph_driver == 0) {
        autodetect_result(graph_driver_result, graph_mode_result);
    } else {
        graph_mode = (unsigned char)*graph_mode_result;
        if (graph_driver < 0)
            return;
        apply_explicit_driver();
    }
    *current = internal_driver;
}

void far _gr_detectgraph(
    int far *graph_driver_result,
    int far *graph_mode_result)
{
    signed char saved_internal_driver;

    saved_internal_driver = internal_driver;
    autodetect_result(graph_driver_result, graph_mode_result);
    internal_driver = saved_internal_driver;
}

void far _initdevice(unsigned char far *workspace)
{
    struct bgi_call call;

    save_text_mode();
    device_workspace = workspace;
    clear_call(&call);
    call.pointer = workspace;
    driver_call(2, &call);
}

void far _gr_cleardevice(void)
{
    struct bgi_call call;

    clear_call(&call);
    driver_call(4, &call);
}

void far _gr_moveto(int x, int y)
{
    struct bgi_call call;

    clear_call(&call);
    call.ax = (unsigned)x;
    call.bx = (unsigned)y;
    driver_call(8, &call);
}

void far _gr_lineto(int x, int y)
{
    struct bgi_call call;

    clear_call(&call);
    call.ax = (unsigned)x;
    call.bx = (unsigned)y;
    driver_call(0x0a, &call);
}

void far line(int x1, int y1, int x2, int y2)
{
    struct bgi_call call;

    clear_call(&call);
    call.ax = (unsigned)x1;
    call.bx = (unsigned)y1;
    call.cx = (unsigned)x2;
    call.dx = (unsigned)y2;
    driver_call(0x0c, &call);
}

void far drawpoly(int point_count, int far *points)
{
    struct bgi_call call;

    clear_call(&call);
    call.ax = 6;
    call.cx = (unsigned)point_count;
    call.pointer = points;
    driver_call(0x0e, &call);
}

void far fillpoly(int point_count, int far *points)
{
    struct bgi_call call;

    clear_call(&call);
    call.ax = 7;
    call.cx = (unsigned)point_count;
    call.pointer = points;
    driver_call(0x0e, &call);
}

void far bar(int left, int top, int right, int bottom)
{
    struct bgi_call call;

    clear_call(&call);
    call.ax = (unsigned)left;
    call.bx = (unsigned)top;
    call.cx = (unsigned)right;
    call.dx = (unsigned)bottom;
    driver_call(0x12, &call);
}

void far bar3d(
    int left,
    int top,
    int right,
    int bottom,
    int depth,
    int top_flag)
{
    struct bgi_call call;
    int swap;

    if (left > right) {
        swap = left;
        left = right;
        right = swap;
    }
    if (top < bottom) {
        swap = top;
        top = bottom;
        bottom = swap;
    }

    _gr_moveto(left, top);
    clear_call(&call);
    call.ax = (unsigned)right;
    call.bx = (unsigned)bottom;
    call.cx = (unsigned)depth;
    call.dx = (unsigned)(unsigned char)top_flag;
    driver_call(0x10, &call);
}

void far ellipse(
    int x,
    int y,
    int start_angle,
    int end_angle,
    int x_radius,
    int y_radius)
{
    struct bgi_call call;

    _gr_moveto(x, y);
    clear_call(&call);
    call.ax = (unsigned)start_angle;
    call.bx = (unsigned)end_angle;
    call.cx = (unsigned)x_radius;
    call.dx = (unsigned)y_radius;
    driver_call(0x14, &call);
}

void far fillellipse(int x, int y, int x_radius, int y_radius)
{
    struct bgi_call call;

    _gr_moveto(x, y);
    clear_call(&call);
    call.ax = (unsigned)x_radius;
    call.bx = (unsigned)y_radius;
    driver_call(0x18, &call);

    clear_call(&call);
    call.bx = 360;
    call.cx = (unsigned)x_radius;
    call.dx = (unsigned)y_radius;
    driver_call(0x14, &call);
}

void far sector(
    int x,
    int y,
    int start_angle,
    int end_angle,
    int x_radius,
    int y_radius)
{
    struct bgi_call call;

    _gr_moveto(x, y);
    clear_call(&call);
    call.ax = (unsigned)start_angle;
    call.bx = (unsigned)end_angle;
    call.cx = (unsigned)x_radius;
    call.dx = (unsigned)y_radius;
    driver_call(0x16, &call);
}

void far getarccoords(struct arc_coords far *coordinates)
{
    struct bgi_call call;
    unsigned far *source;
    unsigned far *destination;
    unsigned count;

    clear_call(&call);
    call.ax = 0xffff;
    driver_call(0x14, &call);
    source = (unsigned far *)call.pointer;
    destination = (unsigned far *)coordinates;
    for (count = 0; count < 6; ++count)
        destination[count] = source[count];
}

void far setcolor(int color)
{
    struct bgi_call call;

    _drawcolor = (unsigned char)color;
    clear_call(&call);
    call.ax = ((unsigned)_fillcolor << 8) | _drawcolor;
    driver_call(0x1e, &call);
}

int far getmaxcolor(void)
{
    struct bgi_call call;

    clear_call(&call);
    driver_call(0x3a, &call);
    return call.cx;
}

int far getpalettesize(void)
{
    struct bgi_call call;

    clear_call(&call);
    driver_call(0x3a, &call);
    return call.bx;
}

struct palette_type far *far getdefaultpalette(void)
{
    struct bgi_call call;

    clear_call(&call);
    call.ax = 1;
    driver_call(0x3a, &call);
    return (struct palette_type far *)call.pointer;
}

char far *far _gr_getmodename(int mode_number)
{
    struct bgi_call call;

    clear_call(&call);
    call.ax = 2;
    call.cx = (unsigned)mode_number;
    driver_call(0, &call);
    return ((char far *)call.pointer) + 1;
}

int far getmaxmode(void)
{
    struct bgi_call call;

    clear_call(&call);
    call.ax = 1;
    driver_call(0, &call);
    return (int)call.cx - 1;
}

void far _gr_setbkcolor(int color)
{
    struct bgi_call call;

    clear_call(&call);
    call.ax = 0xffff;
    call.bx = (unsigned)(unsigned char)color;
    driver_call(0x1a, &call);
}

void far setrgbpalette(
    int color_number,
    int red,
    int green,
    int blue)
{
    struct bgi_call call;

    clear_call(&call);
    call.ax = (unsigned)color_number | 0x8000;
    call.bx = (unsigned)red;
    call.cx = (unsigned)green;
    call.dx = (unsigned)blue;
    driver_call(0x1a, &call);
}

void far _gr_setpalette(int color_number, int color)
{
    struct bgi_call call;

    clear_call(&call);
    call.ax = (unsigned)(unsigned char)color_number;
    call.bx = (unsigned)color;
    driver_call(0x1a, &call);
}

void far _gr_setallpalette(struct palette_type far *palette)
{
    struct bgi_call call;

    clear_call(&call);
    call.pointer = &palette->colors[0];
    driver_call(0x1c, &call);
}

void far _gr_setlinestyle(int style, unsigned pattern, int thickness)
{
    struct bgi_call call;

    _linestyle = (unsigned char)style;
    line_thickness = (unsigned char)thickness;
    clear_call(&call);
    call.ax = (unsigned)style;
    call.bx = pattern;
    call.cx = (unsigned)(unsigned char)thickness;
    driver_call(0x22, &call);
}

void far floodfill(int x, int y, int border)
{
    struct bgi_call call;

    clear_call(&call);
    call.ax = (unsigned)x;
    call.bx = (unsigned)y;
    call.cx = (unsigned)border;
    driver_call(0x2c, &call);
}

void far _gr_setfillstyle(int pattern, int color)
{
    struct bgi_call call;

    _fillcolor = (unsigned char)color;
    clear_call(&call);
    call.ax = ((unsigned)_fillcolor << 8) | _drawcolor;
    driver_call(0x1e, &call);

    _fillstyle = (unsigned char)pattern;
    clear_call(&call);
    call.ax = (unsigned)(unsigned char)pattern << 8;
    driver_call(0x20, &call);
}

void far outtextxy(int x, int y, char far *text)
{
    struct bgi_call call;

    _gr_moveto(x, y);
    clear_call(&call);
    call.cx = far_string_length(text);
    call.pointer = text;
    driver_call(0x26, &call);
}

void far _gr_settextstyle(int font, int direction, int char_size)
{
    struct bgi_call call;
    struct font_info far *font_data;
    unsigned x_scale;
    unsigned y_scale;

    font_data = (struct font_info far *)_FON_ADD;
    x_scale = ((unsigned)font_data->x_scale & 0x7f) *
              (unsigned char)char_size;
    y_scale = ((unsigned)font_data->y_scale & 0x7f) *
              (unsigned char)char_size;

    clear_call(&call);
    call.ax = ((unsigned)(unsigned char)direction << 8) |
              (unsigned char)font;
    call.bx = x_scale;
    call.cx = y_scale;
    if (font != 0 && font_data->kind != 3) {
        call.bx = (unsigned char)char_size;
        call.cx = (unsigned char)char_size;
        call.dx = (unsigned char)graph_driver;
    }
    driver_call(0x24, &call);
}

void far _gr_setusercharsize(
    int multiplier_x,
    int divisor_x,
    int multiplier_y,
    int divisor_y)
{
    struct bgi_call call;

    clear_call(&call);
    call.ax = (unsigned)multiplier_x | 0x8000;
    call.bx = (unsigned)divisor_x;
    call.cx = (unsigned)multiplier_y;
    call.dx = (unsigned)divisor_y;
    driver_call(0x24, &call);
}

int far textwidth(char far *text)
{
    struct bgi_call call;

    clear_call(&call);
    call.cx = far_string_length(text);
    call.pointer = text;
    driver_call(0x28, &call);
    return call.bx;
}

int far _gr_textheight(void)
{
    static char height_sample[] = "M";
    struct bgi_call call;

    clear_call(&call);
    call.cx = 1;
    call.pointer = height_sample;
    driver_call(0x28, &call);
    return call.cx;
}

unsigned far getpixel(int x, int y)
{
    struct bgi_call call;

    clear_call(&call);
    call.ax = (unsigned)x;
    call.bx = (unsigned)y;
    driver_call(0x2e, &call);
    return call.dx & 0xff;
}

void far putpixel(int x, int y, int color)
{
    struct bgi_call call;

    clear_call(&call);
    call.ax = (unsigned)x;
    call.bx = (unsigned)y;
    call.dx = (unsigned)(unsigned char)color;
    driver_call(0x30, &call);
}

void far getimage(
    int left,
    int top,
    int right,
    int bottom,
    void far *bitmap)
{
    struct bgi_call call;
    unsigned far *header;
    int swap;

    if (left > right) {
        swap = left;
        left = right;
        right = swap;
    }
    if (top > bottom) {
        swap = top;
        top = bottom;
        bottom = swap;
    }

    header = (unsigned far *)bitmap;
    header[0] = (unsigned)(right - left);
    header[1] = (unsigned)(bottom - top);

    clear_call(&call);
    call.cx = (unsigned)left;
    call.dx = (unsigned)top;
    call.pointer = bitmap;
    driver_call(0x34, &call);
}

void far _gr_putimage(
    int left,
    int top,
    void far *bitmap,
    int operation)
{
    struct bgi_call call;

    clear_call(&call);
    call.cx = (unsigned)left;
    call.dx = (unsigned)top;
    call.ax = (unsigned)(unsigned char)operation;
    call.pointer = bitmap;
    driver_call(0x36, &call);
}
