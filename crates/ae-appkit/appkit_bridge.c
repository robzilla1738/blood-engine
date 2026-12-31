// C shim for the exact monomorphic arm64 Objective-C / AppKit /
// CoreFoundation / CoreGraphics FFI surface of `ae-appkit`.
//
// Every `objc_msgSend` cast below is monomorphic and non-variadic. The Blood
// package reaches this bridge only through the safe `AppKitFfi` extern
// service; no raw pointers or unsafe operations exist in Blood.

#include <stddef.h>
#include <stdint.h>

#if defined(__APPLE__)

#include <CoreFoundation/CoreFoundation.h>
#include <CoreGraphics/CoreGraphics.h>
#include <mach/mach.h>
#include <objc/message.h>
#include <objc/runtime.h>

// Stable exported AppKit / Foundation globals. Declaring them as object-
// pointer variables mirrors the Rust `extern "C" { static NSApp: Id; }`
// declarations and anchors the framework load.
extern void *NSApp;
extern void *NSDefaultRunLoopMode;

typedef struct {
    double x;
    double y;
} ae_point;

typedef struct {
    double width;
    double height;
} ae_size;

typedef struct {
    ae_point origin;
    ae_size size;
} ae_rect;

static inline id ae_obj(uint64_t raw) {
    return (id)(uintptr_t)raw;
}

static inline SEL ae_sel(uint64_t raw) {
    return (SEL)(uintptr_t)raw;
}

static inline uint64_t ae_u64(id obj) {
    return (uint64_t)(uintptr_t)obj;
}

static inline uint64_t ae_u64_ptr(const void *ptr) {
    return (uint64_t)(uintptr_t)ptr;
}

uint64_t ae_appkit_class(const char *name) {
    return ae_u64_ptr(objc_getClass(name));
}

uint64_t ae_appkit_selector(const char *name) {
    return (uint64_t)(uintptr_t)sel_registerName(name);
}

uint64_t ae_appkit_ns_app_global(void) {
    return ae_u64_ptr(NSApp);
}

uint64_t ae_appkit_ns_default_run_loop_mode(void) {
    return ae_u64_ptr(NSDefaultRunLoopMode);
}

uint64_t ae_appkit_send_id0(uint64_t receiver, uint64_t selector) {
    return ae_u64(((id (*)(id, SEL))objc_msgSend)(ae_obj(receiver), ae_sel(selector)));
}

uint64_t ae_appkit_send_id2_bytes(
    uint64_t receiver,
    uint64_t selector,
    const uint8_t *bytes,
    size_t length,
    uint64_t encoding
) {
    return ae_u64(
        ((id (*)(id, SEL, const void *, unsigned long, unsigned long))objc_msgSend)(
            ae_obj(receiver),
            ae_sel(selector),
            (const void *)bytes,
            (unsigned long)length,
            (unsigned long)encoding
        )
    );
}

uint64_t ae_appkit_send_id_init_window(
    uint64_t receiver,
    uint64_t selector,
    double x,
    double y,
    double width,
    double height,
    uint64_t style_mask,
    int64_t backing,
    uint8_t defer
) {
    ae_rect rect;
    rect.origin.x = x;
    rect.origin.y = y;
    rect.size.width = width;
    rect.size.height = height;
    return ae_u64(
        ((id (*)(id, SEL, ae_rect, unsigned long, long, uint8_t))objc_msgSend)(
            ae_obj(receiver),
            ae_sel(selector),
            rect,
            (unsigned long)style_mask,
            (long)backing,
            defer
        )
    );
}

uint64_t ae_appkit_send_id1_f64(uint64_t receiver, uint64_t selector, double arg) {
    return ae_u64(
        ((id (*)(id, SEL, double))objc_msgSend)(ae_obj(receiver), ae_sel(selector), arg)
    );
}

uint64_t ae_appkit_send_id_next_event(
    uint64_t receiver,
    uint64_t selector,
    uint64_t mask,
    uint64_t until_date,
    uint64_t mode,
    uint8_t dequeue
) {
    return ae_u64(
        ((id (*)(id, SEL, unsigned long, id, id, uint8_t))objc_msgSend)(
            ae_obj(receiver),
            ae_sel(selector),
            (unsigned long)mask,
            ae_obj(until_date),
            ae_obj(mode),
            dequeue
        )
    );
}

void ae_appkit_send_void0(uint64_t receiver, uint64_t selector) {
    ((void (*)(id, SEL))objc_msgSend)(ae_obj(receiver), ae_sel(selector));
}

void ae_appkit_send_void1_id(uint64_t receiver, uint64_t selector, uint64_t arg) {
    ((void (*)(id, SEL, id))objc_msgSend)(ae_obj(receiver), ae_sel(selector), ae_obj(arg));
}

void ae_appkit_send_void1_usize(uint64_t receiver, uint64_t selector, uint64_t arg) {
    ((void (*)(id, SEL, unsigned long))objc_msgSend)(
        ae_obj(receiver),
        ae_sel(selector),
        (unsigned long)arg
    );
}

void ae_appkit_send_void1_bool(uint64_t receiver, uint64_t selector, uint8_t arg) {
    ((void (*)(id, SEL, uint8_t))objc_msgSend)(ae_obj(receiver), ae_sel(selector), arg);
}

void ae_appkit_send_void1_rect(
    uint64_t receiver,
    uint64_t selector,
    double x,
    double y,
    double width,
    double height
) {
    ae_rect rect;
    rect.origin.x = x;
    rect.origin.y = y;
    rect.size.width = width;
    rect.size.height = height;
    ((void (*)(id, SEL, ae_rect))objc_msgSend)(ae_obj(receiver), ae_sel(selector), rect);
}

void ae_appkit_send_void_rect_bool(
    uint64_t receiver,
    uint64_t selector,
    double x,
    double y,
    double width,
    double height,
    uint8_t flag
) {
    ae_rect rect;
    rect.origin.x = x;
    rect.origin.y = y;
    rect.size.width = width;
    rect.size.height = height;
    ((void (*)(id, SEL, ae_rect, uint8_t))objc_msgSend)(
        ae_obj(receiver),
        ae_sel(selector),
        rect,
        flag
    );
}

uint8_t ae_appkit_send_bool0(uint64_t receiver, uint64_t selector) {
    return (uint8_t)(((uint8_t (*)(id, SEL))objc_msgSend)(ae_obj(receiver), ae_sel(selector)) != 0);
}

void ae_appkit_send_rect0(
    uint64_t receiver,
    uint64_t selector,
    double *x,
    double *y,
    double *width,
    double *height
) {
    ae_rect rect = ((ae_rect (*)(id, SEL))objc_msgSend)(ae_obj(receiver), ae_sel(selector));
    *x = rect.origin.x;
    *y = rect.origin.y;
    *width = rect.size.width;
    *height = rect.size.height;
}

uint64_t ae_appkit_send_usize0(uint64_t receiver, uint64_t selector) {
    return (uint64_t)((unsigned long (*)(id, SEL))objc_msgSend)(
        ae_obj(receiver),
        ae_sel(selector)
    );
}

void ae_appkit_send_point0(uint64_t receiver, uint64_t selector, double *x, double *y) {
    ae_point point = ((ae_point (*)(id, SEL))objc_msgSend)(ae_obj(receiver), ae_sel(selector));
    *x = point.x;
    *y = point.y;
}

double ae_appkit_send_f64_0(uint64_t receiver, uint64_t selector) {
    return ((double (*)(id, SEL))objc_msgSend)(ae_obj(receiver), ae_sel(selector));
}

uint16_t ae_appkit_send_u16_1_usize(uint64_t receiver, uint64_t selector, uint64_t index) {
    return (uint16_t)((unsigned short (*)(id, SEL, unsigned long))objc_msgSend)(
        ae_obj(receiver),
        ae_sel(selector),
        (unsigned long)index
    );
}

int64_t ae_appkit_send_isize0(uint64_t receiver, uint64_t selector) {
    return (int64_t)((long (*)(id, SEL))objc_msgSend)(ae_obj(receiver), ae_sel(selector));
}

uint64_t ae_appkit_cf_data_create(const uint8_t *bytes, size_t length) {
    CFDataRef data = CFDataCreate(NULL, bytes, (CFIndex)length);
    return ae_u64_ptr(data);
}

uint64_t ae_appkit_cg_data_provider_create_with_cf_data(uint64_t data) {
    CGDataProviderRef provider = CGDataProviderCreateWithCFData((CFDataRef)ae_obj(data));
    return ae_u64_ptr(provider);
}

uint64_t ae_appkit_cg_color_space_create_device_rgb(void) {
    CGColorSpaceRef color_space = CGColorSpaceCreateDeviceRGB();
    return ae_u64_ptr(color_space);
}

uint64_t ae_appkit_cg_image_create(
    uint64_t width,
    uint64_t height,
    uint64_t bytes_per_row,
    uint64_t color_space,
    uint32_t bitmap_info,
    uint64_t provider
) {
    CGImageRef image = CGImageCreate(
        (size_t)width,
        (size_t)height,
        8,
        32,
        (size_t)bytes_per_row,
        (CGColorSpaceRef)ae_obj(color_space),
        (CGBitmapInfo)bitmap_info,
        (CGDataProviderRef)ae_obj(provider),
        NULL,
        false,
        (CGColorRenderingIntent)0
    );
    return ae_u64_ptr(image);
}

void ae_appkit_cf_release(uint64_t object) {
    if (object != 0) {
        CFRelease((CFTypeRef)ae_obj(object));
    }
}

uint8_t ae_appkit_task_resident_memory(uint64_t *resident, uint64_t *peak) {
    mach_task_basic_info_data_t info;
    mach_msg_type_number_t count = MACH_TASK_BASIC_INFO_COUNT;
    kern_return_t status = task_info(
        mach_task_self(),
        MACH_TASK_BASIC_INFO,
        (task_info_t)&info,
        &count
    );
    if (status != KERN_SUCCESS) {
        return 0;
    }
    *resident = (uint64_t)info.resident_size;
    *peak = (uint64_t)info.resident_size_max;
    return 1;
}

uint64_t ae_appkit_mouse_event(
    uint64_t event_class,
    uint64_t selector,
    uint64_t event_type,
    double x,
    double y,
    double timestamp,
    int64_t window_number,
    int64_t click_count
) {
    ae_point location;
    location.x = x;
    location.y = y;
    float pressure = click_count > 0 ? 1.0f : 0.0f;
    return ae_u64(
        ((id (*)(
            id,
            SEL,
            unsigned long,
            ae_point,
            unsigned long,
            double,
            long,
            id,
            long,
            long,
            float
        ))objc_msgSend)(
            ae_obj(event_class),
            ae_sel(selector),
            (unsigned long)event_type,
            location,
            (unsigned long)0,
            timestamp,
            (long)window_number,
            (id)NULL,
            (long)0,
            (long)click_count,
            pressure
        )
    );
}

uint64_t ae_appkit_key_event(
    uint64_t event_class,
    uint64_t selector,
    uint64_t event_type,
    double timestamp,
    int64_t window_number,
    uint64_t characters,
    uint16_t key_code
) {
    ae_point location;
    location.x = 0.0;
    location.y = 0.0;
    id text = ae_obj(characters);
    return ae_u64(
        ((id (*)(
            id,
            SEL,
            unsigned long,
            ae_point,
            unsigned long,
            double,
            long,
            id,
            id,
            id,
            uint8_t,
            unsigned short
        ))objc_msgSend)(
            ae_obj(event_class),
            ae_sel(selector),
            (unsigned long)event_type,
            location,
            (unsigned long)0,
            timestamp,
            (long)window_number,
            (id)NULL,
            text,
            text,
            (uint8_t)0,
            (unsigned short)key_code
        )
    );
}

void ae_appkit_post_event(
    uint64_t app,
    uint64_t selector,
    uint64_t event,
    uint8_t at_start
) {
    ((void (*)(id, SEL, id, uint8_t))objc_msgSend)(
        ae_obj(app),
        ae_sel(selector),
        ae_obj(event),
        at_start
    );
}

// ---------------------------------------------------------------------------
// NSTextInputClient content-view subclass and callback queue
// ---------------------------------------------------------------------------

typedef struct {
    unsigned long location;
    unsigned long length;
} ae_nsrange;

typedef struct {
    uint32_t kind;
    uint64_t selected_location;
    uint64_t selected_length;
    uint64_t marked_location;
    uint64_t marked_length;
    size_t text_len;
    uint8_t text[1024];
    size_t command_len;
    char command[128];
} ae_text_input_event;

typedef struct {
    uint16_t text[512];
    size_t text_len;
    uint64_t marked_location;
    uint64_t marked_length;
    uint64_t selected_location;
    uint64_t selected_length;
    uint8_t has_marked;
} ae_text_input_state;

static ae_text_input_event ae_ti_queue[32];
static size_t ae_ti_head = 0;
static size_t ae_ti_tail = 0;
static size_t ae_ti_count = 0;
static ae_text_input_event ae_ti_current;
static uint8_t ae_ti_has_current = 0;
static ae_text_input_state ae_ti_state;
static uint64_t ae_ti_view_class = 0;

static size_t ae_ti_u16_to_u8(const uint16_t *src, size_t len, uint8_t *out, size_t cap) {
    size_t used = 0;
    size_t i = 0;
    while (i < len) {
        uint32_t cp = src[i];
        if (cp >= 0xD800 && cp <= 0xDBFF && i + 1 < len && src[i + 1] >= 0xDC00 && src[i + 1] <= 0xDFFF) {
            cp = 0x10000 + ((cp - 0xD800) << 10) + (src[i + 1] - 0xDC00);
            i += 1;
        } else if (cp >= 0xD800 && cp <= 0xDFFF) {
            cp = 0xFFFD;
        }
        i += 1;
        uint8_t tmp[4];
        size_t n = 0;
        if (cp < 0x80) {
            tmp[0] = (uint8_t)cp;
            n = 1;
        } else if (cp < 0x800) {
            tmp[0] = (uint8_t)(0xC0 | (cp >> 6));
            tmp[1] = (uint8_t)(0x80 | (cp & 0x3F));
            n = 2;
        } else if (cp < 0x10000) {
            tmp[0] = (uint8_t)(0xE0 | (cp >> 12));
            tmp[1] = (uint8_t)(0x80 | ((cp >> 6) & 0x3F));
            tmp[2] = (uint8_t)(0x80 | (cp & 0x3F));
            n = 3;
        } else {
            tmp[0] = (uint8_t)(0xF0 | (cp >> 18));
            tmp[1] = (uint8_t)(0x80 | ((cp >> 12) & 0x3F));
            tmp[2] = (uint8_t)(0x80 | ((cp >> 6) & 0x3F));
            tmp[3] = (uint8_t)(0x80 | (cp & 0x3F));
            n = 4;
        }
        if (used + n > cap) break;
        for (size_t j = 0; j < n; j += 1) out[used + j] = tmp[j];
        used += n;
    }
    return used;
}

static size_t ae_ti_nsstring_utf16(id str, uint16_t *out, size_t cap) {
    if (!str) return 0;
    unsigned long len = ((unsigned long (*)(id, SEL))objc_msgSend)(
        str,
        sel_registerName("length")
    );
    if (len > cap) len = cap;
    for (unsigned long i = 0; i < len; i += 1) {
        out[i] = (uint16_t)((unsigned short (*)(id, SEL, unsigned long))objc_msgSend)(
            str,
            sel_registerName("characterAtIndex:"),
            i
        );
    }
    return (size_t)len;
}

static void ae_ti_push(
    uint32_t kind,
    const uint8_t *text,
    size_t text_len,
    uint64_t sel_loc,
    uint64_t sel_len,
    uint64_t marked_loc,
    uint64_t marked_len,
    const char *command
) {
    if (ae_ti_count >= 32) {
        ae_ti_head = (ae_ti_head + 1) % 32;
        ae_ti_count -= 1;
    }
    ae_text_input_event *ev = &ae_ti_queue[ae_ti_tail];
    ev->kind = kind;
    ev->selected_location = sel_loc;
    ev->selected_length = sel_len;
    ev->marked_location = marked_loc;
    ev->marked_length = marked_len;
    if (text_len > sizeof(ev->text)) text_len = sizeof(ev->text);
    ev->text_len = text_len;
    for (size_t i = 0; i < text_len; i += 1) ev->text[i] = text[i];
    ev->command_len = 0;
    if (command) {
        size_t clen = 0;
        while (command[clen] && clen + 1 < sizeof(ev->command)) clen += 1;
        ev->command_len = clen;
        for (size_t i = 0; i < clen; i += 1) ev->command[i] = command[i];
    }
    ae_ti_tail = (ae_ti_tail + 1) % 32;
    ae_ti_count += 1;
}

static void ae_ti_clear_marked(void) {
    ae_ti_state.has_marked = 0;
    ae_ti_state.text_len = 0;
    ae_ti_state.marked_location = 0;
    ae_ti_state.marked_length = 0;
}

static void ae_view_insert_text(id self, SEL _cmd, id string, ae_nsrange range) {
    (void)self;
    (void)_cmd;
    (void)range;
    uint16_t buf[512];
    size_t n = ae_ti_nsstring_utf16(string, buf, 512);
    uint8_t utf8[1024];
    size_t ulen = ae_ti_u16_to_u8(buf, n, utf8, sizeof(utf8));
    ae_ti_clear_marked();
    ae_ti_state.selected_location = (uint64_t)n;
    ae_ti_state.selected_length = 0;
    ae_ti_push(2, utf8, ulen, ae_ti_state.selected_location, 0, 0, 0, NULL);
}

static void ae_view_set_marked_text(
    id self,
    SEL _cmd,
    id string,
    ae_nsrange selected,
    ae_nsrange replacement
) {
    (void)self;
    (void)_cmd;
    (void)replacement;
    uint16_t buf[512];
    size_t n = ae_ti_nsstring_utf16(string, buf, 512);
    for (size_t i = 0; i < n; i += 1) ae_ti_state.text[i] = buf[i];
    ae_ti_state.text_len = n;
    ae_ti_state.has_marked = n > 0 ? 1 : 0;
    ae_ti_state.marked_location = 0;
    ae_ti_state.marked_length = (uint64_t)n;
    if (selected.location == 0x7fffffffffffffffUL) {
        selected.location = n;
        selected.length = 0;
    }
    if (selected.location > n) selected.location = n;
    if (selected.location + selected.length > n) selected.length = n - selected.location;
    ae_ti_state.selected_location = (uint64_t)selected.location;
    ae_ti_state.selected_length = (uint64_t)selected.length;
    if (n == 0) {
        ae_ti_push(3, NULL, 0, ae_ti_state.selected_location, 0, 0, 0, NULL);
        return;
    }
    uint8_t utf8[1024];
    size_t ulen = ae_ti_u16_to_u8(buf, n, utf8, sizeof(utf8));
    ae_ti_push(
        1,
        utf8,
        ulen,
        ae_ti_state.selected_location,
        ae_ti_state.selected_length,
        0,
        (uint64_t)n,
        NULL
    );
}

static void ae_view_unmark_text(id self, SEL _cmd) {
    (void)self;
    (void)_cmd;
    ae_ti_clear_marked();
    ae_ti_state.selected_location = 0;
    ae_ti_state.selected_length = 0;
    ae_ti_push(3, NULL, 0, 0, 0, 0, 0, NULL);
}

static uint8_t ae_view_has_marked_text(id self, SEL _cmd) {
    (void)self;
    (void)_cmd;
    return ae_ti_state.has_marked ? 1 : 0;
}

static ae_nsrange ae_view_marked_range(id self, SEL _cmd) {
    ae_nsrange r;
    (void)self;
    (void)_cmd;
    if (!ae_ti_state.has_marked) {
        r.location = 0x7fffffffffffffffUL;
        r.length = 0;
    } else {
        r.location = ae_ti_state.marked_location;
        r.length = ae_ti_state.marked_length;
    }
    return r;
}

static ae_nsrange ae_view_selected_range(id self, SEL _cmd) {
    ae_nsrange r;
    (void)self;
    (void)_cmd;
    r.location = ae_ti_state.selected_location;
    r.length = ae_ti_state.selected_length;
    return r;
}

static id ae_view_attributed_substring(
    id self,
    SEL _cmd,
    ae_nsrange proposed,
    ae_nsrange *actual
) {
    (void)self;
    (void)_cmd;
    unsigned long total = ae_ti_state.has_marked ? (unsigned long)ae_ti_state.text_len : 0;
    if (proposed.location == 0x7fffffffffffffffUL || proposed.location > total) {
        if (actual) {
            actual->location = 0x7fffffffffffffffUL;
            actual->length = 0;
        }
        return (id)0;
    }
    unsigned long loc = proposed.location;
    unsigned long len = proposed.length;
    if (len > total - loc) len = total - loc;
    if (actual) {
        actual->location = loc;
        actual->length = len;
    }
    if (len == 0) return (id)0;
    Class ns_string = objc_getClass("NSString");
    Class ns_attr = objc_getClass("NSAttributedString");
    if (!ns_string || !ns_attr) return (id)0;
    id str_alloc = ((id (*)(id, SEL))objc_msgSend)(
        (id)ns_string,
        sel_registerName("alloc")
    );
    if (!str_alloc) return (id)0;
    id str = ((id (*)(id, SEL, const void *, unsigned long))objc_msgSend)(
        str_alloc,
        sel_registerName("initWithCharacters:length:"),
        (const void *)(ae_ti_state.text + loc),
        len
    );
    if (!str) return (id)0;
    id attr_alloc = ((id (*)(id, SEL))objc_msgSend)(
        (id)ns_attr,
        sel_registerName("alloc")
    );
    if (!attr_alloc) {
        ((void (*)(id, SEL))objc_msgSend)(str, sel_registerName("release"));
        return (id)0;
    }
    id attr = ((id (*)(id, SEL, id))objc_msgSend)(
        attr_alloc,
        sel_registerName("initWithString:"),
        str
    );
    ((void (*)(id, SEL))objc_msgSend)(str, sel_registerName("release"));
    if (!attr) return (id)0;
    return ((id (*)(id, SEL))objc_msgSend)(attr, sel_registerName("autorelease"));
}

static ae_rect ae_view_first_rect(id self, SEL _cmd, ae_nsrange range, ae_nsrange *actual) {
    (void)_cmd;
    (void)range;
    unsigned long total = ae_ti_state.has_marked ? (unsigned long)ae_ti_state.text_len : 0;
    unsigned long loc = (unsigned long)ae_ti_state.selected_location;
    if (loc > total) loc = total;
    if (actual) {
        actual->location = loc;
        actual->length = (unsigned long)ae_ti_state.selected_length;
        if (actual->length > total - loc) actual->length = total - loc;
    }
    // Approximate the caret's first line box at the top-left of the view; all
    // conversion to window and screen coordinates goes through AppKit's
    // convertRect:toView: / convertRectToScreen: rather than frame addition.
    const double line_height = 16.0;
    ae_rect view_frame = ((ae_rect (*)(id, SEL))objc_msgSend)(
        self,
        sel_registerName("frame")
    );
    double view_h = view_frame.size.height > line_height ? view_frame.size.height : line_height;
    ae_rect local;
    local.size.width = 1.0;
    local.size.height = line_height;
    local.origin.x = 0.0;
    local.origin.y = view_h - line_height;
    if (total > 0 && loc > 0) {
        double approx = view_frame.size.width > 0.0 ? (view_frame.size.width / (double)total) : 0.0;
        local.origin.x = approx * (double)loc;
        if (local.origin.x > view_frame.size.width) local.origin.x = view_frame.size.width;
    }
    ae_rect out = local;
    id window = ((id (*)(id, SEL))objc_msgSend)(self, sel_registerName("window"));
    if (window) {
        SEL convert_to_window = sel_registerName("convertRect:toView:");
        ae_rect in_window = ((ae_rect (*)(id, SEL, ae_rect, id))objc_msgSend)(
            self,
            convert_to_window,
            local,
            (id)0
        );
        SEL to_screen = sel_registerName("convertRectToScreen:");
        SEL responds = sel_registerName("respondsToSelector:");
        if (((uint8_t (*)(id, SEL, SEL))objc_msgSend)(window, responds, to_screen)) {
            return ((ae_rect (*)(id, SEL, ae_rect))objc_msgSend)(window, to_screen, in_window);
        }
        out = in_window;
        ae_rect win_frame = ((ae_rect (*)(id, SEL))objc_msgSend)(
            window,
            sel_registerName("frame")
        );
        out.origin.x = win_frame.origin.x + in_window.origin.x;
        out.origin.y = win_frame.origin.y + in_window.origin.y;
    }
    return out;
}

static unsigned long ae_view_character_index_for_point(
    id self,
    SEL _cmd,
    ae_point point
) {
    (void)self;
    (void)_cmd;
    (void)point;
    return (unsigned long)ae_ti_state.selected_location;
}

static void ae_view_do_command_by_selector(id self, SEL _cmd, SEL command) {
    (void)self;
    (void)_cmd;
    const char *name = command ? sel_getName(command) : "";
    uint8_t utf8[1024];
    size_t ulen = 0;
    if (name) {
        size_t n = 0;
        while (name[n] && n < 512) {
            uint16_t ch = (uint16_t)(unsigned char)name[n];
            if (ch < 0x80) {
                if (ulen + 1 > sizeof(utf8)) break;
                utf8[ulen] = (uint8_t)ch;
                ulen += 1;
            }
            n += 1;
        }
    }
    ae_ti_push(
        4,
        utf8,
        ulen,
        ae_ti_state.selected_location,
        ae_ti_state.selected_length,
        ae_ti_state.marked_location,
        ae_ti_state.marked_length,
        name
    );
}

static id ae_view_valid_attributes_for_marked_text(id self, SEL _cmd) {
    (void)self;
    (void)_cmd;
    Class nsarray = objc_getClass("NSArray");
    if (!nsarray) return (id)0;
    return ((id (*)(id, SEL))objc_msgSend)((id)nsarray, sel_registerName("array"));
}

static uint8_t ae_view_accepts_first_responder(id self, SEL _cmd) {
    (void)self;
    (void)_cmd;
    return 1;
}

uint64_t ae_appkit_text_input_view_class(void) {
    if (ae_ti_view_class != 0) return ae_ti_view_class;
    Class existing = objc_getClass("AeSurfaceView");
    if (existing != NULL) {
        ae_ti_view_class = ae_u64_ptr(existing);
        return ae_ti_view_class;
    }
    Class base = objc_getClass("NSView");
    if (base == NULL) return 0;
    Class cls = objc_allocateClassPair(base, "AeSurfaceView", 0);
    if (cls == NULL) return 0;
    class_addMethod(
        cls,
        sel_registerName("insertText:replacementRange:"),
        (IMP)ae_view_insert_text,
        "v@:@{_NSRange=QQ}"
    );
    class_addMethod(
        cls,
        sel_registerName("setMarkedText:selectedRange:replacementRange:"),
        (IMP)ae_view_set_marked_text,
        "v@:@{_NSRange=QQ}{_NSRange=QQ}"
    );
    class_addMethod(cls, sel_registerName("unmarkText"), (IMP)ae_view_unmark_text, "v@:");
    class_addMethod(
        cls,
        sel_registerName("hasMarkedText"),
        (IMP)ae_view_has_marked_text,
        "B@:"
    );
    class_addMethod(
        cls,
        sel_registerName("markedRange"),
        (IMP)ae_view_marked_range,
        "{_NSRange=QQ}@:"
    );
    class_addMethod(
        cls,
        sel_registerName("selectedRange"),
        (IMP)ae_view_selected_range,
        "{_NSRange=QQ}@:"
    );
    class_addMethod(
        cls,
        sel_registerName("attributedSubstringForProposedRange:actualRange:"),
        (IMP)ae_view_attributed_substring,
        "@@:{_NSRange=QQ}^{_NSRange=QQ}"
    );
    class_addMethod(
        cls,
        sel_registerName("firstRectForCharacterRange:actualRange:"),
        (IMP)ae_view_first_rect,
        "{CGRect={CGPoint=dd}{CGSize=dd}}@:{_NSRange=QQ}^{_NSRange=QQ}"
    );
    class_addMethod(
        cls,
        sel_registerName("characterIndexForPoint:"),
        (IMP)ae_view_character_index_for_point,
        "Q@:{CGPoint=dd}"
    );
    class_addMethod(
        cls,
        sel_registerName("doCommandBySelector:"),
        (IMP)ae_view_do_command_by_selector,
        "v@::"
    );
    class_addMethod(
        cls,
        sel_registerName("validAttributesForMarkedText"),
        (IMP)ae_view_valid_attributes_for_marked_text,
        "@@:"
    );
    class_addMethod(
        cls,
        sel_registerName("acceptsFirstResponder"),
        (IMP)ae_view_accepts_first_responder,
        "B@:"
    );
    Protocol *protocol = objc_getProtocol("NSTextInputClient");
    if (protocol != NULL) {
        class_addProtocol(cls, protocol);
    }
    objc_registerClassPair(cls);
    ae_ti_view_class = ae_u64_ptr(cls);
    return ae_ti_view_class;
}

uint64_t ae_appkit_text_input_create_view(double x, double y, double width, double height) {
    uint64_t class_raw = ae_appkit_text_input_view_class();
    if (class_raw == 0) return 0;
    id cls = ae_obj(class_raw);
    id alloc = ((id (*)(id, SEL))objc_msgSend)(cls, sel_registerName("alloc"));
    if (!alloc) return 0;
    ae_rect frame;
    frame.origin.x = x;
    frame.origin.y = y;
    frame.size.width = width;
    frame.size.height = height;
    return ae_u64(
        ((id (*)(id, SEL, ae_rect))objc_msgSend)(
            alloc,
            sel_registerName("initWithFrame:"),
            frame
        )
    );
}

uint32_t ae_appkit_text_input_poll(void) {
    if (ae_ti_count == 0) {
        ae_ti_has_current = 0;
        return 0;
    }
    ae_ti_current = ae_ti_queue[ae_ti_head];
    ae_ti_head = (ae_ti_head + 1) % 32;
    ae_ti_count -= 1;
    ae_ti_has_current = 1;
    return ae_ti_current.kind;
}

uint64_t ae_appkit_text_input_event_selected_location(void) {
    return ae_ti_has_current ? ae_ti_current.selected_location : 0;
}

uint64_t ae_appkit_text_input_event_selected_length(void) {
    return ae_ti_has_current ? ae_ti_current.selected_length : 0;
}

uint64_t ae_appkit_text_input_event_marked_location(void) {
    return ae_ti_has_current ? ae_ti_current.marked_location : 0;
}

uint64_t ae_appkit_text_input_event_marked_length(void) {
    return ae_ti_has_current ? ae_ti_current.marked_length : 0;
}

uint64_t ae_appkit_text_input_event_text_len(void) {
    return ae_ti_has_current ? (uint64_t)ae_ti_current.text_len : 0;
}

uint8_t ae_appkit_text_input_event_text_byte(uint64_t index) {
    if (!ae_ti_has_current || index >= (uint64_t)ae_ti_current.text_len) return 0;
    return ae_ti_current.text[index];
}

uint64_t ae_appkit_text_input_event_command_len(void) {
    return ae_ti_has_current ? (uint64_t)ae_ti_current.command_len : 0;
}

uint8_t ae_appkit_text_input_event_command_byte(uint64_t index) {
    if (!ae_ti_has_current || index >= (uint64_t)ae_ti_current.command_len) return 0;
    return (uint8_t)ae_ti_current.command[index];
}

uint8_t ae_appkit_text_input_has_marked_text(uint64_t view) {
    (void)view;
    return ae_ti_state.has_marked ? 1 : 0;
}

uint64_t ae_appkit_text_input_marked_location(uint64_t view) {
    (void)view;
    return ae_ti_state.has_marked ? ae_ti_state.marked_location : 0;
}

uint64_t ae_appkit_text_input_marked_length(uint64_t view) {
    (void)view;
    return ae_ti_state.has_marked ? ae_ti_state.marked_length : 0;
}

uint64_t ae_appkit_text_input_selected_location(uint64_t view) {
    (void)view;
    return ae_ti_state.selected_location;
}

uint64_t ae_appkit_text_input_selected_length(uint64_t view) {
    (void)view;
    return ae_ti_state.selected_length;
}

void ae_appkit_text_input_reset(void) {
    ae_ti_head = 0;
    ae_ti_tail = 0;
    ae_ti_count = 0;
    ae_ti_has_current = 0;
    ae_ti_state.text_len = 0;
    ae_ti_state.marked_location = 0;
    ae_ti_state.marked_length = 0;
    ae_ti_state.selected_location = 0;
    ae_ti_state.selected_length = 0;
    ae_ti_state.has_marked = 0;
}

void ae_appkit_text_input_interpret_key(uint64_t window, uint64_t event) {
    id win = ae_obj(window);
    if (!win || !event) return;
    id view = ((id (*)(id, SEL))objc_msgSend)(win, sel_registerName("contentView"));
    if (!view) return;
    SEL interpret = sel_registerName("interpretKeyEvents:");
    SEL responds = sel_registerName("respondsToSelector:");
    if (!((uint8_t (*)(id, SEL, SEL))objc_msgSend)(view, responds, interpret)) return;
    Class nsarray = objc_getClass("NSArray");
    if (!nsarray) return;
    id one = ((id (*)(id, SEL, id))objc_msgSend)(
        (id)nsarray,
        sel_registerName("arrayWithObject:"),
        ae_obj(event)
    );
    if (!one) return;
    ((void (*)(id, SEL, id))objc_msgSend)(view, interpret, one);
}


#else

// Non-Apple builds compile the bridge with the same symbols; the Blood
// platform layer reports `UnsupportedPlatform` before any call.

uint64_t ae_appkit_class(const char *name) { (void)name; return 0; }
uint64_t ae_appkit_selector(const char *name) { (void)name; return 0; }
uint64_t ae_appkit_ns_app_global(void) { return 0; }
uint64_t ae_appkit_ns_default_run_loop_mode(void) { return 0; }
uint64_t ae_appkit_send_id0(uint64_t r, uint64_t s) { (void)r; (void)s; return 0; }
uint64_t ae_appkit_send_id2_bytes(
    uint64_t r,
    uint64_t s,
    const uint8_t *b,
    size_t l,
    uint64_t e
) { (void)r; (void)s; (void)b; (void)l; (void)e; return 0; }
uint64_t ae_appkit_send_id_init_window(
    uint64_t r,
    uint64_t s,
    double x,
    double y,
    double w,
    double h,
    uint64_t m,
    int64_t b,
    uint8_t d
) { (void)r; (void)s; (void)x; (void)y; (void)w; (void)h; (void)m; (void)b; (void)d; return 0; }
uint64_t ae_appkit_send_id1_f64(uint64_t r, uint64_t s, double a) {
    (void)r; (void)s; (void)a; return 0;
}
uint64_t ae_appkit_send_id_next_event(
    uint64_t r,
    uint64_t s,
    uint64_t m,
    uint64_t u,
    uint64_t mode,
    uint8_t d
) { (void)r; (void)s; (void)m; (void)u; (void)mode; (void)d; return 0; }
void ae_appkit_send_void0(uint64_t r, uint64_t s) { (void)r; (void)s; }
void ae_appkit_send_void1_id(uint64_t r, uint64_t s, uint64_t a) {
    (void)r; (void)s; (void)a;
}
void ae_appkit_send_void1_usize(uint64_t r, uint64_t s, uint64_t a) {
    (void)r; (void)s; (void)a;
}
void ae_appkit_send_void1_bool(uint64_t r, uint64_t s, uint8_t a) {
    (void)r; (void)s; (void)a;
}
void ae_appkit_send_void1_rect(
    uint64_t r,
    uint64_t s,
    double x,
    double y,
    double w,
    double h
) { (void)r; (void)s; (void)x; (void)y; (void)w; (void)h; }

void ae_appkit_send_void_rect_bool(
    uint64_t r,
    uint64_t s,
    double x,
    double y,
    double w,
    double h,
    uint8_t flag
) { (void)r; (void)s; (void)x; (void)y; (void)w; (void)h; (void)flag; }
uint8_t ae_appkit_send_bool0(uint64_t r, uint64_t s) { (void)r; (void)s; return 0; }
void ae_appkit_send_rect0(
    uint64_t r,
    uint64_t s,
    double *x,
    double *y,
    double *w,
    double *h
) { (void)r; (void)s; *x = 0.0; *y = 0.0; *w = 0.0; *h = 0.0; }
uint64_t ae_appkit_send_usize0(uint64_t r, uint64_t s) { (void)r; (void)s; return 0; }
void ae_appkit_send_point0(uint64_t r, uint64_t s, double *x, double *y) {
    (void)r; (void)s; *x = 0.0; *y = 0.0;
}
double ae_appkit_send_f64_0(uint64_t r, uint64_t s) { (void)r; (void)s; return 0.0; }
uint16_t ae_appkit_send_u16_1_usize(uint64_t r, uint64_t s, uint64_t i) {
    (void)r; (void)s; (void)i; return 0;
}
int64_t ae_appkit_send_isize0(uint64_t r, uint64_t s) { (void)r; (void)s; return 0; }
uint64_t ae_appkit_cf_data_create(const uint8_t *b, size_t l) {
    (void)b; (void)l; return 0;
}
uint64_t ae_appkit_cg_data_provider_create_with_cf_data(uint64_t d) { (void)d; return 0; }
uint64_t ae_appkit_cg_color_space_create_device_rgb(void) { return 0; }
uint64_t ae_appkit_cg_image_create(
    uint64_t w,
    uint64_t h,
    uint64_t r,
    uint64_t c,
    uint32_t i,
    uint64_t p
) { (void)w; (void)h; (void)r; (void)c; (void)i; (void)p; return 0; }
void ae_appkit_cf_release(uint64_t o) { (void)o; }
uint8_t ae_appkit_task_resident_memory(uint64_t *resident, uint64_t *peak) {
    (void)resident; (void)peak; return 0;
}
uint64_t ae_appkit_mouse_event(
    uint64_t ec,
    uint64_t s,
    uint64_t et,
    double x,
    double y,
    double t,
    int64_t wn,
    int64_t cc
) { (void)ec; (void)s; (void)et; (void)x; (void)y; (void)t; (void)wn; (void)cc; return 0; }
uint64_t ae_appkit_key_event(
    uint64_t ec,
    uint64_t s,
    uint64_t et,
    double t,
    int64_t wn,
    uint64_t c,
    uint16_t kc
) { (void)ec; (void)s; (void)et; (void)t; (void)wn; (void)c; (void)kc; return 0; }
void ae_appkit_post_event(uint64_t a, uint64_t s, uint64_t e, uint8_t st) {
    (void)a; (void)s; (void)e; (void)st;
}

uint64_t ae_appkit_text_input_view_class(void) { return 0; }
uint64_t ae_appkit_text_input_create_view(double x, double y, double w, double h) {
    (void)x; (void)y; (void)w; (void)h; return 0;
}
uint32_t ae_appkit_text_input_poll(void) { return 0; }
uint64_t ae_appkit_text_input_event_selected_location(void) { return 0; }
uint64_t ae_appkit_text_input_event_selected_length(void) { return 0; }
uint64_t ae_appkit_text_input_event_marked_location(void) { return 0; }
uint64_t ae_appkit_text_input_event_marked_length(void) { return 0; }
uint64_t ae_appkit_text_input_event_text_len(void) { return 0; }
uint8_t ae_appkit_text_input_event_text_byte(uint64_t i) { (void)i; return 0; }
uint64_t ae_appkit_text_input_event_command_len(void) { return 0; }
uint8_t ae_appkit_text_input_event_command_byte(uint64_t i) { (void)i; return 0; }
uint8_t ae_appkit_text_input_has_marked_text(uint64_t v) { (void)v; return 0; }
uint64_t ae_appkit_text_input_marked_location(uint64_t v) { (void)v; return 0; }
uint64_t ae_appkit_text_input_marked_length(uint64_t v) { (void)v; return 0; }
uint64_t ae_appkit_text_input_selected_location(uint64_t v) { (void)v; return 0; }
uint64_t ae_appkit_text_input_selected_length(uint64_t v) { (void)v; return 0; }
void ae_appkit_text_input_reset(void) {}
void ae_appkit_text_input_interpret_key(uint64_t v, uint64_t e) { (void)v; (void)e; }

#endif
