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

#endif
