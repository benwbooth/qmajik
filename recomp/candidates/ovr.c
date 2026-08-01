/*
 * Ordinary-C recovery of the first independently understood BGIOVR helpers.
 *
 * BGIOVR is a position-independent 6,512-byte module with one public symbol,
 * but its private dispatch table and near calls expose smaller semantic units.
 * These functions use named state instead of the original fixed CS-relative
 * offsets.  They are intentionally independent of the private register ABI:
 * the dispatcher that adapts struct bgi_call to these helpers is recovered
 * separately.
 */

enum {
    VIEWPORT_UNCLIPPED = 0x8000,
    DEFAULT_FILL = 0x0c0c,
    USE_DEFAULT_FILL = 0xff,
    CENTERED = 1,
    TOP_JUSTIFIED = 2,
    LARGEST_TEXT_SIZE = 10
};

enum overlay_dispatch_result {
    OVERLAY_UNRECOVERED = -1,
    OVERLAY_COMPLETE = 0,
    OVERLAY_CHAIN = 1
};

struct overlay_point {
    int x;
    int y;
};

struct overlay_call {
    unsigned ax;
    unsigned bx;
    unsigned cx;
    unsigned dx;
    unsigned di;
    unsigned operation;
    void far *buffer;
    void far *block;
};

typedef void (far *overlay_device_call)(struct overlay_call *call);

struct overlay_rectangle {
    int left;
    int top;
    int right;
    int bottom;
};

struct overlay_mode_descriptor {
    unsigned reserved[6];
    void far *polygon_storage;
    unsigned polygon_storage_bytes;
    unsigned reserved_after_storage[4];
    void far *driver_buffer;
};

struct overlay_install_descriptor {
    unsigned reserved;
    unsigned screen_right;
    unsigned screen_bottom;
    unsigned reserved_after_screen[2];
    unsigned horizontal_denominator;
    unsigned vertical_denominator;
};

struct overlay_device_patch {
    unsigned char prefix[16];
    unsigned char far_call_opcode;
    void far *gateway;
};

struct overlay_state {
    int screen_right;
    int screen_bottom;

    int viewport_left;
    int viewport_top;
    struct overlay_rectangle clip;
    unsigned char clipping_off;
    unsigned char clip_state;

    struct overlay_point current_position;
    unsigned draw_and_fill_colour;
    unsigned fill_setting;
    unsigned char line_style;
    unsigned char line_thickness;
    unsigned line_pattern;
    unsigned thick_spread;

    int aspect_x;
    int aspect_y;
    struct overlay_point current;
    struct overlay_point other;

    unsigned char text_direction;
    unsigned text_style;
    unsigned char text_justify_x;
    unsigned char text_justify_y;
    unsigned char justify_x_handled;
    unsigned char justify_y_handled;
    unsigned char stroked_font;
    unsigned char display_kind;
    unsigned char install_mode;
    unsigned horizontal_scale;
    unsigned device_horizontal_scale;
    unsigned character_size;
    unsigned line_height;
    unsigned char text_length;
    unsigned text_size;
    unsigned text_size_table[LARGEST_TEXT_SIZE + 1];

    unsigned char span_start;
    unsigned char span_end;
    unsigned font_character_count;
    unsigned char font_first_character;
    unsigned font_glyph_data_offset;
    unsigned char filled_stroked_glyphs;
    unsigned char loaded_stroked_font_id;
    unsigned scale_x_numerator;
    unsigned scale_x_denominator;
    unsigned scale_y_numerator;
    unsigned scale_y_denominator;
    unsigned saved_scale_x_numerator;
    unsigned saved_scale_x_denominator;
    unsigned saved_scale_y_numerator;
    unsigned saved_scale_y_denominator;
    unsigned scaled_width;
    unsigned scaled_height;
    unsigned text_pixel_width;
    unsigned char stroked_direction;
    unsigned char stroked_justify_x;
    unsigned char stroked_justify_y;
    struct overlay_point stroke_pen;
    void far *font_data;

    unsigned char polygon_mode;
    unsigned polygon_capacity;
    unsigned polygon_count;
    unsigned polygon_contour_count;
    struct overlay_point polygon_last;
    struct overlay_point far *polygon_buffer;
    unsigned polygon_vertical_scale;
    unsigned char polygon_outline_fill;

    void far *recognized_block;
    void far *driver_buffer;
    void far *special_buffer;
    void far *mode_descriptor;
    void far *overlay_gateway;
    overlay_device_call device;
};

void near driver_vector_noop(void)
{
}

void near set_draw_colour(
    struct overlay_state *state,
    unsigned colour)
{
    state->draw_and_fill_colour = colour;
}

void near set_fill_setting(
    struct overlay_state *state,
    unsigned setting)
{
    if ((unsigned char)setting == USE_DEFAULT_FILL)
        state->fill_setting = DEFAULT_FILL;
    else
        state->fill_setting = setting;
}

void near set_line_style(
    struct overlay_state *state,
    unsigned char style,
    unsigned pattern,
    unsigned char thickness)
{
    state->line_style = style;
    state->line_thickness = thickness;
    state->line_pattern = pattern;
}

void near set_clip_rectangle(
    struct overlay_state *state,
    int left,
    int top,
    int right,
    int bottom)
{
    state->clip.left = left;
    state->clip.top = top;
    state->clip.right = right;
    state->clip.bottom = bottom;
}

void near reset_clip_to_screen(struct overlay_state *state)
{
    set_clip_rectangle(
        state,
        0,
        0,
        state->screen_right,
        state->screen_bottom);
}

struct overlay_point near offset_by_viewport(
    const struct overlay_state *state,
    struct overlay_point point)
{
    point.x += state->viewport_left;
    point.y += state->viewport_top;
    return point;
}

void near offset_two_by_viewport(
    const struct overlay_state *state,
    struct overlay_point *first,
    struct overlay_point *second)
{
    *first = offset_by_viewport(state, *first);
    *second = offset_by_viewport(state, *second);
}

void near offset_second_by_viewport(
    const struct overlay_state *state,
    struct overlay_point *second)
{
    *second = offset_by_viewport(state, *second);
}

void near set_current_position(
    struct overlay_state *state,
    struct overlay_point point)
{
    state->current_position = offset_by_viewport(state, point);
}

int near point_is_visible(
    const struct overlay_state *state,
    struct overlay_point point)
{
    if (state->clipping_off)
        return 1;
    if ((unsigned)point.x > (unsigned)state->clip.right ||
        (unsigned)point.y > (unsigned)state->clip.bottom)
        return 0;
    return point.x >= state->clip.left &&
           point.y >= state->clip.top;
}

int near prepare_visible_point(
    const struct overlay_state *state,
    struct overlay_point *point)
{
    *point = offset_by_viewport(state, *point);
    return point_is_visible(state, *point);
}

static unsigned char near line_outcode(
    const struct overlay_state *state,
    struct overlay_point point)
{
    unsigned char code;

    code = 0;
    if (point.x < state->clip.left)
        code = 1;
    if (point.x > state->clip.right)
        code = 2;
    if (point.y < state->clip.top)
        code += 4;
    if (point.y > state->clip.bottom)
        code += 8;
    return code;
}

static void near swap_points(
    struct overlay_point *first,
    struct overlay_point *second)
{
    struct overlay_point swap;

    swap = *first;
    *first = *second;
    *second = swap;
}

static int near signed_word_difference(
    int first,
    int second,
    int *difference)
{
    long wide;

    wide = (long)second - first;
    if (wide < -32768L || wide > 32767L)
        return 0;
    *difference = (int)wide;
    return 1;
}

static int near wrapped_word_difference(
    int first,
    int second)
{
    return (int)((unsigned)second - (unsigned)first);
}

int near clip_line(
    struct overlay_state *state,
    struct overlay_point *first,
    struct overlay_point *second)
{
    unsigned char first_code;
    unsigned char second_code;
    int delta_x;
    int delta_y;
    int swapped;
    long intersection;

    state->clip_state = 1;
    if (state->clipping_off)
        return 1;
    if (point_is_visible(state, *first) &&
        point_is_visible(state, *second))
        return 1;

    state->current = *first;
    state->other = *second;
    first_code = line_outcode(state, state->current);
    second_code = line_outcode(state, state->other);
    if ((first_code | second_code) == 0)
        goto accepted;

    if (!signed_word_difference(
            state->current.x,
            state->other.x,
            &delta_x) ||
        !signed_word_difference(
            state->current.y,
            state->other.y,
            &delta_y))
        goto rejected;

    for (;;) {
        first_code = line_outcode(state, state->current);
        second_code = line_outcode(state, state->other);
        if ((first_code | second_code) == 0)
            break;
        if (first_code & second_code)
            goto rejected;

        swapped = first_code == 0;
        if (swapped)
            swap_points(&state->current, &state->other);
        state->clip_state = 2;

        if (delta_x == 0) {
            if (state->current.y < state->clip.top)
                state->current.y = state->clip.top;
            if (state->current.y > state->clip.bottom)
                state->current.y = state->clip.bottom;
        } else if (delta_y == 0) {
            if (state->current.x < state->clip.left)
                state->current.x = state->clip.left;
            if (state->current.x > state->clip.right)
                state->current.x = state->clip.right;
        } else if (state->current.x < state->clip.left) {
            intersection =
                (long)wrapped_word_difference(
                    state->current.x,
                    state->clip.left) *
                delta_y / delta_x;
            state->current.y += (int)intersection;
            state->current.x = state->clip.left;
        } else if (state->current.x > state->clip.right) {
            intersection =
                (long)wrapped_word_difference(
                    state->current.x,
                    state->clip.right) *
                delta_y / delta_x;
            state->current.y += (int)intersection;
            state->current.x = state->clip.right;
        } else if (state->current.y < state->clip.top) {
            intersection =
                (long)wrapped_word_difference(
                    state->current.y,
                    state->clip.top) *
                delta_x / delta_y;
            state->current.x += (int)intersection;
            state->current.y = state->clip.top;
        } else if (state->current.y > state->clip.bottom) {
            intersection =
                (long)wrapped_word_difference(
                    state->current.y,
                    state->clip.bottom) *
                delta_x / delta_y;
            state->current.x += (int)intersection;
            state->current.y = state->clip.bottom;
        }

        if (swapped)
            swap_points(&state->current, &state->other);
    }

accepted:
    *first = state->current;
    *second = state->other;
    return 1;

rejected:
    first->x = -1;
    first->y = -1;
    second->x = -1;
    second->y = -1;
    state->clip_state = 0;
    return 0;
}

static int near clamp_coordinate(
    int value,
    int lower,
    int upper)
{
    if (value < lower)
        return lower;
    if ((unsigned)value > (unsigned)upper)
        return upper;
    return value;
}

int near clip_rectangle(
    struct overlay_state *state,
    struct overlay_point *first,
    struct overlay_point *second)
{
    struct overlay_point original_first;
    struct overlay_point original_second;
    struct overlay_point trial_first;
    struct overlay_point trial_second;
    int swap;

    if (state->clipping_off)
        return 1;

    original_first = *first;
    original_second = *second;
    trial_first = original_first;
    trial_second = original_second;
    if (!clip_line(state, &trial_first, &trial_second)) {
        swap = trial_first.y;
        trial_first.y = trial_second.y;
        trial_second.y = swap;
        if (!clip_line(state, &trial_first, &trial_second))
            return 0;
    }

    first->x = clamp_coordinate(
        original_first.x,
        state->clip.left,
        state->clip.right);
    second->x = clamp_coordinate(
        original_second.x,
        state->clip.left,
        state->clip.right);
    first->y = clamp_coordinate(
        original_first.y,
        state->clip.top,
        state->clip.bottom);
    second->y = clamp_coordinate(
        original_second.y,
        state->clip.top,
        state->clip.bottom);
    return 1;
}

void near set_viewport(
    struct overlay_state *state,
    unsigned requested_left,
    int top,
    int right,
    int bottom)
{
    int left;
    int swap;

    state->viewport_left = 0;
    state->viewport_top = 0;
    left = (int)(requested_left & ~VIEWPORT_UNCLIPPED);

    if (left >= right) {
        swap = left;
        left = right;
        right = swap;
    }
    if (top >= bottom) {
        swap = top;
        top = bottom;
        bottom = swap;
    }

    if (left < 0 || top < 0 || right < 1 || bottom < 1) {
        reset_clip_to_screen(state);
        return;
    }

    state->viewport_left = left;
    state->viewport_top = top;
    set_clip_rectangle(state, left, top, right, bottom);
    if (requested_left & VIEWPORT_UNCLIPPED)
        reset_clip_to_screen(state);
}

void near set_text_justification(
    struct overlay_state *state,
    unsigned char horizontal,
    unsigned char vertical)
{
    state->text_justify_x = horizontal;
    state->text_justify_y = vertical;
}

void near set_text_metrics(
    struct overlay_state *state,
    unsigned character_size,
    unsigned line_height)
{
    state->character_size = character_size;
    state->line_height = line_height;
}

static int near scaled_distance(
    int value,
    int origin,
    int numerator,
    int denominator)
{
    long distance;

    distance = (long)value - origin;
    return (int)(distance * numerator / denominator);
}

void near advance_scaled_x(
    struct overlay_state *state,
    int value)
{
    state->current.x += scaled_distance(
        value,
        state->current.y,
        state->aspect_x,
        state->aspect_y);
}

void near advance_scaled_y(
    struct overlay_state *state,
    int value)
{
    state->current.y += scaled_distance(
        value,
        state->current.x,
        state->aspect_y,
        state->aspect_x);
}

int near swap_current_point(struct overlay_state *state)
{
    struct overlay_point swap;

    swap = state->current;
    state->current = state->other;
    state->other = swap;
    return state->current.y;
}

void near lookup_text_size(
    const struct overlay_state *state,
    unsigned char *width,
    unsigned char *height)
{
    unsigned size;
    unsigned packed;

    size = state->text_size;
    if (size >= LARGEST_TEXT_SIZE)
        size = LARGEST_TEXT_SIZE;
    packed = state->text_size_table[size];
    *width = (unsigned char)packed;
    *height = (unsigned char)(packed >> 8);
}

void near scale_span_to_pixels(struct overlay_state *state)
{
    unsigned span;
    unsigned long scaled;

    span = (unsigned char)(state->span_end - state->span_start);
    scaled = (unsigned long)span * state->scale_x_numerator;
    state->scaled_width = (unsigned)(scaled / state->scale_x_denominator);
    scaled = (unsigned long)span * state->scale_y_numerator;
    state->scaled_height = (unsigned)(scaled / state->scale_y_denominator);
}

int near decode_stroke_coordinate(unsigned char encoded)
{
    encoded &= 0x7f;
    if (encoded & 0x40)
        return (int)(0xff80 | encoded);
    return encoded;
}

int near scale_stroke_x(
    const struct overlay_state *state,
    int value)
{
    long scaled;

    scaled = value;
    if (state->scale_x_numerator != 1)
        scaled *= (int)state->scale_x_numerator;
    if (state->scale_x_denominator != 1)
        scaled /= (int)state->scale_x_denominator;
    return (int)scaled;
}

int near scale_stroke_y(
    const struct overlay_state *state,
    int value)
{
    long scaled;

    scaled = value;
    if (state->scale_y_numerator != 1)
        scaled *= (int)state->scale_y_numerator;
    if (state->scale_y_denominator != 1)
        scaled /= (int)state->scale_y_denominator;
    return (int)scaled;
}

struct overlay_point near read_scaled_stroke_point(
    const struct overlay_state *state,
    unsigned encoded)
{
    struct overlay_point point;

    point.x = scale_stroke_x(
        state,
        decode_stroke_coordinate((unsigned char)(encoded >> 8)));
    point.y = scale_stroke_y(
        state,
        decode_stroke_coordinate((unsigned char)encoded));
    return point;
}

unsigned char near stroke_command_type(unsigned encoded)
{
    unsigned char type;

    type = 0;
    if ((unsigned char)(encoded >> 8) & 0x80)
        type += 2;
    if ((unsigned char)encoded & 0x80)
        ++type;
    return type;
}

void near align_stroked_text_x(struct overlay_state *state)
{
    unsigned extent;

    extent = state->text_pixel_width;
    if (state->stroked_direction) {
        extent = state->scaled_height;
        state->current_position.x += extent;
    }
    if (state->stroked_justify_x == 0)
        return;
    if (state->stroked_justify_x == CENTERED)
        extent = (extent >> 1) - 1;
    if (state->clipping_off)
        state->current_position.y += extent;
    else
        state->current_position.x -= extent;
}

void near align_stroked_text_y(struct overlay_state *state)
{
    unsigned extent;

    extent = state->text_pixel_width;
    if (!state->stroked_direction)
        extent = state->scaled_height;
    if (state->stroked_justify_y == 0)
        return;
    if (state->stroked_justify_y == CENTERED)
        extent >>= 1;
    if (state->clipping_off)
        state->current_position.x += extent;
    else
        state->current_position.y += extent;
}

void near advance_stroked_character(
    struct overlay_state *state,
    int x,
    int y)
{
    state->current_position.y -= y;
    state->current_position.x += x;
}

void near remember_marked_block(
    struct overlay_state *state,
    void far *block)
{
    if (*(unsigned char far *)block == '+')
        state->recognized_block = block;
}

unsigned near justify_text_x(
    const struct overlay_state *state,
    int *x)
{
    unsigned width;
    unsigned shift;

    width = state->line_height;
    if (state->text_direction != 1) {
        if (state->text_justify_x == 0)
            return width;
        width = (unsigned)state->text_length * state->character_size;
    }

    if (state->text_justify_x == CENTERED)
        shift = (width >> 1) - 1;
    else
        shift = width;
    *x -= shift;
    return shift;
}

unsigned near justify_text_y(
    const struct overlay_state *state,
    int *y)
{
    unsigned height;
    unsigned shift;

    height = state->line_height;
    if (state->text_direction == 1)
        height = (unsigned)state->text_length * state->character_size;
    if (state->text_justify_y == TOP_JUSTIFIED)
        return height;

    if (state->text_justify_y == CENTERED)
        shift = height >> 1;
    else
        shift = height;
    *y -= shift;
    return shift;
}

void near move_to_text_origin(
    struct overlay_state *state,
    struct overlay_call *call)
{
    int x;
    int y;

    x = state->current_position.x;
    y = state->current_position.y;
    if (!state->justify_x_handled)
        justify_text_x(state, &x);
    if (!state->justify_y_handled)
        justify_text_y(state, &y);

    state->current_position.x = x;
    state->current_position.y = y;
    call->ax = x;
    call->bx = y;
    call->operation = 8;
    (*state->device)(call);
}

static int near render_stroked_text(
    struct overlay_state *state,
    struct overlay_call *call);

/*
 * Every normal outline-font route of the private text sender is ordinary C.
 * Filled stroked glyphs use the same bounded polygon buffer as command 14.
 */
static int near draw_text_recovered(
    struct overlay_state *state,
    struct overlay_call *call)
{
    unsigned length;
    unsigned saved_bx;
    void far *text;

    length = (unsigned char)call->cx;
    if (length == 0) {
        call->cx = 0;
        return 1;
    }
    state->text_length = (unsigned char)length;
    text = call->buffer;
    saved_bx = call->bx;
    move_to_text_origin(state, call);
    call->buffer = text;
    call->bx = saved_bx;

    if (!state->justify_x_handled &&
        state->current_position.x < 0)
        return 1;

    call->cx = state->text_length;
    call->ax =
        ((unsigned)state->text_justify_y << 8) |
        state->text_justify_x;
    if (state->display_kind == 0 && state->stroked_font)
        return render_stroked_text(state, call);
    call->operation = 38;
    (*state->device)(call);
    return 1;
}

void near measure_stroked_text(
    struct overlay_state *state,
    struct overlay_call *call)
{
    unsigned char far *text;
    unsigned char far *widths;
    unsigned char code;
    unsigned total;
    unsigned count;
    unsigned long scaled;

    scale_span_to_pixels(state);
    text = call->buffer;
    widths = (unsigned char far *)state->font_data +
             16 + 2 * state->font_character_count;
    total = 0;
    count = call->cx;
    while (count-- != 0) {
        code = *text++ - state->font_first_character;
        if (code < (unsigned char)state->font_character_count)
            total += widths[code];
    }

    scaled = (unsigned long)total * state->scale_x_numerator;
    call->ax = (unsigned)(scaled / state->scale_x_denominator);
    call->dx = (unsigned)(scaled % state->scale_x_denominator);
    state->text_pixel_width = call->ax;
    call->bx = state->text_pixel_width;
    call->cx = state->scaled_height;
}

static int near draw_thin_line(
    struct overlay_state *state,
    struct overlay_call *call)
{
    struct overlay_point first;
    struct overlay_point second;

    first.x = call->ax;
    first.y = call->bx;
    second.x = call->cx;
    second.y = call->dx;
    if (!clip_line(state, &first, &second)) {
        call->ax = first.x;
        call->bx = first.y;
        call->cx = second.x;
        call->dx = second.y;
        return 0;
    }

    call->ax = first.x;
    call->bx = first.y;
    call->cx = second.x;
    call->dx = second.y;
    call->operation = 12;
    (*state->device)(call);
    return 1;
}

void near draw_stroked_segment(
    struct overlay_state *state,
    struct overlay_call *call)
{
    unsigned swap;
    unsigned transform;

    transform = state->clipping_off & 1;
    if (transform == state->stroked_direction) {
        if (transform) {
            call->ax = 0 - call->ax;
            call->cx = 0 - call->cx;
        } else {
            call->bx = 0 - call->bx;
            call->dx = 0 - call->dx;
        }
    } else {
        swap = call->ax;
        call->ax = call->bx;
        call->bx = swap;
        swap = call->cx;
        call->cx = call->dx;
        call->dx = swap;
        call->ax = 0 - call->ax;
        call->bx = 0 - call->bx;
        call->cx = 0 - call->cx;
        call->dx = 0 - call->dx;
    }

    call->ax += state->current_position.x;
    call->bx += state->current_position.y;
    call->cx += state->current_position.x;
    call->dx += state->current_position.y;
    draw_thin_line(state, call);
}

static void near begin_stroked_polygon(struct overlay_state *state)
{
    state->polygon_mode = 1;
    state->polygon_count = 0;
    state->polygon_contour_count = 0;
}

static int near store_stroked_polygon_point(
    struct overlay_state *state,
    struct overlay_point point)
{
    ++state->polygon_contour_count;
    if (state->polygon_count >= state->polygon_capacity) {
        *(int far *)state->driver_buffer = -6;
        return 0;
    }
    state->polygon_buffer[state->polygon_count++] = point;
    return 1;
}

static void near add_stroked_polygon_point(
    struct overlay_state *state,
    struct overlay_point point)
{
    struct overlay_point marker;

    if (!state->polygon_mode)
        return;
    if (state->polygon_contour_count == 0) {
        state->polygon_last = point;
    } else if (point.x == state->polygon_last.x &&
               point.y == state->polygon_last.y) {
        if (state->polygon_contour_count == 1)
            return;
        if (!store_stroked_polygon_point(state, point))
            return;
        marker.x = 0x8001;
        marker.y = 0x8001;
        store_stroked_polygon_point(state, marker);
        state->polygon_contour_count = 0;
        return;
    }
    store_stroked_polygon_point(state, point);
}

static void near finish_stroked_polygon(
    struct overlay_state *state,
    struct overlay_call *call)
{
    struct overlay_point marker;

    marker.x = 0x8000;
    marker.y = 0x8000;
    add_stroked_polygon_point(state, marker);
    if (state->polygon_count < state->polygon_capacity &&
        state->polygon_count >= 4) {
        call->ax = state->polygon_count;
        call->cx = state->polygon_capacity;
        call->buffer = state->polygon_buffer;
        call->operation = 14;
        state->polygon_mode = 0;
        (*state->device)(call);
    }
    state->polygon_mode = 0;
}

static void near finish_stroked_glyph(struct overlay_state *state)
{
    int x;
    int y;
    unsigned transform;

    x = state->stroke_pen.x;
    y = state->stroke_pen.y;
    transform = state->clipping_off & 1;
    if (transform == state->stroked_direction) {
        if (transform)
            x = -x;
    } else {
        int swap;

        swap = x;
        x = y;
        y = swap;
    }
    advance_stroked_character(state, x, y);
}

int near draw_stroked_glyph(
    struct overlay_state *state,
    struct overlay_call *call,
    unsigned char character)
{
    unsigned char far *font;
    unsigned char far *program;
    unsigned far *offsets;
    unsigned encoded;
    unsigned index;
    unsigned char type;
    struct overlay_point next;

    state->stroke_pen.x = 0;
    state->stroke_pen.y = 0;
    index = (unsigned char)(character - state->font_first_character);
    if (index >= (unsigned char)state->font_character_count)
        return 1;
    font = state->font_data;
    offsets = (unsigned far *)(font + 16);
    program = font + state->font_glyph_data_offset + offsets[index];
    if (state->filled_stroked_glyphs)
        begin_stroked_polygon(state);
    for (;;) {
        encoded = ((unsigned)program[0] << 8) | program[1];
        program += 2;
        type = stroke_command_type(encoded);
        if (type == 0) {
            if (state->filled_stroked_glyphs) {
                --state->polygon_count;
                finish_stroked_polygon(state, call);
            }
            finish_stroked_glyph(state);
            return 1;
        }

        if (state->filled_stroked_glyphs && type == 1) {
            finish_stroked_polygon(state, call);
            begin_stroked_polygon(state);
            continue;
        }
        if (!state->filled_stroked_glyphs && type == 1)
            continue;
        next = read_scaled_stroke_point(state, encoded);
        if (state->filled_stroked_glyphs) {
            int swap;

            state->stroke_pen = next;
            next.y = -next.y;
            if (state->clipping_off) {
                next.x = -next.x;
                swap = next.x;
                next.x = next.y;
                next.y = swap;
            }
            next.x += state->current_position.x;
            next.y += state->current_position.y;
            add_stroked_polygon_point(state, next);
            continue;
        }
        if (type == 2) {
            state->stroke_pen = next;
            continue;
        }

        call->ax = next.x;
        call->bx = next.y;
        call->cx = state->stroke_pen.x;
        call->dx = state->stroke_pen.y;
        state->stroke_pen = next;
        draw_stroked_segment(state, call);
    }
}

static void near select_solid_thin_line(
    struct overlay_state *state,
    struct overlay_call *call)
{
    state->line_style = 0;
    state->line_thickness = 1;
    call->bx = state->line_pattern;
    call->cx = 1;
    call->operation = 34;
    (*state->device)(call);
}

static int near render_stroked_text(
    struct overlay_state *state,
    struct overlay_call *call)
{
    unsigned char far *text;
    unsigned count;
    unsigned char saved_style;
    unsigned char saved_thickness;

    if (state->loaded_stroked_font_id == 0xff ||
        call->cx == 0)
        return 1;
    saved_style = state->line_style;
    saved_thickness = state->line_thickness;
    state->stroked_justify_x = (unsigned char)call->ax;
    state->stroked_justify_y = (unsigned char)(call->ax >> 8);
    text = call->buffer;
    count = call->cx;

    measure_stroked_text(state, call);
    align_stroked_text_x(state);
    align_stroked_text_y(state);
    call->ax &= 0xff00;
    select_solid_thin_line(state, call);
    if (state->filled_stroked_glyphs) {
        call->ax =
            (state->draw_and_fill_colour << 8) |
            (state->draw_and_fill_colour >> 8);
        state->draw_and_fill_colour = call->ax;
        call->operation = 30;
        (*state->device)(call);
    }

    while (count-- != 0 && *text != 0) {
        draw_stroked_glyph(state, call, *text++);
    }

    call->ax =
        ((unsigned)saved_thickness << 8) |
        saved_style;
    select_solid_thin_line(state, call);
    state->line_style = saved_style;
    state->line_thickness = saved_thickness;
    return 1;
}

static void near draw_line_preserving_registers(
    struct overlay_state *state,
    struct overlay_call *call)
{
    unsigned ax;
    unsigned bx;
    unsigned cx;
    unsigned dx;
    unsigned di;

    ax = call->ax;
    bx = call->bx;
    cx = call->cx;
    dx = call->dx;
    di = call->di;
    draw_thin_line(state, call);
    call->ax = ax;
    call->bx = bx;
    call->cx = cx;
    call->dx = dx;
    call->di = di;
}

static unsigned near absolute_word_difference(
    unsigned first,
    unsigned second)
{
    unsigned difference;

    difference = first - second;
    if ((int)difference < 0)
        difference = 0 - difference;
    return difference;
}

void near draw_clipped_line(
    struct overlay_state *state,
    struct overlay_call *call)
{
    unsigned across;
    unsigned down;
    unsigned spread;

    if (state->line_thickness < 3) {
        draw_thin_line(state, call);
        return;
    }

    draw_line_preserving_registers(state, call);
    across = absolute_word_difference(call->ax, call->cx);
    down = absolute_word_difference(call->bx, call->dx);
    call->operation = down;
    spread = state->thick_spread;
    call->di = spread;

    if (across >= down) {
        call->bx -= spread;
        call->dx -= spread;
        draw_line_preserving_registers(state, call);
        spread += spread;
        call->di = spread;
        call->bx += spread;
        call->dx += spread;
    } else {
        call->ax -= spread;
        call->cx -= spread;
        draw_line_preserving_registers(state, call);
        spread += spread;
        call->di = spread;
        call->ax += spread;
        call->cx += spread;
    }
    draw_line_preserving_registers(state, call);
}

static void near polygon_error(struct overlay_state *state)
{
    *(int far *)state->driver_buffer = -6;
}

static void near deliver_polygon(
    struct overlay_state *state,
    struct overlay_call *call)
{
    if (state->polygon_count >= state->polygon_capacity ||
        state->polygon_count < 4) {
        state->polygon_mode = 0;
        return;
    }
    call->ax = state->polygon_count;
    call->cx = state->polygon_capacity;
    call->buffer = state->polygon_buffer;
    call->operation = 14;
    state->polygon_mode = 0;
    (*state->device)(call);
}

static void near move_polygon_pen(
    struct overlay_state *state,
    struct overlay_call *call,
    struct overlay_point point)
{
    state->current_position = point;
    call->ax = point.x;
    call->bx = point.y;
    call->operation = 8;
    (*state->device)(call);
}

static void near trace_polygon_outline(
    struct overlay_state *state,
    struct overlay_call *call)
{
    struct overlay_point saved;
    struct overlay_point point;
    struct overlay_point far *points;
    unsigned index;

    state->polygon_mode = 0;
    if (state->polygon_count >= state->polygon_capacity) {
        polygon_error(state);
        return;
    }
    if (state->polygon_count < 2)
        return;

    saved = state->current_position;
    points = state->polygon_buffer;
    index = 0;
    move_polygon_pen(state, call, points[index++]);
    while (index < state->polygon_count) {
        point = points[index++];
        if ((unsigned char)(point.y >> 8) == 0x80) {
            if ((unsigned char)point.y == 0)
                break;
            if (index < state->polygon_count)
                move_polygon_pen(state, call, points[index++]);
            continue;
        }

        call->ax = state->current_position.x;
        call->bx = state->current_position.y;
        call->cx = point.x;
        call->dx = point.y;
        state->current_position = point;
        draw_clipped_line(state, call);
    }
    state->current_position = saved;
}

static void near finish_polygon_outline(
    struct overlay_state *state,
    struct overlay_call *call)
{
    struct overlay_point marker;

    marker.x = 0x8000;
    marker.y = 0x8000;
    add_stroked_polygon_point(state, marker);
    trace_polygon_outline(state, call);
}

static void near finish_polygon_fill(
    struct overlay_state *state,
    struct overlay_call *call,
    int with_outline)
{
    struct overlay_point marker;

    marker.x = 0x8000;
    marker.y = 0x8000;
    add_stroked_polygon_point(state, marker);
    if (with_outline)
        trace_polygon_outline(state, call);
    deliver_polygon(state, call);
}

static void near ingest_polygon_points(
    struct overlay_state *state,
    struct overlay_call *call,
    int fill)
{
    struct overlay_point far *input;
    struct overlay_point first;
    struct overlay_point point;
    unsigned count;

    count = call->cx;
    if (count == 0)
        return;
    input = call->buffer;
    begin_stroked_polygon(state);
    first = offset_by_viewport(state, *input);
    while (count-- != 0) {
        point = offset_by_viewport(state, *input++);
        add_stroked_polygon_point(state, point);
    }

    if (!fill) {
        finish_polygon_outline(state, call);
        return;
    }

    state->polygon_contour_count = 0;
    add_stroked_polygon_point(state, first);
    if ((unsigned char)state->draw_and_fill_colour != 0) {
        if (state->polygon_vertical_scale >= 180)
            state->polygon_outline_fill = 0xff;
        finish_polygon_fill(
            state,
            call,
            state->polygon_outline_fill != 0);
    } else {
        finish_polygon_fill(state, call, 0);
    }
}

static void near dispatch_polygon_subcommand(
    struct overlay_state *state,
    struct overlay_call *call)
{
    unsigned command;

    command = (unsigned char)call->ax;
    if (command >= 8)
        command = 5;
    switch (command) {
    case 0:
        begin_stroked_polygon(state);
        break;
    case 1:
        finish_polygon_outline(state, call);
        break;
    case 2:
        if (state->polygon_vertical_scale >= 180)
            state->polygon_outline_fill = 0xff;
        finish_polygon_fill(
            state,
            call,
            state->polygon_outline_fill != 0);
        break;
    case 3:
        finish_polygon_fill(state, call, 0);
        break;
    case 4:
        state->polygon_mode = 2;
        break;
    case 5:
        state->polygon_mode = 0;
        break;
    case 6:
        ingest_polygon_points(state, call, 0);
        break;
    case 7:
        ingest_polygon_points(state, call, 1);
        break;
    }
}

static void near initialize_overlay_mode(
    struct overlay_state *state,
    struct overlay_call *call)
{
    struct overlay_mode_descriptor far *mode;

    mode = call->buffer;
    state->polygon_buffer =
        (struct overlay_point far *)
        ((char far *)mode->polygon_storage + 2);
    state->polygon_capacity = mode->polygon_storage_bytes / 6;
    state->driver_buffer = mode->driver_buffer;
    (*state->device)(call);
    state->stroked_font = 0;
}

static void near install_overlay(
    struct overlay_state *state,
    struct overlay_call *call)
{
    struct overlay_install_descriptor far *mode;
    struct overlay_device_patch far *patch;
    unsigned long scaled;

    state->clipping_off = 0;
    state->display_kind = 0;
    state->install_mode = 0;
    state->device = (overlay_device_call)call->buffer;

    call->ax = 0;
    call->operation = 0;
    (*state->device)(call);
    state->mode_descriptor = call->buffer;

    patch = (struct overlay_device_patch far *)state->device;
    patch->far_call_opcode = 0x9a;
    patch->gateway = state->overlay_gateway;

    mode = state->mode_descriptor;
    state->screen_right = mode->screen_right;
    state->screen_bottom = mode->screen_bottom;
    scaled = (unsigned long)state->screen_right * 1000UL;
    state->horizontal_scale =
        (unsigned)(scaled / mode->horizontal_denominator) + 1;
    scaled = (unsigned long)state->screen_bottom * 1000UL;
    state->polygon_vertical_scale =
        (unsigned)(scaled / mode->vertical_denominator) + 1;
}

static int near load_stroked_font_header(struct overlay_state *state)
{
    unsigned char far *font;

    if (state->recognized_block == 0) {
        state->loaded_stroked_font_id = 0xff;
        return 0;
    }

    font = state->recognized_block;
    state->font_data = font;
    state->font_character_count = *(unsigned far *)(font + 1);
    state->font_first_character = font[4];
    state->font_glyph_data_offset = *(unsigned far *)(font + 5);
    state->span_end = font[8];
    state->span_start = font[10];
    state->filled_stroked_glyphs = 0;
    return font[0] == '+';
}

static void near apply_saved_stroke_scale(struct overlay_state *state)
{
    state->scale_x_numerator = state->saved_scale_x_numerator;
    state->scale_y_numerator = state->saved_scale_y_numerator;
    state->scale_x_denominator = state->saved_scale_x_denominator;
    if (state->scale_x_denominator == 0)
        state->scale_x_denominator = 1;
    state->scale_y_denominator = state->saved_scale_y_denominator;
    if (state->scale_y_denominator == 0)
        state->scale_y_denominator = 1;
    scale_span_to_pixels(state);
}

static int near apply_stroked_text_style(
    struct overlay_state *state,
    struct overlay_call *call,
    unsigned style,
    unsigned width,
    unsigned height)
{
    unsigned scale_value;
    unsigned long adjusted;

    if (state->display_kind == 3)
        return 0;
    state->stroked_direction = (unsigned char)(style >> 8);
    scale_value = style;
    if ((unsigned char)style != state->loaded_stroked_font_id) {
        state->loaded_stroked_font_id = (unsigned char)style;
        if (!load_stroked_font_header(state)) {
            state->loaded_stroked_font_id = 0xff;
            return 0;
        }
        scale_value = call->dx;
    }

    if (width == 0) {
        apply_saved_stroke_scale(state);
    } else {
        state->scale_x_numerator = width;
        state->scale_y_numerator = width;
        state->scale_x_denominator = height;
        state->scale_y_denominator = height;
        if (!state->stroked_direction &&
            state->device_horizontal_scale < 10000) {
            adjusted = (unsigned long)scale_value * 10000UL;
            width =
                (unsigned)(adjusted / state->device_horizontal_scale);
            if (width == 0)
                width = 1;
            state->scale_x_numerator = width;
        }
        scale_span_to_pixels(state);
    }
    call->bx = state->scaled_width;
    call->cx = state->scaled_height;
    return 1;
}

static void near set_local_text_style(
    struct overlay_state *state,
    struct overlay_call *call)
{
    unsigned style;
    unsigned width;
    unsigned height;
    unsigned block_segment;
    unsigned char table_width;
    unsigned char table_height;

    style = call->ax;
    width = call->bx;
    height = call->cx;
    block_segment = call->dx;

    if (style & 0x8000) {
        if (state->install_mode) {
            set_text_metrics(state, width, height);
            return;
        }

        call->operation = 36;
        (*state->device)(call);
        set_text_metrics(state, call->bx, call->cx);
        call->ax = style & 0x7fff;
        call->bx = width;
        call->cx = height;
        call->dx = block_segment;
        state->saved_scale_x_numerator = call->ax;
        state->saved_scale_x_denominator = width;
        state->saved_scale_y_numerator = height;
        state->saved_scale_y_denominator = block_segment;
        state->text_size = 0;
        apply_saved_stroke_scale(state);
        call->bx = state->scaled_width;
        call->cx = state->scaled_height;
        return;
    }

    state->text_style = style;
    state->text_direction = (unsigned char)(style >> 8);
    set_text_metrics(state, width, height);
    state->text_size = 8;
    state->stroked_font = 0;
    state->justify_x_handled = 0;
    state->justify_y_handled = 0;
    state->recognized_block = 0;

    if (state->display_kind == 3) {
        state->justify_x_handled = 0xff;
        state->justify_y_handled = 0xff;
    } else if ((unsigned char)style != 0 && call->block != 0) {
        remember_marked_block(state, call->block);
        if (state->recognized_block != 0) {
            state->stroked_font = 0xff;
            state->text_size = width;
            state->justify_x_handled = 0xff;
            state->justify_y_handled = 0xff;
        }
    }

    width = state->character_size;
    height = state->line_height;
    if (state->stroked_font) {
        lookup_text_size(state, &table_width, &table_height);
        width = table_width;
        height = table_height;
    }

    call->ax = style;
    call->bx = width;
    call->cx = height;
    call->dx =
        ((unsigned)state->text_justify_y << 8) |
        state->text_justify_x;
    if (state->stroked_font) {
        apply_stroked_text_style(
            state,
            call,
            style,
            width,
            height);
    } else {
        if (width == 0) {
            width = 8;
            height = 8;
            call->bx = width;
            call->cx = height;
        }
        call->dx = 0;
        if (!state->install_mode) {
            call->operation = 36;
            (*state->device)(call);
            width = call->bx;
            height = call->cx;
        }
    }
    set_text_metrics(state, width, height);
}

static void near apply_viewport_command(
    struct overlay_state *state,
    struct overlay_call *call)
{
    unsigned requested_left;
    unsigned left;
    unsigned right;
    unsigned top;
    unsigned bottom;
    unsigned swap;

    requested_left = call->ax;
    state->viewport_left = 0;
    state->viewport_top = 0;
    left = requested_left & ~VIEWPORT_UNCLIPPED;
    right = call->cx;
    top = call->bx;
    bottom = call->dx;

    if (left >= right) {
        swap = left;
        left = right;
        right = swap;
    }
    if (top >= bottom) {
        swap = top;
        top = bottom;
        bottom = swap;
    }

    if ((int)left < 0 ||
        (int)top < 0 ||
        (int)right < 1 ||
        (int)bottom < 1) {
        reset_clip_to_screen(state);
        call->ax = 0;
        call->bx = 0;
        call->cx = state->screen_right;
        call->dx = state->screen_bottom;
        return;
    }

    state->viewport_left = left;
    state->viewport_top = top;
    set_clip_rectangle(state, left, top, right, bottom);
    call->ax = requested_left;
    call->bx = top;
    call->cx = right;
    call->dx = bottom;

    if (requested_left & VIEWPORT_UNCLIPPED) {
        reset_clip_to_screen(state);
        call->ax = 0;
        call->bx = 0;
        call->cx = state->screen_right;
        call->dx = state->screen_bottom;
    }
}

/*
 * Pure-C model of the BGIOVR dispatcher.
 *
 * CHAIN means the original handler returns to the dispatcher, which then
 * forwards the call to the device driver. COMPLETE means the handler consumes
 * the operation and leaves the dispatch frame itself. UNRECOVERED remains a
 * defensive result for an out-of-range command or an impossible renderer
 * failure, not a table entry that is still missing.
 */
int near dispatch_recovered_overlay_command(
    struct overlay_state *state,
    struct overlay_call *call)
{
    struct overlay_point point;

    switch (call->operation) {
    case 0:
        /*
         * A non-zero AL is the installed-driver query path: the private
         * handler returns immediately and the dispatcher chains unchanged.
         * AL=0 performs installation and consumes the command.
         */
        if ((unsigned char)call->ax != 0)
            return OVERLAY_CHAIN;
        install_overlay(state, call);
        return OVERLAY_COMPLETE;

    case 4:
    case 6:
    case 22:
    case 24:
    case 26:
    case 28:
    case 50:
    case 58:
    case 60:
    case 64:
    case 66:
    case 68:
    case 70:
    case 72:
    case 74:
    case 76:
    case 78:
    case 80:
    case 82:
    case 84:
    case 86:
    case 88:
    case 90:
        return OVERLAY_CHAIN;

    case 62:
        return OVERLAY_COMPLETE;

    case 8:
        point.x = call->ax;
        point.y = call->bx;
        point = offset_by_viewport(state, point);
        state->current_position = point;
        call->ax = point.x;
        call->bx = point.y;
        return OVERLAY_CHAIN;

    case 10: {
        struct overlay_point previous;

        previous = state->current_position;
        point.x = call->ax;
        point.y = call->bx;
        point = offset_by_viewport(state, point);
        state->current_position = point;
        call->ax = point.x;
        call->bx = point.y;
        call->cx = previous.x;
        call->dx = previous.y;
        draw_clipped_line(state, call);
        call->ax = point.x;
        call->bx = point.y;
        call->operation = 8;
        (*state->device)(call);
        return OVERLAY_COMPLETE;
    }

    case 12: {
        struct overlay_point opposite;

        point.x = call->ax;
        point.y = call->bx;
        opposite.x = call->cx;
        opposite.y = call->dx;
        offset_two_by_viewport(state, &point, &opposite);
        call->ax = point.x;
        call->bx = point.y;
        call->cx = opposite.x;
        call->dx = opposite.y;
        draw_clipped_line(state, call);
        return OVERLAY_COMPLETE;
    }

    case 14:
        dispatch_polygon_subcommand(state, call);
        return OVERLAY_COMPLETE;

    case 2:
        initialize_overlay_mode(state, call);
        return OVERLAY_COMPLETE;

    case 16:
    case 46:
        point.x = call->ax;
        point.y = call->bx;
        point = offset_by_viewport(state, point);
        call->ax = point.x;
        call->bx = point.y;
        return OVERLAY_CHAIN;

    case 18: {
        struct overlay_point opposite;

        point.x = call->ax;
        point.y = call->bx;
        opposite.x = call->cx;
        opposite.y = call->dx;
        offset_two_by_viewport(state, &point, &opposite);
        if (!clip_rectangle(state, &point, &opposite))
            return OVERLAY_COMPLETE;
        call->ax = point.x;
        call->bx = point.y;
        call->cx = opposite.x;
        call->dx = opposite.y;
        return OVERLAY_CHAIN;
    }

    case 20:
        if (call->ax == 0xffff) {
            call->buffer = state->special_buffer;
        } else {
            point = state->current_position;
            (*state->device)(call);
            state->current_position = point;
        }
        return OVERLAY_COMPLETE;

    case 30:
        set_draw_colour(state, call->ax);
        return OVERLAY_CHAIN;

    case 32:
        set_fill_setting(state, call->ax);
        return OVERLAY_CHAIN;

    case 34:
        set_line_style(
            state,
            (unsigned char)call->ax,
            call->bx,
            (unsigned char)call->cx);
        return OVERLAY_CHAIN;

    case 36:
        if (!state->install_mode)
            set_local_text_style(state, call);
        else
            (*state->device)(call);
        return OVERLAY_COMPLETE;

    case 38:
        if (!draw_text_recovered(state, call))
            return OVERLAY_UNRECOVERED;
        return OVERLAY_COMPLETE;

    case 40:
        if (state->stroked_font) {
            measure_stroked_text(state, call);
            return OVERLAY_COMPLETE;
        }
        if (state->install_mode) {
            unsigned long width;

            width = (unsigned long)call->cx * state->character_size;
            call->ax = (unsigned)width;
            call->dx = (unsigned)(width >> 16);
            call->bx = call->ax;
            call->cx = state->line_height;
            return OVERLAY_COMPLETE;
        }
        return OVERLAY_CHAIN;

    case 42:
        set_text_justification(
            state,
            (unsigned char)(call->ax >> 8),
            (unsigned char)call->ax);
        return OVERLAY_COMPLETE;

    case 44:
        point.x = call->ax;
        point.y = call->bx;
        point = offset_by_viewport(state, point);
        call->ax = point.x;
        call->bx = point.y;
        if (!point_is_visible(state, point))
            return OVERLAY_COMPLETE;
        (*state->device)(call);
        if ((unsigned char)call->ax == 0xff)
            *(int far *)state->driver_buffer = -7;
        return OVERLAY_COMPLETE;

    case 48:
        point.x = call->ax;
        point.y = call->bx;
        if (!prepare_visible_point(state, &point)) {
            call->ax = point.x;
            call->bx = point.y;
            return OVERLAY_COMPLETE;
        }
        call->ax = point.x;
        call->bx = point.y;
        return OVERLAY_CHAIN;

    case 52:
    case 54:
        point.x = call->cx;
        point.y = call->dx;
        point = offset_by_viewport(state, point);
        call->cx = point.x;
        call->dx = point.y;
        return OVERLAY_CHAIN;

    case 56:
        apply_viewport_command(state, call);
        return OVERLAY_CHAIN;
    }

    return OVERLAY_UNRECOVERED;
}
