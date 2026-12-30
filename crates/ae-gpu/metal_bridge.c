// C shim for the exact monomorphic arm64 Objective-C / Metal FFI surface of
// `ae-gpu`.
//
// Every `objc_msgSend` cast below is monomorphic and non-variadic, mirroring
// the Rust reference backend's `src/metal/ffi.rs` and `src/metal/mod.rs`.
// Blood reaches this bridge only through the safe `MetalFfi` extern service; no
// raw pointers or unsafe operations exist in Blood.
//
// Handles are opaque `uint64_t` values owned by the caller until the matching
// `*_release` call: a device handle is a heap-allocated `ae_metal_device`
// holding the retained `MTLDevice` and `MTLCommandQueue`; library, pipeline,
// buffer, and texture handles are retained Objective-C object pointers.

#include <stddef.h>
#include <stdint.h>

#if defined(__APPLE__)

#include <CoreFoundation/CoreFoundation.h>
#include <IOSurface/IOSurface.h>
#include <objc/message.h>
#include <objc/runtime.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Metal framework entry point (`MTLCreateSystemDefaultDevice`). Declared in
// plain C so this translation unit stays a C source on every target.
extern void *MTLCreateSystemDefaultDevice(void);

// Metal constants mirrored from the Metal framework headers (same values as
// the Rust backend).
enum {
    AE_PIXEL_FORMAT_RGBA8_UNORM = 70,
    AE_PIXEL_FORMAT_RGBA8_UNORM_SRGB = 71,
    AE_PIXEL_FORMAT_BGRA8_UNORM = 80,
    AE_PIXEL_FORMAT_RGBA16_FLOAT = 115,
    AE_PIXEL_FORMAT_RGBA32_FLOAT = 125,
    AE_RESOURCE_STORAGE_MODE_SHARED = 0,
    AE_TEXTURE_USAGE_SHADER_READ = 1,
    AE_TEXTURE_USAGE_SHADER_WRITE = 2,
    AE_TEXTURE_USAGE_RENDER_TARGET = 4,
    AE_LOAD_ACTION_LOAD = 1,
    AE_LOAD_ACTION_CLEAR = 2,
    AE_STORE_ACTION_STORE = 1,
    AE_PRIMITIVE_TYPE_TRIANGLE = 3,
    AE_PRIMITIVE_TYPE_TRIANGLE_STRIP = 4,
    AE_COMMAND_BUFFER_STATUS_COMPLETED = 4,
    AE_VERTEX_STEP_FUNCTION_PER_VERTEX = 1,
    AE_BLEND_FACTOR_ONE = 1,
    AE_BLEND_FACTOR_ONE_MINUS_SOURCE_ALPHA = 5,
    AE_NS_UTF8_STRING_ENCODING = 4
};

typedef struct {
    uint64_t width;
    uint64_t height;
    uint64_t depth;
} ae_mtl_size;

typedef struct {
    uint64_t x;
    uint64_t y;
    uint64_t z;
} ae_mtl_origin;

typedef struct {
    ae_mtl_origin origin;
    ae_mtl_size size;
} ae_mtl_region;

typedef struct {
    double red;
    double green;
    double blue;
    double alpha;
} ae_mtl_clear_color;

typedef struct {
    void *device;
    void *queue;
} ae_metal_device;

typedef struct {
    void *texture;
    IOSurfaceRef iosurface;
    uint32_t id;
    uint32_t width;
    uint32_t height;
    uint32_t pixel_format;
    uint64_t bytes_per_row;
} ae_metal_shared_surface;

typedef struct {
    void *pool;
} ae_pool;

static _Thread_local char ae_error_text[8192];

static inline void *ae_obj(uint64_t raw) {
    return (void *)(uintptr_t)raw;
}

static inline uint64_t ae_u64(const void *ptr) {
    return (uint64_t)(uintptr_t)ptr;
}

static inline SEL ae_sel(const char *name) {
    return sel_registerName(name);
}

static inline void *ae_class(const char *name) {
    return (void *)objc_getClass(name);
}

static void ae_clear_error(void) {
    ae_error_text[0] = '\0';
}

static void ae_set_error_text(const char *text) {
    if (text == NULL) {
        text = "unknown Metal error";
    }
    snprintf(ae_error_text, sizeof(ae_error_text), "%s", text);
}

static void ae_set_error_prefixed(const char *prefix, const char *detail) {
    if (detail == NULL || detail[0] == '\0') {
        snprintf(ae_error_text, sizeof(ae_error_text), "%s", prefix);
        return;
    }
    snprintf(ae_error_text, sizeof(ae_error_text), "%s: %s", prefix, detail);
}

static void *ae_send_id0(void *receiver, const char *name) {
    return ((void *(*)(void *, SEL))objc_msgSend)(receiver, ae_sel(name));
}

static void *ae_send_id1_id(void *receiver, const char *name, void *arg) {
    return ((void *(*)(void *, SEL, void *))objc_msgSend)(receiver, ae_sel(name), arg);
}

static void *ae_send_id1_usize(void *receiver, const char *name, uint64_t arg) {
    return ((void *(*)(void *, SEL, unsigned long))objc_msgSend)(
        receiver,
        ae_sel(name),
        (unsigned long)arg
    );
}

static void *ae_send_id2_usize_usize(
    void *receiver,
    const char *name,
    uint64_t arg0,
    uint64_t arg1
) {
    return ((void *(*)(void *, SEL, unsigned long, unsigned long))objc_msgSend)(
        receiver,
        ae_sel(name),
        (unsigned long)arg0,
        (unsigned long)arg1
    );
}

static void *ae_send_new_buffer_with_bytes(
    void *receiver,
    const char *name,
    const void *bytes,
    uint64_t len,
    uint64_t options
) {
    return ((void *(*)(void *, SEL, const void *, unsigned long, unsigned long))objc_msgSend)(
        receiver,
        ae_sel(name),
        bytes,
        (unsigned long)len,
        (unsigned long)options
    );
}

static void *ae_send_texture2d_descriptor(
    void *class_object,
    const char *name,
    uint64_t format,
    uint64_t width,
    uint64_t height,
    uint8_t mipmapped
) {
    return ((void *(*)(void *, SEL, unsigned long, unsigned long, unsigned long, uint8_t))objc_msgSend)(
        class_object,
        ae_sel(name),
        (unsigned long)format,
        (unsigned long)width,
        (unsigned long)height,
        mipmapped
    );
}

static void *ae_send_new_library(
    void *receiver,
    const char *name,
    void *source,
    void *options,
    void **error
) {
    return ((void *(*)(void *, SEL, void *, void *, void **))objc_msgSend)(
        receiver,
        ae_sel(name),
        source,
        options,
        error
    );
}

static void *ae_send_new_pipeline_with_error(
    void *receiver,
    const char *name,
    void *argument,
    void **error
) {
    return ((void *(*)(void *, SEL, void *, void **))objc_msgSend)(
        receiver,
        ae_sel(name),
        argument,
        error
    );
}

static void ae_send_void0(void *receiver, const char *name) {
    ((void (*)(void *, SEL))objc_msgSend)(receiver, ae_sel(name));
}

static void ae_send_void1_id(void *receiver, const char *name, void *arg) {
    ((void (*)(void *, SEL, void *))objc_msgSend)(receiver, ae_sel(name), arg);
}

static void ae_send_void1_usize(void *receiver, const char *name, uint64_t arg) {
    ((void (*)(void *, SEL, unsigned long))objc_msgSend)(
        receiver,
        ae_sel(name),
        (unsigned long)arg
    );
}

static void ae_send_void1_bool(void *receiver, const char *name, uint8_t arg) {
    ((void (*)(void *, SEL, uint8_t))objc_msgSend)(receiver, ae_sel(name), arg);
}

static void ae_send_void1_clear_color(void *receiver, const char *name, ae_mtl_clear_color color) {
    ((void (*)(void *, SEL, ae_mtl_clear_color))objc_msgSend)(receiver, ae_sel(name), color);
}

static void ae_send_void3_id_usize_usize(
    void *receiver,
    const char *name,
    void *object,
    uint64_t arg1,
    uint64_t arg2
) {
    ((void (*)(void *, SEL, void *, unsigned long, unsigned long))objc_msgSend)(
        receiver,
        ae_sel(name),
        object,
        (unsigned long)arg1,
        (unsigned long)arg2
    );
}

static void ae_send_void4_usize(
    void *receiver,
    const char *name,
    uint64_t arg0,
    uint64_t arg1,
    uint64_t arg2,
    uint64_t arg3
) {
    ((void (*)(void *, SEL, unsigned long, unsigned long, unsigned long, unsigned long))objc_msgSend)(
        receiver,
        ae_sel(name),
        (unsigned long)arg0,
        (unsigned long)arg1,
        (unsigned long)arg2,
        (unsigned long)arg3
    );
}

static void ae_send_dispatch(
    void *receiver,
    const char *name,
    ae_mtl_size grid,
    ae_mtl_size group
) {
    ((void (*)(void *, SEL, ae_mtl_size, ae_mtl_size))objc_msgSend)(
        receiver,
        ae_sel(name),
        grid,
        group
    );
}

static void ae_send_replace_region(
    void *receiver,
    const char *name,
    ae_mtl_region region,
    uint64_t level,
    const void *bytes,
    uint64_t bytes_per_row
) {
    ((void (*)(void *, SEL, ae_mtl_region, unsigned long, const void *, unsigned long))objc_msgSend)(
        receiver,
        ae_sel(name),
        region,
        (unsigned long)level,
        bytes,
        (unsigned long)bytes_per_row
    );
}

static void ae_send_get_bytes(
    void *receiver,
    const char *name,
    void *bytes,
    uint64_t bytes_per_row,
    ae_mtl_region region,
    uint64_t level
) {
    ((void (*)(void *, SEL, void *, unsigned long, ae_mtl_region, unsigned long))objc_msgSend)(
        receiver,
        ae_sel(name),
        bytes,
        (unsigned long)bytes_per_row,
        region,
        (unsigned long)level
    );
}

static void *ae_send_new_texture_with_iosurface(
    void *receiver,
    const char *name,
    void *descriptor,
    void *iosurface,
    uint64_t plane
) {
    return ((void *(*)(void *, SEL, void *, void *, unsigned long))objc_msgSend)(
        receiver,
        ae_sel(name),
        descriptor,
        iosurface,
        (unsigned long)plane
    );
}

static void ae_send_void2_id_u64(
    void *receiver,
    const char *name,
    void *object,
    uint64_t value
) {
    ((void (*)(void *, SEL, void *, uint64_t))objc_msgSend)(
        receiver,
        ae_sel(name),
        object,
        value
    );
}

static void ae_send_void1_u64(void *receiver, const char *name, uint64_t value) {
    ((void (*)(void *, SEL, uint64_t))objc_msgSend)(
        receiver,
        ae_sel(name),
        value
    );
}

static uint64_t ae_send_u64_0(void *receiver, const char *name) {
    return ((uint64_t (*)(void *, SEL))objc_msgSend)(receiver, ae_sel(name));
}

static uint64_t ae_send_usize0(void *receiver, const char *name) {
    return (uint64_t)((unsigned long (*)(void *, SEL))objc_msgSend)(receiver, ae_sel(name));
}

static const char *ae_send_cptr0(void *receiver, const char *name) {
    return ((const char *(*)(void *, SEL))objc_msgSend)(receiver, ae_sel(name));
}

static void *ae_send_mut_ptr0(void *receiver, const char *name) {
    return ((void *(*)(void *, SEL))objc_msgSend)(receiver, ae_sel(name));
}

static void ae_pool_begin(ae_pool *pool) {
    pool->pool = NULL;
    void *cls = ae_class("NSAutoreleasePool");
    if (cls == NULL) {
        return;
    }
    void *alloc = ae_send_id0(cls, "alloc");
    if (alloc == NULL) {
        return;
    }
    pool->pool = ae_send_id0(alloc, "init");
}

static void ae_pool_end(ae_pool *pool) {
    if (pool->pool != NULL) {
        ae_send_void0(pool->pool, "drain");
        pool->pool = NULL;
    }
}

static void ae_release(void *object) {
    if (object != NULL) {
        ae_send_void0(object, "release");
    }
}

static void *ae_make_nsstring(const uint8_t *bytes, size_t len) {
    void *cls = ae_class("NSString");
    if (cls == NULL) {
        return NULL;
    }
    void *alloc = ae_send_id0(cls, "alloc");
    if (alloc == NULL) {
        return NULL;
    }
    return ((void *(*)(void *, SEL, const void *, unsigned long, unsigned long))objc_msgSend)(
        alloc,
        ae_sel("initWithBytes:length:encoding:"),
        (const void *)bytes,
        (unsigned long)len,
        (unsigned long)AE_NS_UTF8_STRING_ENCODING
    );
}

static void ae_set_metal_error(const char *prefix, void *error_object) {
    if (error_object == NULL) {
        char message[512];
        snprintf(message, sizeof(message), "%s: Metal returned null without NSError", prefix);
        ae_set_error_text(message);
        return;
    }
    void *description = ae_send_id0(error_object, "localizedDescription");
    if (description == NULL) {
        ae_set_error_prefixed(prefix, "unknown Metal error");
        return;
    }
    const char *utf8 = ae_send_cptr0(description, "UTF8String");
    if (utf8 == NULL) {
        ae_set_error_prefixed(prefix, "unknown Metal error");
        return;
    }
    ae_set_error_prefixed(prefix, utf8);
}

static void ae_metal_error_name(const char *prefix, const uint8_t *name, size_t len) {
    char message[512];
    snprintf(
        message,
        sizeof(message),
        "%s '%.*s' not found",
        prefix,
        (int)(len > 200 ? 200 : len),
        (const char *)name
    );
    ae_set_error_text(message);
}

uint64_t ae_gpu_metal_last_error(uint8_t *buf, size_t cap) {
    size_t len = strlen(ae_error_text);
    if (buf != NULL && cap > 0) {
        size_t count = len < cap ? len : cap;
        memcpy(buf, ae_error_text, count);
        return (uint64_t)count;
    }
    return (uint64_t)len;
}

// ---------------------------------------------------------------------------
// Device
// ---------------------------------------------------------------------------

int32_t ae_gpu_metal_device_create(uint64_t *out_device) {
    ae_clear_error();
    if (out_device == NULL) {
        ae_set_error_text("Metal device output pointer is null");
        return 1;
    }
    *out_device = 0;
    ae_pool pool;
    ae_pool_begin(&pool);
    void *device = MTLCreateSystemDefaultDevice();
    if (device == NULL) {
        ae_pool_end(&pool);
        ae_set_error_text("MTLCreateSystemDefaultDevice returned null");
        return 1;
    }
    void *queue = ae_send_id0(device, "newCommandQueue");
    if (queue == NULL) {
        ae_release(device);
        ae_pool_end(&pool);
        ae_set_error_text("MTLDevice newCommandQueue returned null");
        return 1;
    }
    ae_metal_device *handle = (ae_metal_device *)calloc(1, sizeof(ae_metal_device));
    if (handle == NULL) {
        ae_release(queue);
        ae_release(device);
        ae_pool_end(&pool);
        ae_set_error_text("failed to allocate Metal device handle");
        return 1;
    }
    handle->device = device;
    handle->queue = queue;
    *out_device = ae_u64(handle);
    ae_pool_end(&pool);
    return 0;
}

void ae_gpu_metal_device_release(uint64_t device) {
    ae_clear_error();
    ae_metal_device *handle = (ae_metal_device *)ae_obj(device);
    if (handle == NULL) {
        return;
    }
    ae_release(handle->queue);
    ae_release(handle->device);
    free(handle);
}

// ---------------------------------------------------------------------------
// Shader libraries
// ---------------------------------------------------------------------------

int32_t ae_gpu_metal_library_create(
    uint64_t device,
    const uint8_t *msl,
    size_t msl_len,
    uint64_t *out_library
) {
    ae_clear_error();
    if (out_library == NULL) {
        ae_set_error_text("Metal library output pointer is null");
        return 1;
    }
    *out_library = 0;
    ae_metal_device *handle = (ae_metal_device *)ae_obj(device);
    if (handle == NULL || handle->device == NULL) {
        ae_set_error_text("Metal device handle is invalid");
        return 1;
    }
    if (msl == NULL && msl_len != 0) {
        ae_set_error_text("Metal shader source pointer is null");
        return 1;
    }
    ae_pool pool;
    ae_pool_begin(&pool);
    void *source = ae_make_nsstring(msl, msl_len);
    if (source == NULL) {
        ae_pool_end(&pool);
        ae_set_error_text("failed to allocate NSString for Metal shader source");
        return 1;
    }
    void *error = NULL;
    void *library = ae_send_new_library(
        handle->device,
        "newLibraryWithSource:options:error:",
        source,
        NULL,
        &error
    );
    ae_release(source);
    if (library == NULL) {
        ae_set_metal_error("Metal shader library compilation failed", error);
        ae_pool_end(&pool);
        return 1;
    }
    *out_library = ae_u64(library);
    ae_pool_end(&pool);
    return 0;
}

void ae_gpu_metal_library_release(uint64_t library) {
    ae_clear_error();
    ae_release(ae_obj(library));
}

// ---------------------------------------------------------------------------
// Compute pipelines
// ---------------------------------------------------------------------------

int32_t ae_gpu_metal_compute_pipeline_create(
    uint64_t device,
    uint64_t library,
    const uint8_t *entry_point,
    size_t entry_len,
    uint64_t *out_pipeline
) {
    ae_clear_error();
    if (out_pipeline == NULL) {
        ae_set_error_text("Metal compute pipeline output pointer is null");
        return 1;
    }
    *out_pipeline = 0;
    ae_metal_device *handle = (ae_metal_device *)ae_obj(device);
    void *lib = ae_obj(library);
    if (handle == NULL || handle->device == NULL) {
        ae_set_error_text("Metal device handle is invalid");
        return 1;
    }
    if (lib == NULL) {
        ae_set_error_text("Metal shader library handle is invalid");
        return 1;
    }
    if (entry_point == NULL && entry_len != 0) {
        ae_set_error_text("Metal entry point pointer is null");
        return 1;
    }
    ae_pool pool;
    ae_pool_begin(&pool);
    void *name = ae_make_nsstring(entry_point, entry_len);
    if (name == NULL) {
        ae_pool_end(&pool);
        ae_set_error_text("failed to allocate NSString for Metal entry point");
        return 1;
    }
    void *function = ae_send_id1_id(lib, "newFunctionWithName:", name);
    ae_release(name);
    if (function == NULL) {
        ae_metal_error_name("Metal shader entry point", entry_point, entry_len);
        ae_pool_end(&pool);
        return 1;
    }
    void *error = NULL;
    void *pipeline = ae_send_new_pipeline_with_error(
        handle->device,
        "newComputePipelineStateWithFunction:error:",
        function,
        &error
    );
    ae_release(function);
    if (pipeline == NULL) {
        ae_set_metal_error("Metal compute pipeline creation failed", error);
        ae_pool_end(&pool);
        return 1;
    }
    *out_pipeline = ae_u64(pipeline);
    ae_pool_end(&pool);
    return 0;
}

void ae_gpu_metal_compute_pipeline_release(uint64_t pipeline) {
    ae_clear_error();
    ae_release(ae_obj(pipeline));
}

// ---------------------------------------------------------------------------
// Render pipelines
// ---------------------------------------------------------------------------

static void vertex_attribute_layout(uint64_t data_type, uint64_t *format, uint64_t *size, uint64_t *align) {
    // `MTLDataType` to `(MTLVertexFormat, byte size, component alignment)`.
    *format = 0;
    *size = 0;
    *align = 0;
    switch (data_type) {
        case 3: *format = 28; *size = 4; *align = 4; break;
        case 4: *format = 29; *size = 8; *align = 4; break;
        case 5: *format = 30; *size = 12; *align = 4; break;
        case 6: *format = 31; *size = 16; *align = 4; break;
        case 16: *format = 53; *size = 2; *align = 2; break;
        case 17: *format = 25; *size = 4; *align = 2; break;
        case 18: *format = 26; *size = 6; *align = 2; break;
        case 19: *format = 27; *size = 8; *align = 2; break;
        case 29: *format = 32; *size = 4; *align = 4; break;
        case 30: *format = 33; *size = 8; *align = 4; break;
        case 31: *format = 34; *size = 12; *align = 4; break;
        case 32: *format = 35; *size = 16; *align = 4; break;
        case 33: *format = 36; *size = 4; *align = 4; break;
        case 34: *format = 37; *size = 8; *align = 4; break;
        case 35: *format = 38; *size = 12; *align = 4; break;
        case 36: *format = 39; *size = 16; *align = 4; break;
        case 37: *format = 50; *size = 2; *align = 2; break;
        case 38: *format = 16; *size = 4; *align = 2; break;
        case 39: *format = 17; *size = 6; *align = 2; break;
        case 40: *format = 18; *size = 8; *align = 2; break;
        case 41: *format = 49; *size = 2; *align = 2; break;
        case 42: *format = 13; *size = 4; *align = 2; break;
        case 43: *format = 14; *size = 6; *align = 2; break;
        case 44: *format = 15; *size = 8; *align = 2; break;
        case 45: *format = 46; *size = 1; *align = 1; break;
        case 46: *format = 4; *size = 2; *align = 1; break;
        case 47: *format = 5; *size = 3; *align = 1; break;
        case 48: *format = 6; *size = 4; *align = 1; break;
        case 49: *format = 45; *size = 1; *align = 1; break;
        case 50: *format = 1; *size = 2; *align = 1; break;
        case 51: *format = 2; *size = 3; *align = 1; break;
        case 52: *format = 3; *size = 4; *align = 1; break;
        default: break;
    }
}

static uint64_t next_multiple_of(uint64_t value, uint64_t align) {
    uint64_t rem = value % align;
    if (rem == 0) {
        return value;
    }
    return value + (align - rem);
}

typedef struct {
    uint64_t index;
    uint64_t format;
    uint64_t offset;
} ae_packed_attribute;

static int32_t pack_stage_in_attributes(
    const uint64_t *indices,
    const uint64_t *types,
    size_t count,
    ae_packed_attribute *out_attributes,
    size_t *out_count,
    uint64_t *out_stride
) {
    if (count == 0) {
        ae_set_error_text("Metal stage-in packing received no attributes");
        return 1;
    }
    if (count > 31) {
        char message[128];
        snprintf(message, sizeof(message), "Metal vertex function has %lu attributes; the limit is 31", (unsigned long)count);
        ae_set_error_text(message);
        return 1;
    }
    // Insertion sort by attribute index, matching the Rust `sort_by_key`.
    uint64_t sorted_index[31];
    uint64_t sorted_type[31];
    for (size_t i = 0; i < count; i++) {
        sorted_index[i] = indices[i];
        sorted_type[i] = types[i];
    }
    for (size_t i = 1; i < count; i++) {
        uint64_t ki = sorted_index[i];
        uint64_t kt = sorted_type[i];
        size_t j = i;
        while (j > 0 && sorted_index[j - 1] > ki) {
            sorted_index[j] = sorted_index[j - 1];
            sorted_type[j] = sorted_type[j - 1];
            j--;
        }
        sorted_index[j] = ki;
        sorted_type[j] = kt;
    }
    uint64_t cursor = 0;
    uint8_t have_previous = 0;
    uint64_t previous_index = 0;
    for (size_t i = 0; i < count; i++) {
        uint64_t index = sorted_index[i];
        uint64_t data_type = sorted_type[i];
        if (have_previous && previous_index == index) {
            char message[128];
            snprintf(message, sizeof(message), "Metal vertex function repeats attribute index %lu", (unsigned long)index);
            ae_set_error_text(message);
            return 1;
        }
        have_previous = 1;
        previous_index = index;
        if (index > 30) {
            char message[128];
            snprintf(message, sizeof(message), "Metal vertex attribute index %lu exceeds 30", (unsigned long)index);
            ae_set_error_text(message);
            return 1;
        }
        uint64_t format = 0;
        uint64_t size = 0;
        uint64_t align = 0;
        vertex_attribute_layout(data_type, &format, &size, &align);
        if (format == 0) {
            char message[128];
            snprintf(message, sizeof(message), "Metal vertex attribute data type %lu has no vertex format", (unsigned long)data_type);
            ae_set_error_text(message);
            return 1;
        }
        uint64_t offset = next_multiple_of(cursor, align);
        cursor = offset + size;
        out_attributes[i].index = index;
        out_attributes[i].format = format;
        out_attributes[i].offset = offset;
    }
    uint64_t stride = next_multiple_of(cursor, 4);
    if (stride == 0) {
        ae_set_error_text("Metal vertex layout stride is zero");
        return 1;
    }
    *out_count = count;
    *out_stride = stride;
    return 0;
}

static int32_t attach_stage_in_vertex_descriptor(void *pipeline_descriptor, void *vertex_function) {
    void *reflected = ae_send_id0(vertex_function, "vertexAttributes");
    if (reflected == NULL) {
        return 0;
    }
    uint64_t count = ae_send_usize0(reflected, "count");
    if (count == 0) {
        return 0;
    }
    if (count > 31) {
        char message[128];
        snprintf(message, sizeof(message), "Metal vertex function reported %lu attributes; the limit is 31", (unsigned long)count);
        ae_set_error_text(message);
        return 1;
    }
    uint64_t active_index[31];
    uint64_t active_type[31];
    size_t active_count = 0;
    for (uint64_t slot = 0; slot < count; slot++) {
        void *attribute = ae_send_id1_usize(reflected, "objectAtIndex:", slot);
        if (attribute == NULL) {
            ae_set_error_text("Metal vertexAttributes objectAtIndex: returned null");
            return 1;
        }
        if ((ae_send_usize0(attribute, "isActive") & 1) == 0) {
            continue;
        }
        active_index[active_count] = ae_send_usize0(attribute, "attributeIndex");
        active_type[active_count] = ae_send_usize0(attribute, "attributeType");
        active_count++;
    }
    if (active_count == 0) {
        return 0;
    }
    ae_packed_attribute attributes[31];
    size_t attribute_count = 0;
    uint64_t stride = 0;
    if (pack_stage_in_attributes(active_index, active_type, active_count, attributes, &attribute_count, &stride) != 0) {
        return 1;
    }
    void *vertex_class = ae_class("MTLVertexDescriptor");
    if (vertex_class == NULL) {
        ae_set_error_text("Objective-C class MTLVertexDescriptor not found");
        return 1;
    }
    void *vertex_descriptor = ae_send_id0(vertex_class, "vertexDescriptor");
    if (vertex_descriptor == NULL) {
        ae_set_error_text("MTLVertexDescriptor vertexDescriptor returned null");
        return 1;
    }
    void *descriptor_attributes = ae_send_id0(vertex_descriptor, "attributes");
    void *descriptor_layouts = ae_send_id0(vertex_descriptor, "layouts");
    if (descriptor_attributes == NULL || descriptor_layouts == NULL) {
        ae_set_error_text("MTLVertexDescriptor attributes or layouts returned null");
        return 1;
    }
    for (size_t i = 0; i < attribute_count; i++) {
        void *descriptor = ae_send_id1_usize(descriptor_attributes, "objectAtIndexedSubscript:", attributes[i].index);
        if (descriptor == NULL) {
            char message[128];
            snprintf(message, sizeof(message), "Metal vertex attribute %lu descriptor returned null", (unsigned long)attributes[i].index);
            ae_set_error_text(message);
            return 1;
        }
        ae_send_void1_usize(descriptor, "setFormat:", attributes[i].format);
        ae_send_void1_usize(descriptor, "setOffset:", attributes[i].offset);
        ae_send_void1_usize(descriptor, "setBufferIndex:", 0);
    }
    void *buffer_layout = ae_send_id1_usize(descriptor_layouts, "objectAtIndexedSubscript:", 0);
    if (buffer_layout == NULL) {
        ae_set_error_text("Metal vertex buffer layout 0 returned null");
        return 1;
    }
    ae_send_void1_usize(buffer_layout, "setStride:", stride);
    ae_send_void1_usize(buffer_layout, "setStepFunction:", AE_VERTEX_STEP_FUNCTION_PER_VERTEX);
    ae_send_void1_id(pipeline_descriptor, "setVertexDescriptor:", vertex_descriptor);
    return 0;
}

int32_t ae_gpu_metal_render_pipeline_create(
    uint64_t device,
    uint64_t library,
    const uint8_t *vertex_name,
    size_t vertex_len,
    const uint8_t *fragment_name,
    size_t fragment_len,
    uint32_t pixel_format,
    uint64_t *out_pipeline
) {
    ae_clear_error();
    if (out_pipeline == NULL) {
        ae_set_error_text("Metal render pipeline output pointer is null");
        return 1;
    }
    *out_pipeline = 0;
    ae_metal_device *handle = (ae_metal_device *)ae_obj(device);
    void *lib = ae_obj(library);
    if (handle == NULL || handle->device == NULL) {
        ae_set_error_text("Metal device handle is invalid");
        return 1;
    }
    if (lib == NULL) {
        ae_set_error_text("Metal shader library handle is invalid");
        return 1;
    }
    if ((vertex_name == NULL && vertex_len != 0) || (fragment_name == NULL && fragment_len != 0)) {
        ae_set_error_text("Metal entry point pointer is null");
        return 1;
    }
    ae_pool pool;
    ae_pool_begin(&pool);
    void *vertex_string = ae_make_nsstring(vertex_name, vertex_len);
    if (vertex_string == NULL) {
        ae_pool_end(&pool);
        ae_set_error_text("failed to allocate NSString for Metal vertex entry point");
        return 1;
    }
    void *vertex_function = ae_send_id1_id(lib, "newFunctionWithName:", vertex_string);
    ae_release(vertex_string);
    if (vertex_function == NULL) {
        ae_metal_error_name("Metal shader entry point", vertex_name, vertex_len);
        ae_pool_end(&pool);
        return 1;
    }
    void *fragment_string = ae_make_nsstring(fragment_name, fragment_len);
    if (fragment_string == NULL) {
        ae_release(vertex_function);
        ae_pool_end(&pool);
        ae_set_error_text("failed to allocate NSString for Metal fragment entry point");
        return 1;
    }
    void *fragment_function = ae_send_id1_id(lib, "newFunctionWithName:", fragment_string);
    ae_release(fragment_string);
    if (fragment_function == NULL) {
        ae_release(vertex_function);
        ae_metal_error_name("Metal shader entry point", fragment_name, fragment_len);
        ae_pool_end(&pool);
        return 1;
    }
    void *descriptor_class = ae_class("MTLRenderPipelineDescriptor");
    if (descriptor_class == NULL) {
        ae_release(fragment_function);
        ae_release(vertex_function);
        ae_pool_end(&pool);
        ae_set_error_text("Objective-C class MTLRenderPipelineDescriptor not found");
        return 1;
    }
    void *alloc = ae_send_id0(descriptor_class, "alloc");
    if (alloc == NULL) {
        ae_release(fragment_function);
        ae_release(vertex_function);
        ae_pool_end(&pool);
        ae_set_error_text("MTLRenderPipelineDescriptor alloc returned null");
        return 1;
    }
    void *descriptor = ae_send_id0(alloc, "init");
    if (descriptor == NULL) {
        ae_release(fragment_function);
        ae_release(vertex_function);
        ae_pool_end(&pool);
        ae_set_error_text("MTLRenderPipelineDescriptor init returned null");
        return 1;
    }
    ae_send_void1_id(descriptor, "setVertexFunction:", vertex_function);
    ae_send_void1_id(descriptor, "setFragmentFunction:", fragment_function);
    void *attachments = ae_send_id0(descriptor, "colorAttachments");
    if (attachments == NULL) {
        ae_release(descriptor);
        ae_release(fragment_function);
        ae_release(vertex_function);
        ae_pool_end(&pool);
        ae_set_error_text("MTLRenderPipelineDescriptor colorAttachments returned null");
        return 1;
    }
    void *attachment = ae_send_id1_usize(attachments, "objectAtIndexedSubscript:", 0);
    if (attachment == NULL) {
        ae_release(descriptor);
        ae_release(fragment_function);
        ae_release(vertex_function);
        ae_pool_end(&pool);
        ae_set_error_text("Metal render pipeline color attachment 0 returned null");
        return 1;
    }
    ae_send_void1_usize(attachment, "setPixelFormat:", (uint64_t)pixel_format);
    ae_send_void1_bool(attachment, "setBlendingEnabled:", 1);
    ae_send_void1_usize(attachment, "setSourceRGBBlendFactor:", AE_BLEND_FACTOR_ONE);
    ae_send_void1_usize(attachment, "setDestinationRGBBlendFactor:", AE_BLEND_FACTOR_ONE_MINUS_SOURCE_ALPHA);
    ae_send_void1_usize(attachment, "setSourceAlphaBlendFactor:", AE_BLEND_FACTOR_ONE);
    ae_send_void1_usize(attachment, "setDestinationAlphaBlendFactor:", AE_BLEND_FACTOR_ONE_MINUS_SOURCE_ALPHA);
    if (attach_stage_in_vertex_descriptor(descriptor, vertex_function) != 0) {
        ae_release(descriptor);
        ae_release(fragment_function);
        ae_release(vertex_function);
        ae_pool_end(&pool);
        return 1;
    }
    void *error = NULL;
    void *pipeline = ae_send_new_pipeline_with_error(
        handle->device,
        "newRenderPipelineStateWithDescriptor:error:",
        descriptor,
        &error
    );
    ae_release(descriptor);
    ae_release(fragment_function);
    ae_release(vertex_function);
    if (pipeline == NULL) {
        ae_set_metal_error("Metal render pipeline creation failed", error);
        ae_pool_end(&pool);
        return 1;
    }
    *out_pipeline = ae_u64(pipeline);
    ae_pool_end(&pool);
    return 0;
}

void ae_gpu_metal_render_pipeline_release(uint64_t pipeline) {
    ae_clear_error();
    ae_release(ae_obj(pipeline));
}

// ---------------------------------------------------------------------------
// Buffers
// ---------------------------------------------------------------------------

int32_t ae_gpu_metal_buffer_create(uint64_t device, uint64_t len, uint64_t *out_buffer) {
    ae_clear_error();
    if (out_buffer == NULL) {
        ae_set_error_text("Metal buffer output pointer is null");
        return 1;
    }
    *out_buffer = 0;
    ae_metal_device *handle = (ae_metal_device *)ae_obj(device);
    if (handle == NULL || handle->device == NULL) {
        ae_set_error_text("Metal device handle is invalid");
        return 1;
    }
    void *buffer = ae_send_id2_usize_usize(
        handle->device,
        "newBufferWithLength:options:",
        len,
        AE_RESOURCE_STORAGE_MODE_SHARED
    );
    if (buffer == NULL) {
        ae_set_error_text("Metal returned null for Metal buffer");
        return 1;
    }
    *out_buffer = ae_u64(buffer);
    return 0;
}

int32_t ae_gpu_metal_buffer_create_with_bytes(
    uint64_t device,
    const uint8_t *bytes,
    size_t len,
    uint64_t *out_buffer
) {
    ae_clear_error();
    if (out_buffer == NULL) {
        ae_set_error_text("Metal buffer output pointer is null");
        return 1;
    }
    *out_buffer = 0;
    ae_metal_device *handle = (ae_metal_device *)ae_obj(device);
    if (handle == NULL || handle->device == NULL) {
        ae_set_error_text("Metal device handle is invalid");
        return 1;
    }
    if (bytes == NULL && len != 0) {
        ae_set_error_text("Metal buffer bytes pointer is null");
        return 1;
    }
    void *buffer = ae_send_new_buffer_with_bytes(
        handle->device,
        "newBufferWithBytes:length:options:",
        bytes,
        (uint64_t)len,
        AE_RESOURCE_STORAGE_MODE_SHARED
    );
    if (buffer == NULL) {
        ae_set_error_text("Metal returned null for Metal initialized buffer");
        return 1;
    }
    *out_buffer = ae_u64(buffer);
    return 0;
}

void ae_gpu_metal_buffer_release(uint64_t buffer) {
    ae_clear_error();
    ae_release(ae_obj(buffer));
}

int32_t ae_gpu_metal_buffer_write(
    uint64_t buffer,
    uint64_t offset,
    const uint8_t *bytes,
    size_t len
) {
    ae_clear_error();
    void *object = ae_obj(buffer);
    if (object == NULL) {
        ae_set_error_text("Metal buffer handle is invalid");
        return 1;
    }
    if (bytes == NULL && len != 0) {
        ae_set_error_text("Metal buffer write pointer is null");
        return 1;
    }
    uint64_t capacity = ae_send_usize0(object, "length");
    if (offset > capacity || (uint64_t)len > capacity - offset) {
        ae_set_error_text("Metal buffer write range exceeds allocation");
        return 1;
    }
    if (len == 0) {
        return 0;
    }
    void *contents = ae_send_mut_ptr0(object, "contents");
    if (contents == NULL) {
        ae_set_error_text("MTLBuffer contents returned null for write");
        return 1;
    }
    memcpy((uint8_t *)contents + offset, bytes, len);
    return 0;
}

int32_t ae_gpu_metal_buffer_read(
    uint64_t buffer,
    uint64_t offset,
    uint8_t *out,
    size_t out_len
) {
    ae_clear_error();
    void *object = ae_obj(buffer);
    if (object == NULL) {
        ae_set_error_text("Metal buffer handle is invalid");
        return 1;
    }
    if (out == NULL && out_len != 0) {
        ae_set_error_text("Metal buffer read output pointer is null");
        return 1;
    }
    uint64_t capacity = ae_send_usize0(object, "length");
    if (offset > capacity || (uint64_t)out_len > capacity - offset) {
        ae_set_error_text("Metal buffer read range exceeds allocation");
        return 1;
    }
    if (out_len == 0) {
        return 0;
    }
    void *contents = ae_send_mut_ptr0(object, "contents");
    if (contents == NULL) {
        ae_set_error_text("MTLBuffer contents returned null for read");
        return 1;
    }
    memcpy(out, (const uint8_t *)contents + offset, out_len);
    return 0;
}

// ---------------------------------------------------------------------------
// Textures
// ---------------------------------------------------------------------------

static uint64_t pixel_bytes(uint32_t pixel_format) {
    switch (pixel_format) {
        case AE_PIXEL_FORMAT_RGBA8_UNORM:
        case AE_PIXEL_FORMAT_RGBA8_UNORM_SRGB:
        case AE_PIXEL_FORMAT_BGRA8_UNORM:
            return 4;
        case AE_PIXEL_FORMAT_RGBA16_FLOAT:
            return 8;
        case AE_PIXEL_FORMAT_RGBA32_FLOAT:
            return 16;
        default:
            return 0;
    }
}

int32_t ae_gpu_metal_texture_create(
    uint64_t device,
    uint64_t width,
    uint64_t height,
    uint32_t pixel_format,
    uint32_t usage_bits,
    uint64_t *out_texture
) {
    ae_clear_error();
    if (out_texture == NULL) {
        ae_set_error_text("Metal texture output pointer is null");
        return 1;
    }
    *out_texture = 0;
    ae_metal_device *handle = (ae_metal_device *)ae_obj(device);
    if (handle == NULL || handle->device == NULL) {
        ae_set_error_text("Metal device handle is invalid");
        return 1;
    }
    if (pixel_bytes(pixel_format) == 0) {
        ae_set_error_text("Metal texture pixel format is invalid");
        return 1;
    }
    ae_pool pool;
    ae_pool_begin(&pool);
    void *descriptor_class = ae_class("MTLTextureDescriptor");
    if (descriptor_class == NULL) {
        ae_pool_end(&pool);
        ae_set_error_text("Objective-C class MTLTextureDescriptor not found");
        return 1;
    }
    void *descriptor = ae_send_texture2d_descriptor(
        descriptor_class,
        "texture2DDescriptorWithPixelFormat:width:height:mipmapped:",
        (uint64_t)pixel_format,
        width,
        height,
        0
    );
    if (descriptor == NULL) {
        ae_pool_end(&pool);
        ae_set_error_text("MTLTextureDescriptor texture2DDescriptor returned null");
        return 1;
    }
    ae_send_void1_usize(descriptor, "setUsage:", (uint64_t)usage_bits);
    ae_send_void1_usize(descriptor, "setStorageMode:", AE_RESOURCE_STORAGE_MODE_SHARED);
    void *texture = ae_send_id1_id(handle->device, "newTextureWithDescriptor:", descriptor);
    if (texture == NULL) {
        ae_pool_end(&pool);
        ae_set_error_text("Metal returned null for Metal texture");
        return 1;
    }
    *out_texture = ae_u64(texture);
    ae_pool_end(&pool);
    return 0;
}

void ae_gpu_metal_texture_release(uint64_t texture) {
    ae_clear_error();
    ae_release(ae_obj(texture));
}

static int32_t texture_dimensions(
    uint64_t width,
    uint64_t height,
    uint32_t pixel_format,
    size_t *out_row_bytes,
    size_t *out_total_bytes
) {
    uint64_t bpp = pixel_bytes(pixel_format);
    if (bpp == 0) {
        ae_set_error_text("Metal texture pixel format is invalid");
        return 1;
    }
    if (width != 0 && width > UINT64_MAX / bpp) {
        ae_set_error_text("texture row byte size overflows usize");
        return 1;
    }
    uint64_t row_bytes = width * bpp;
    if (height != 0 && row_bytes > UINT64_MAX / height) {
        ae_set_error_text("texture byte size overflows usize");
        return 1;
    }
    uint64_t total = row_bytes * height;
    if (row_bytes > (uint64_t)SIZE_MAX || total > (uint64_t)SIZE_MAX) {
        ae_set_error_text("texture byte size overflows usize");
        return 1;
    }
    *out_row_bytes = (size_t)row_bytes;
    *out_total_bytes = (size_t)total;
    return 0;
}

int32_t ae_gpu_metal_texture_write(
    uint64_t texture,
    uint64_t width,
    uint64_t height,
    uint32_t pixel_format,
    const uint8_t *bytes,
    size_t len
) {
    ae_clear_error();
    void *object = ae_obj(texture);
    if (object == NULL) {
        ae_set_error_text("Metal texture handle is invalid");
        return 1;
    }
    size_t row_bytes = 0;
    size_t total = 0;
    if (texture_dimensions(width, height, pixel_format, &row_bytes, &total) != 0) {
        return 1;
    }
    if (len != total) {
        ae_set_error_text("Metal texture upload length does not match texture dimensions");
        return 1;
    }
    if (bytes == NULL && len != 0) {
        ae_set_error_text("Metal texture upload pointer is null");
        return 1;
    }
    ae_mtl_region region;
    region.origin.x = 0;
    region.origin.y = 0;
    region.origin.z = 0;
    region.size.width = width;
    region.size.height = height;
    region.size.depth = 1;
    ae_send_replace_region(
        object,
        "replaceRegion:mipmapLevel:withBytes:bytesPerRow:",
        region,
        0,
        bytes,
        (uint64_t)row_bytes
    );
    return 0;
}

int32_t ae_gpu_metal_texture_read(
    uint64_t texture,
    uint64_t width,
    uint64_t height,
    uint32_t pixel_format,
    uint8_t *out,
    size_t out_len
) {
    ae_clear_error();
    void *object = ae_obj(texture);
    if (object == NULL) {
        ae_set_error_text("Metal texture handle is invalid");
        return 1;
    }
    size_t row_bytes = 0;
    size_t total = 0;
    if (texture_dimensions(width, height, pixel_format, &row_bytes, &total) != 0) {
        return 1;
    }
    if (out_len != total) {
        ae_set_error_text("Metal texture readback length does not match texture dimensions");
        return 1;
    }
    if (out == NULL && out_len != 0) {
        ae_set_error_text("Metal texture readback pointer is null");
        return 1;
    }
    ae_mtl_region region;
    region.origin.x = 0;
    region.origin.y = 0;
    region.origin.z = 0;
    region.size.width = width;
    region.size.height = height;
    region.size.depth = 1;
    ae_send_get_bytes(
        object,
        "getBytes:bytesPerRow:fromRegion:mipmapLevel:",
        out,
        (uint64_t)row_bytes,
        region,
        0
    );
    return 0;
}

// ---------------------------------------------------------------------------
// Command submission
// ---------------------------------------------------------------------------

static int32_t finish_command_buffer(void *command_buffer, void *encoder) {
    ae_send_void0(encoder, "endEncoding");
    ae_send_void0(command_buffer, "commit");
    ae_send_void0(command_buffer, "waitUntilCompleted");
    uint64_t status = ae_send_usize0(command_buffer, "status");
    if (status != AE_COMMAND_BUFFER_STATUS_COMPLETED) {
        char message[160];
        snprintf(message, sizeof(message), "Metal command buffer completed with error status %lu", (unsigned long)status);
        ae_set_error_text(message);
        return 1;
    }
    return 0;
}

int32_t ae_gpu_metal_execute_compute(
    uint64_t device,
    uint64_t pipeline,
    const uint64_t *buffers,
    size_t buffers_len,
    const uint64_t *offsets,
    size_t offsets_len,
    const uint32_t *indices,
    size_t indices_len,
    uint64_t grid_width,
    uint64_t grid_height,
    uint64_t grid_depth,
    uint64_t group_width,
    uint64_t group_height,
    uint64_t group_depth
) {
    ae_clear_error();
    ae_metal_device *handle = (ae_metal_device *)ae_obj(device);
    void *pipeline_state = ae_obj(pipeline);
    if (handle == NULL || handle->queue == NULL) {
        ae_set_error_text("Metal device handle is invalid");
        return 1;
    }
    if (pipeline_state == NULL) {
        ae_set_error_text("Metal compute pipeline handle is invalid");
        return 1;
    }
    if (buffers_len != offsets_len || buffers_len != indices_len) {
        ae_set_error_text("Metal compute binding arrays differ in length");
        return 1;
    }
    if (buffers_len != 0 && (buffers == NULL || offsets == NULL || indices == NULL)) {
        ae_set_error_text("Metal compute binding pointer is null");
        return 1;
    }
    ae_pool pool;
    ae_pool_begin(&pool);
    void *command_buffer = ae_send_id0(handle->queue, "commandBuffer");
    if (command_buffer == NULL) {
        ae_pool_end(&pool);
        ae_set_error_text("MTLCommandQueue commandBuffer returned null");
        return 1;
    }
    void *encoder = ae_send_id0(command_buffer, "computeCommandEncoder");
    if (encoder == NULL) {
        ae_pool_end(&pool);
        ae_set_error_text("MTLCommandBuffer computeCommandEncoder returned null");
        return 1;
    }
    ae_send_void1_id(encoder, "setComputePipelineState:", pipeline_state);
    for (size_t i = 0; i < buffers_len; i++) {
        void *buffer = ae_obj(buffers[i]);
        if (buffer == NULL) {
            ae_pool_end(&pool);
            ae_set_error_text("Metal compute buffer handle is invalid");
            return 1;
        }
        ae_send_void3_id_usize_usize(
            encoder,
            "setBuffer:offset:atIndex:",
            buffer,
            offsets[i],
            (uint64_t)indices[i]
        );
    }
    ae_mtl_size grid;
    grid.width = grid_width;
    grid.height = grid_height;
    grid.depth = grid_depth;
    ae_mtl_size group;
    group.width = group_width;
    group.height = group_height;
    group.depth = group_depth;
    ae_send_dispatch(encoder, "dispatchThreads:threadsPerThreadgroup:", grid, group);
    int32_t result = finish_command_buffer(command_buffer, encoder);
    ae_pool_end(&pool);
    return result;
}

int32_t ae_gpu_metal_execute_render_pass(
    uint64_t device,
    uint64_t pipeline,
    uint64_t target,
    uint32_t has_clear,
    double clear_red,
    double clear_green,
    double clear_blue,
    double clear_alpha,
    const uint64_t *buffers,
    size_t buffers_len,
    const uint64_t *offsets,
    size_t offsets_len,
    const uint32_t *indices,
    size_t indices_len,
    uint32_t topology,
    uint32_t first_vertex,
    uint32_t vertex_count,
    uint32_t instance_count
) {
    ae_clear_error();
    ae_metal_device *handle = (ae_metal_device *)ae_obj(device);
    void *pipeline_state = ae_obj(pipeline);
    void *target_texture = ae_obj(target);
    if (handle == NULL || handle->queue == NULL) {
        ae_set_error_text("Metal device handle is invalid");
        return 1;
    }
    if (pipeline_state == NULL) {
        ae_set_error_text("Metal render pipeline handle is invalid");
        return 1;
    }
    if (target_texture == NULL) {
        ae_set_error_text("Metal render target handle is invalid");
        return 1;
    }
    if (buffers_len != offsets_len || buffers_len != indices_len) {
        ae_set_error_text("Metal vertex binding arrays differ in length");
        return 1;
    }
    if (buffers_len != 0 && (buffers == NULL || offsets == NULL || indices == NULL)) {
        ae_set_error_text("Metal vertex binding pointer is null");
        return 1;
    }
    ae_pool pool;
    ae_pool_begin(&pool);
    void *pass_class = ae_class("MTLRenderPassDescriptor");
    if (pass_class == NULL) {
        ae_pool_end(&pool);
        ae_set_error_text("Objective-C class MTLRenderPassDescriptor not found");
        return 1;
    }
    void *pass_descriptor = ae_send_id0(pass_class, "renderPassDescriptor");
    if (pass_descriptor == NULL) {
        ae_pool_end(&pool);
        ae_set_error_text("MTLRenderPassDescriptor renderPassDescriptor returned null");
        return 1;
    }
    void *attachments = ae_send_id0(pass_descriptor, "colorAttachments");
    if (attachments == NULL) {
        ae_pool_end(&pool);
        ae_set_error_text("MTLRenderPassDescriptor colorAttachments returned null");
        return 1;
    }
    void *attachment = ae_send_id1_usize(attachments, "objectAtIndexedSubscript:", 0);
    if (attachment == NULL) {
        ae_pool_end(&pool);
        ae_set_error_text("Metal render pass color attachment 0 returned null");
        return 1;
    }
    ae_send_void1_id(attachment, "setTexture:", target_texture);
    ae_send_void1_usize(
        attachment,
        "setLoadAction:",
        has_clear != 0 ? AE_LOAD_ACTION_CLEAR : AE_LOAD_ACTION_LOAD
    );
    ae_send_void1_usize(attachment, "setStoreAction:", AE_STORE_ACTION_STORE);
    if (has_clear != 0) {
        ae_mtl_clear_color color;
        color.red = clear_red;
        color.green = clear_green;
        color.blue = clear_blue;
        color.alpha = clear_alpha;
        ae_send_void1_clear_color(attachment, "setClearColor:", color);
    }
    void *command_buffer = ae_send_id0(handle->queue, "commandBuffer");
    if (command_buffer == NULL) {
        ae_pool_end(&pool);
        ae_set_error_text("MTLCommandQueue commandBuffer returned null");
        return 1;
    }
    void *encoder = ae_send_id1_id(
        command_buffer,
        "renderCommandEncoderWithDescriptor:",
        pass_descriptor
    );
    if (encoder == NULL) {
        ae_pool_end(&pool);
        ae_set_error_text("MTLCommandBuffer renderCommandEncoderWithDescriptor returned null");
        return 1;
    }
    ae_send_void1_id(encoder, "setRenderPipelineState:", pipeline_state);
    for (size_t i = 0; i < buffers_len; i++) {
        void *buffer = ae_obj(buffers[i]);
        if (buffer == NULL) {
            ae_pool_end(&pool);
            ae_set_error_text("Metal vertex buffer handle is invalid");
            return 1;
        }
        ae_send_void3_id_usize_usize(
            encoder,
            "setVertexBuffer:offset:atIndex:",
            buffer,
            offsets[i],
            (uint64_t)indices[i]
        );
    }
    uint64_t primitive = topology == 0
        ? AE_PRIMITIVE_TYPE_TRIANGLE
        : AE_PRIMITIVE_TYPE_TRIANGLE_STRIP;
    ae_send_void4_usize(
        encoder,
        "drawPrimitives:vertexStart:vertexCount:instanceCount:",
        primitive,
        (uint64_t)first_vertex,
        (uint64_t)vertex_count,
        (uint64_t)instance_count
    );
    int32_t result = finish_command_buffer(command_buffer, encoder);
    ae_pool_end(&pool);
    return result;
}

// ---------------------------------------------------------------------------
// IOSurface-backed shared surfaces and MTLSharedEvent timeline fences
// ---------------------------------------------------------------------------

static int32_t shared_surface_fourcc(uint32_t pixel_format, int32_t *out_fourcc) {
    switch (pixel_format) {
        case AE_PIXEL_FORMAT_BGRA8_UNORM:
            *out_fourcc = 0x42475241; // 'BGRA'
            return 0;
        case AE_PIXEL_FORMAT_RGBA8_UNORM:
        case AE_PIXEL_FORMAT_RGBA8_UNORM_SRGB:
            *out_fourcc = 0x52474241; // 'RGBA'
            return 0;
        case AE_PIXEL_FORMAT_RGBA16_FLOAT:
            *out_fourcc = 0x52476841; // 'RGhA'
            return 0;
        case AE_PIXEL_FORMAT_RGBA32_FLOAT:
            ae_set_error_text("IOSurface does not define an RGBA32Float fourcc");
            return 2;
        default:
            ae_set_error_text("IOSurface pixel format is invalid");
            return 2;
    }
}

static int32_t shared_surface_validate_desc(
    uint32_t width,
    uint32_t height,
    uint32_t pixel_format,
    uint64_t bytes_per_row
) {
    if (width == 0 || height == 0) {
        ae_set_error_text("texture dimensions must be non-zero");
        return 2;
    }
    if (width > 0x7fffffffu) {
        ae_set_error_text("IOSurface width exceeds i32::MAX");
        return 2;
    }
    if (height > 0x7fffffffu) {
        ae_set_error_text("IOSurface height exceeds i32::MAX");
        return 2;
    }
    uint64_t bpp = pixel_bytes(pixel_format);
    if (bpp == 0) {
        ae_set_error_text("IOSurface pixel format is invalid");
        return 2;
    }
    int32_t fourcc = 0;
    int32_t fourcc_rc = shared_surface_fourcc(pixel_format, &fourcc);
    if (fourcc_rc != 0) {
        return fourcc_rc;
    }
    (void)fourcc;
    uint64_t min_stride = (uint64_t)width * bpp;
    if (bytes_per_row < min_stride) {
        char message[160];
        snprintf(
            message,
            sizeof(message),
            "shared surface stride %llu is smaller than minimum %llu",
            (unsigned long long)bytes_per_row,
            (unsigned long long)min_stride
        );
        ae_set_error_text(message);
        return 2;
    }
    if (bytes_per_row > UINT64_MAX / (uint64_t)height) {
        ae_set_error_text("shared surface byte size overflows usize");
        return 2;
    }
    uint64_t alloc = bytes_per_row * (uint64_t)height;
    uint64_t packed_total = min_stride * (uint64_t)height;
    if (alloc < packed_total) {
        ae_set_error_text("shared surface byte size underflows packed texture size");
        return 2;
    }
    return 0;
}

static int32_t wrap_iosurface(
    ae_metal_device *device,
    IOSurfaceRef iosurface,
    uint32_t width,
    uint32_t height,
    uint32_t pixel_format,
    uint32_t usage_bits,
    uint64_t *out_surface
) {
    ae_pool pool;
    ae_pool_begin(&pool);
    uint32_t surface_id = IOSurfaceGetID(iosurface);
    if (surface_id == 0) {
        CFRelease(iosurface);
        ae_pool_end(&pool);
        ae_set_error_text("IOSurfaceGetID returned 0");
        return 1;
    }
    uint64_t bytes_per_row = (uint64_t)IOSurfaceGetBytesPerRow(iosurface);
    void *texture_class = ae_class("MTLTextureDescriptor");
    if (texture_class == NULL) {
        CFRelease(iosurface);
        ae_pool_end(&pool);
        ae_set_error_text("Objective-C class MTLTextureDescriptor not found");
        return 1;
    }
    void *texture_descriptor = ae_send_texture2d_descriptor(
        texture_class,
        "texture2DDescriptorWithPixelFormat:width:height:mipmapped:",
        (uint64_t)pixel_format,
        (uint64_t)width,
        (uint64_t)height,
        0
    );
    if (texture_descriptor == NULL) {
        CFRelease(iosurface);
        ae_pool_end(&pool);
        ae_set_error_text("MTLTextureDescriptor returned null");
        return 1;
    }
    ae_send_void1_usize(texture_descriptor, "setUsage:", (uint64_t)usage_bits);
    void *texture = ae_send_new_texture_with_iosurface(
        device->device,
        "newTextureWithDescriptor:iosurface:plane:",
        texture_descriptor,
        (void *)iosurface,
        0
    );
    if (texture == NULL) {
        CFRelease(iosurface);
        ae_pool_end(&pool);
        ae_set_error_text("Metal returned null for IOSurface-backed MTLTexture");
        return 1;
    }
    ae_metal_shared_surface *handle = (ae_metal_shared_surface *)calloc(1, sizeof(ae_metal_shared_surface));
    if (handle == NULL) {
        ae_release(texture);
        CFRelease(iosurface);
        ae_pool_end(&pool);
        ae_set_error_text("failed to allocate Metal shared surface handle");
        return 1;
    }
    handle->texture = texture;
    handle->iosurface = iosurface;
    handle->id = surface_id;
    handle->width = width;
    handle->height = height;
    handle->pixel_format = pixel_format;
    handle->bytes_per_row = bytes_per_row;
    *out_surface = ae_u64(handle);
    ae_pool_end(&pool);
    return 0;
}

int32_t ae_gpu_metal_shared_surface_create(
    uint64_t device,
    uint32_t width,
    uint32_t height,
    uint32_t pixel_format,
    uint32_t usage_bits,
    uint64_t bytes_per_row,
    uint64_t *out_surface
) {
    ae_clear_error();
    if (out_surface == NULL) {
        ae_set_error_text("Metal shared surface output pointer is null");
        return 1;
    }
    *out_surface = 0;
    ae_metal_device *handle = (ae_metal_device *)ae_obj(device);
    if (handle == NULL || handle->device == NULL) {
        ae_set_error_text("Metal device handle is invalid");
        return 1;
    }
    int32_t validation = shared_surface_validate_desc(width, height, pixel_format, bytes_per_row);
    if (validation != 0) {
        return validation;
    }
    int32_t fourcc = 0;
    if (shared_surface_fourcc(pixel_format, &fourcc) != 0) {
        return 2;
    }
    uint64_t bpp = pixel_bytes(pixel_format);
    SInt32 v_width_value = (SInt32)width;
    SInt32 v_height_value = (SInt32)height;
    SInt32 v_bpe_value = (SInt32)bpp;
    SInt32 v_format_value = (SInt32)fourcc;
    CFStringRef k_width = CFStringCreateWithCString(kCFAllocatorDefault, "IOSurfaceWidth", kCFStringEncodingUTF8);
    CFStringRef k_height = CFStringCreateWithCString(kCFAllocatorDefault, "IOSurfaceHeight", kCFStringEncodingUTF8);
    CFStringRef k_bpe = CFStringCreateWithCString(kCFAllocatorDefault, "IOSurfaceBytesPerElement", kCFStringEncodingUTF8);
    CFStringRef k_format = CFStringCreateWithCString(kCFAllocatorDefault, "IOSurfacePixelFormat", kCFStringEncodingUTF8);
    CFStringRef k_global = CFStringCreateWithCString(kCFAllocatorDefault, "IOSurfaceIsGlobal", kCFStringEncodingUTF8);
    CFNumberRef v_width = CFNumberCreate(kCFAllocatorDefault, kCFNumberSInt32Type, &v_width_value);
    CFNumberRef v_height = CFNumberCreate(kCFAllocatorDefault, kCFNumberSInt32Type, &v_height_value);
    CFNumberRef v_bpe = CFNumberCreate(kCFAllocatorDefault, kCFNumberSInt32Type, &v_bpe_value);
    CFNumberRef v_format = CFNumberCreate(kCFAllocatorDefault, kCFNumberSInt32Type, &v_format_value);
    if (k_width == NULL || k_height == NULL || k_bpe == NULL || k_format == NULL || k_global == NULL
        || v_width == NULL || v_height == NULL || v_bpe == NULL || v_format == NULL) {
        if (k_width != NULL) CFRelease(k_width);
        if (k_height != NULL) CFRelease(k_height);
        if (k_bpe != NULL) CFRelease(k_bpe);
        if (k_format != NULL) CFRelease(k_format);
        if (k_global != NULL) CFRelease(k_global);
        if (v_width != NULL) CFRelease(v_width);
        if (v_height != NULL) CFRelease(v_height);
        if (v_bpe != NULL) CFRelease(v_bpe);
        if (v_format != NULL) CFRelease(v_format);
        ae_set_error_text("CoreFoundation/IOSurface returned null for IOSurface properties");
        return 1;
    }
    const void *keys[5] = { k_width, k_height, k_bpe, k_format, k_global };
    const void *values[5] = { v_width, v_height, v_bpe, v_format, (const void *)kCFBooleanTrue };
    CFDictionaryRef properties = CFDictionaryCreate(
        kCFAllocatorDefault,
        keys,
        values,
        5,
        &kCFTypeDictionaryKeyCallBacks,
        &kCFTypeDictionaryValueCallBacks
    );
    CFRelease(k_width);
    CFRelease(k_height);
    CFRelease(k_bpe);
    CFRelease(k_format);
    CFRelease(k_global);
    CFRelease(v_width);
    CFRelease(v_height);
    CFRelease(v_bpe);
    CFRelease(v_format);
    if (properties == NULL) {
        ae_set_error_text("CoreFoundation/IOSurface returned null for IOSurface dict");
        return 1;
    }
    IOSurfaceRef iosurface = IOSurfaceCreate(properties);
    CFRelease(properties);
    if (iosurface == NULL) {
        ae_set_error_text("CoreFoundation/IOSurface returned null for IOSurfaceCreate");
        return 1;
    }
    return wrap_iosurface(handle, iosurface, width, height, pixel_format, usage_bits, out_surface);
}

int32_t ae_gpu_metal_shared_surface_import(
    uint64_t device,
    uint32_t iosurface_id,
    uint32_t width,
    uint32_t height,
    uint32_t pixel_format,
    uint32_t usage_bits,
    uint64_t bytes_per_row,
    uint64_t *out_surface
) {
    ae_clear_error();
    if (out_surface == NULL) {
        ae_set_error_text("Metal shared surface output pointer is null");
        return 1;
    }
    *out_surface = 0;
    ae_metal_device *handle = (ae_metal_device *)ae_obj(device);
    if (handle == NULL || handle->device == NULL) {
        ae_set_error_text("Metal device handle is invalid");
        return 1;
    }
    if (iosurface_id == 0) {
        ae_set_error_text("IOSurfaceID must be non-zero");
        return 2;
    }
    int32_t validation = shared_surface_validate_desc(width, height, pixel_format, bytes_per_row);
    if (validation != 0) {
        return validation;
    }
    IOSurfaceRef iosurface = IOSurfaceLookup((IOSurfaceID)iosurface_id);
    if (iosurface == NULL) {
        ae_set_error_text("CoreFoundation/IOSurface returned null for IOSurfaceLookup");
        return 1;
    }
    size_t actual_width = IOSurfaceGetWidth(iosurface);
    size_t actual_height = IOSurfaceGetHeight(iosurface);
    if (actual_width != (size_t)width || actual_height != (size_t)height) {
        char message[200];
        snprintf(
            message,
            sizeof(message),
            "IOSurface %u dimensions %lux%lu != expected %ux%u",
            (unsigned)iosurface_id,
            (unsigned long)actual_width,
            (unsigned long)actual_height,
            (unsigned)width,
            (unsigned)height
        );
        CFRelease(iosurface);
        ae_set_error_text(message);
        return 2;
    }
    return wrap_iosurface(handle, iosurface, width, height, pixel_format, usage_bits, out_surface);
}

void ae_gpu_metal_shared_surface_release(uint64_t surface) {
    ae_clear_error();
    ae_metal_shared_surface *handle = (ae_metal_shared_surface *)ae_obj(surface);
    if (handle == NULL) {
        return;
    }
    ae_release(handle->texture);
    if (handle->iosurface != NULL) {
        CFRelease(handle->iosurface);
    }
    free(handle);
}

int32_t ae_gpu_metal_shared_surface_info(
    uint64_t surface,
    uint32_t *out_id,
    uint32_t *out_width,
    uint32_t *out_height,
    uint64_t *out_bytes_per_row
) {
    ae_clear_error();
    ae_metal_shared_surface *handle = (ae_metal_shared_surface *)ae_obj(surface);
    if (handle == NULL || handle->texture == NULL || handle->iosurface == NULL) {
        ae_set_error_text("Metal shared surface handle is invalid");
        return 1;
    }
    if (out_id == NULL || out_width == NULL || out_height == NULL || out_bytes_per_row == NULL) {
        ae_set_error_text("Metal shared surface info output pointer is null");
        return 1;
    }
    *out_id = handle->id;
    *out_width = handle->width;
    *out_height = handle->height;
    *out_bytes_per_row = handle->bytes_per_row;
    return 0;
}

int32_t ae_gpu_metal_shared_surface_read(
    uint64_t surface,
    uint8_t *out,
    size_t out_len
) {
    ae_clear_error();
    ae_metal_shared_surface *handle = (ae_metal_shared_surface *)ae_obj(surface);
    if (handle == NULL || handle->texture == NULL || handle->iosurface == NULL) {
        ae_set_error_text("Metal shared surface handle is invalid");
        return 1;
    }
    size_t row_bytes = 0;
    size_t total = 0;
    if (texture_dimensions(handle->width, handle->height, handle->pixel_format, &row_bytes, &total) != 0) {
        return 2;
    }
    if (out_len != total) {
        ae_set_error_text("Metal shared surface readback length does not match dimensions");
        return 2;
    }
    if (out == NULL && out_len != 0) {
        ae_set_error_text("Metal shared surface readback pointer is null");
        return 1;
    }
    ae_mtl_region region;
    region.origin.x = 0;
    region.origin.y = 0;
    region.origin.z = 0;
    region.size.width = (uint64_t)handle->width;
    region.size.height = (uint64_t)handle->height;
    region.size.depth = 1;
    ae_send_get_bytes(
        handle->texture,
        "getBytes:bytesPerRow:fromRegion:mipmapLevel:",
        out,
        (uint64_t)row_bytes,
        region,
        0
    );
    return 0;
}

int32_t ae_gpu_metal_shared_surface_write(
    uint64_t surface,
    const uint8_t *bytes,
    size_t len
) {
    ae_clear_error();
    ae_metal_shared_surface *handle = (ae_metal_shared_surface *)ae_obj(surface);
    if (handle == NULL || handle->texture == NULL || handle->iosurface == NULL) {
        ae_set_error_text("Metal shared surface handle is invalid");
        return 1;
    }
    size_t row_bytes = 0;
    size_t total = 0;
    if (texture_dimensions(handle->width, handle->height, handle->pixel_format, &row_bytes, &total) != 0) {
        return 2;
    }
    if (len != total) {
        ae_set_error_text("Metal shared surface upload length does not match dimensions");
        return 2;
    }
    if (bytes == NULL && len != 0) {
        ae_set_error_text("Metal shared surface upload pointer is null");
        return 1;
    }
    kern_return_t lock_result = IOSurfaceLock(handle->iosurface, 0, NULL);
    if (lock_result != KERN_SUCCESS) {
        ae_set_error_text("IOSurfaceLock failed for CPU write");
        return 1;
    }
    uint8_t *base = (uint8_t *)IOSurfaceGetBaseAddress(handle->iosurface);
    if (base == NULL) {
        IOSurfaceUnlock(handle->iosurface, 0, NULL);
        ae_set_error_text("IOSurfaceGetBaseAddress returned null");
        return 1;
    }
    size_t stride = IOSurfaceGetBytesPerRow(handle->iosurface);
    if (stride < row_bytes) {
        IOSurfaceUnlock(handle->iosurface, 0, NULL);
        ae_set_error_text("IOSurface row stride is smaller than packed row bytes");
        return 1;
    }
    for (uint32_t row = 0; row < handle->height; row++) {
        memcpy(base + (size_t)row * stride, bytes + (size_t)row * row_bytes, row_bytes);
    }
    IOSurfaceUnlock(handle->iosurface, 0, NULL);
    return 0;
}

int32_t ae_gpu_metal_shared_surface_clear_signal(
    uint64_t device,
    uint64_t surface,
    double clear_red,
    double clear_green,
    double clear_blue,
    double clear_alpha,
    uint64_t event,
    uint32_t has_wait,
    uint64_t wait_value,
    uint64_t signal_value,
    uint32_t wait_completed
) {
    ae_clear_error();
    ae_metal_device *device_handle = (ae_metal_device *)ae_obj(device);
    ae_metal_shared_surface *surface_handle = (ae_metal_shared_surface *)ae_obj(surface);
    void *shared_event = ae_obj(event);
    if (device_handle == NULL || device_handle->queue == NULL) {
        ae_set_error_text("Metal device handle is invalid");
        return 1;
    }
    if (surface_handle == NULL || surface_handle->texture == NULL) {
        ae_set_error_text("Metal shared surface handle is invalid");
        return 1;
    }
    if (shared_event == NULL) {
        ae_set_error_text("Metal timeline fence handle is invalid");
        return 1;
    }
    ae_pool pool;
    ae_pool_begin(&pool);
    void *command_buffer = ae_send_id0(device_handle->queue, "commandBuffer");
    if (command_buffer == NULL) {
        ae_pool_end(&pool);
        ae_set_error_text("commandBuffer returned null");
        return 1;
    }
    if (has_wait != 0) {
        ae_send_void2_id_u64(command_buffer, "encodeWaitForEvent:value:", shared_event, wait_value);
    }
    void *pass_class = ae_class("MTLRenderPassDescriptor");
    if (pass_class == NULL) {
        ae_pool_end(&pool);
        ae_set_error_text("Objective-C class MTLRenderPassDescriptor not found");
        return 1;
    }
    void *pass = ae_send_id0(pass_class, "renderPassDescriptor");
    if (pass == NULL) {
        ae_pool_end(&pool);
        ae_set_error_text("renderPassDescriptor returned null");
        return 1;
    }
    void *attachments = ae_send_id0(pass, "colorAttachments");
    void *color0 = attachments != NULL
        ? ae_send_id1_usize(attachments, "objectAtIndexedSubscript:", 0)
        : NULL;
    if (color0 == NULL) {
        ae_pool_end(&pool);
        ae_set_error_text("colorAttachment[0] returned null");
        return 1;
    }
    ae_send_void1_id(color0, "setTexture:", surface_handle->texture);
    ae_send_void1_usize(color0, "setLoadAction:", AE_LOAD_ACTION_CLEAR);
    ae_send_void1_usize(color0, "setStoreAction:", AE_STORE_ACTION_STORE);
    ae_mtl_clear_color color;
    color.red = clear_red;
    color.green = clear_green;
    color.blue = clear_blue;
    color.alpha = clear_alpha;
    ae_send_void1_clear_color(color0, "setClearColor:", color);
    void *encoder = ae_send_id1_id(
        command_buffer,
        "renderCommandEncoderWithDescriptor:",
        pass
    );
    if (encoder == NULL) {
        ae_pool_end(&pool);
        ae_set_error_text("renderCommandEncoderWithDescriptor: returned null");
        return 1;
    }
    ae_send_void0(encoder, "endEncoding");
    ae_send_void2_id_u64(command_buffer, "encodeSignalEvent:value:", shared_event, signal_value);
    ae_send_void0(command_buffer, "commit");
    if (wait_completed != 0) {
        ae_send_void0(command_buffer, "waitUntilCompleted");
        uint64_t status = ae_send_usize0(command_buffer, "status");
        if (status != AE_COMMAND_BUFFER_STATUS_COMPLETED) {
            char message[160];
            snprintf(
                message,
                sizeof(message),
                "Metal shared-surface command buffer finished with status %lu",
                (unsigned long)status
            );
            ae_pool_end(&pool);
            ae_set_error_text(message);
            return 1;
        }
    }
    ae_pool_end(&pool);
    return 0;
}

int32_t ae_gpu_metal_shared_event_create(uint64_t device, uint64_t *out_event) {
    ae_clear_error();
    if (out_event == NULL) {
        ae_set_error_text("Metal timeline fence output pointer is null");
        return 1;
    }
    *out_event = 0;
    ae_metal_device *handle = (ae_metal_device *)ae_obj(device);
    if (handle == NULL || handle->device == NULL) {
        ae_set_error_text("Metal device handle is invalid");
        return 1;
    }
    ae_pool pool;
    ae_pool_begin(&pool);
    void *event = ae_send_id0(handle->device, "newSharedEvent");
    if (event == NULL) {
        ae_pool_end(&pool);
        ae_set_error_text("Metal returned null for MTLSharedEvent");
        return 1;
    }
    *out_event = ae_u64(event);
    ae_pool_end(&pool);
    return 0;
}

void ae_gpu_metal_shared_event_release(uint64_t event) {
    ae_clear_error();
    ae_release(ae_obj(event));
}

int32_t ae_gpu_metal_shared_event_signaled_value(uint64_t event, uint64_t *out_value) {
    ae_clear_error();
    if (out_value == NULL) {
        ae_set_error_text("Metal timeline fence value output pointer is null");
        return 1;
    }
    *out_value = 0;
    void *object = ae_obj(event);
    if (object == NULL) {
        ae_set_error_text("Metal timeline fence handle is invalid");
        return 1;
    }
    *out_value = ae_send_u64_0(object, "signaledValue");
    return 0;
}

int32_t ae_gpu_metal_shared_event_set_signaled_value(uint64_t event, uint64_t value) {
    ae_clear_error();
    void *object = ae_obj(event);
    if (object == NULL) {
        ae_set_error_text("Metal timeline fence handle is invalid");
        return 1;
    }
    ae_send_void1_u64(object, "setSignaledValue:", value);
    return 0;
}

#else

// Non-Apple builds compile the bridge with the same symbols; the Blood layer
// returns `BackendUnavailable` before any call.

static const char ae_stub_error[] = "Metal backend is unavailable on this platform";

uint64_t ae_gpu_metal_last_error(uint8_t *buf, size_t cap) {
    size_t len = sizeof(ae_stub_error) - 1;
    if (buf != NULL && cap > 0) {
        size_t count = len < cap ? len : cap;
        for (size_t i = 0; i < count; i++) {
            buf[i] = (uint8_t)ae_stub_error[i];
        }
        return (uint64_t)count;
    }
    return (uint64_t)len;
}

int32_t ae_gpu_metal_device_create(uint64_t *out_device) {
    if (out_device != NULL) { *out_device = 0; }
    return 1;
}
void ae_gpu_metal_device_release(uint64_t device) { (void)device; }

int32_t ae_gpu_metal_library_create(
    uint64_t device,
    const uint8_t *msl,
    size_t msl_len,
    uint64_t *out_library
) {
    (void)device; (void)msl; (void)msl_len;
    if (out_library != NULL) { *out_library = 0; }
    return 1;
}
void ae_gpu_metal_library_release(uint64_t library) { (void)library; }

int32_t ae_gpu_metal_compute_pipeline_create(
    uint64_t device,
    uint64_t library,
    const uint8_t *entry_point,
    size_t entry_len,
    uint64_t *out_pipeline
) {
    (void)device; (void)library; (void)entry_point; (void)entry_len;
    if (out_pipeline != NULL) { *out_pipeline = 0; }
    return 1;
}
void ae_gpu_metal_compute_pipeline_release(uint64_t pipeline) { (void)pipeline; }

int32_t ae_gpu_metal_render_pipeline_create(
    uint64_t device,
    uint64_t library,
    const uint8_t *vertex_name,
    size_t vertex_len,
    const uint8_t *fragment_name,
    size_t fragment_len,
    uint32_t pixel_format,
    uint64_t *out_pipeline
) {
    (void)device; (void)library; (void)vertex_name; (void)vertex_len;
    (void)fragment_name; (void)fragment_len; (void)pixel_format;
    if (out_pipeline != NULL) { *out_pipeline = 0; }
    return 1;
}
void ae_gpu_metal_render_pipeline_release(uint64_t pipeline) { (void)pipeline; }

int32_t ae_gpu_metal_buffer_create(uint64_t device, uint64_t len, uint64_t *out_buffer) {
    (void)device; (void)len;
    if (out_buffer != NULL) { *out_buffer = 0; }
    return 1;
}
int32_t ae_gpu_metal_buffer_create_with_bytes(
    uint64_t device,
    const uint8_t *bytes,
    size_t len,
    uint64_t *out_buffer
) {
    (void)device; (void)bytes; (void)len;
    if (out_buffer != NULL) { *out_buffer = 0; }
    return 1;
}
void ae_gpu_metal_buffer_release(uint64_t buffer) { (void)buffer; }
int32_t ae_gpu_metal_buffer_write(
    uint64_t buffer,
    uint64_t offset,
    const uint8_t *bytes,
    size_t len
) {
    (void)buffer; (void)offset; (void)bytes; (void)len;
    return 1;
}
int32_t ae_gpu_metal_buffer_read(
    uint64_t buffer,
    uint64_t offset,
    uint8_t *out,
    size_t out_len
) {
    (void)buffer; (void)offset; (void)out; (void)out_len;
    return 1;
}

int32_t ae_gpu_metal_texture_create(
    uint64_t device,
    uint64_t width,
    uint64_t height,
    uint32_t pixel_format,
    uint32_t usage_bits,
    uint64_t *out_texture
) {
    (void)device; (void)width; (void)height; (void)pixel_format; (void)usage_bits;
    if (out_texture != NULL) { *out_texture = 0; }
    return 1;
}
void ae_gpu_metal_texture_release(uint64_t texture) { (void)texture; }
int32_t ae_gpu_metal_texture_write(
    uint64_t texture,
    uint64_t width,
    uint64_t height,
    uint32_t pixel_format,
    const uint8_t *bytes,
    size_t len
) {
    (void)texture; (void)width; (void)height; (void)pixel_format; (void)bytes; (void)len;
    return 1;
}
int32_t ae_gpu_metal_texture_read(
    uint64_t texture,
    uint64_t width,
    uint64_t height,
    uint32_t pixel_format,
    uint8_t *out,
    size_t out_len
) {
    (void)texture; (void)width; (void)height; (void)pixel_format; (void)out; (void)out_len;
    return 1;
}

int32_t ae_gpu_metal_execute_compute(
    uint64_t device,
    uint64_t pipeline,
    const uint64_t *buffers,
    size_t buffers_len,
    const uint64_t *offsets,
    size_t offsets_len,
    const uint32_t *indices,
    size_t indices_len,
    uint64_t grid_width,
    uint64_t grid_height,
    uint64_t grid_depth,
    uint64_t group_width,
    uint64_t group_height,
    uint64_t group_depth
) {
    (void)device; (void)pipeline; (void)buffers; (void)buffers_len;
    (void)offsets; (void)offsets_len; (void)indices; (void)indices_len;
    (void)grid_width; (void)grid_height; (void)grid_depth;
    (void)group_width; (void)group_height; (void)group_depth;
    return 1;
}

int32_t ae_gpu_metal_execute_render_pass(
    uint64_t device,
    uint64_t pipeline,
    uint64_t target,
    uint32_t has_clear,
    double clear_red,
    double clear_green,
    double clear_blue,
    double clear_alpha,
    const uint64_t *buffers,
    size_t buffers_len,
    const uint64_t *offsets,
    size_t offsets_len,
    const uint32_t *indices,
    size_t indices_len,
    uint32_t topology,
    uint32_t first_vertex,
    uint32_t vertex_count,
    uint32_t instance_count
) {
    (void)device; (void)pipeline; (void)target; (void)has_clear;
    (void)clear_red; (void)clear_green; (void)clear_blue; (void)clear_alpha;
    (void)buffers; (void)buffers_len; (void)offsets; (void)offsets_len;
    (void)indices; (void)indices_len; (void)topology; (void)first_vertex;
    (void)vertex_count; (void)instance_count;
    return 1;
}

int32_t ae_gpu_metal_shared_surface_create(
    uint64_t device,
    uint32_t width,
    uint32_t height,
    uint32_t pixel_format,
    uint32_t usage_bits,
    uint64_t bytes_per_row,
    uint64_t *out_surface
) {
    (void)device; (void)width; (void)height; (void)pixel_format;
    (void)usage_bits; (void)bytes_per_row;
    if (out_surface != NULL) { *out_surface = 0; }
    return 1;
}

int32_t ae_gpu_metal_shared_surface_import(
    uint64_t device,
    uint32_t iosurface_id,
    uint32_t width,
    uint32_t height,
    uint32_t pixel_format,
    uint32_t usage_bits,
    uint64_t bytes_per_row,
    uint64_t *out_surface
) {
    (void)device; (void)iosurface_id; (void)width; (void)height;
    (void)pixel_format; (void)usage_bits; (void)bytes_per_row;
    if (out_surface != NULL) { *out_surface = 0; }
    return 1;
}

void ae_gpu_metal_shared_surface_release(uint64_t surface) { (void)surface; }

int32_t ae_gpu_metal_shared_surface_info(
    uint64_t surface,
    uint32_t *out_id,
    uint32_t *out_width,
    uint32_t *out_height,
    uint64_t *out_bytes_per_row
) {
    (void)surface; (void)out_id; (void)out_width; (void)out_height; (void)out_bytes_per_row;
    return 1;
}

int32_t ae_gpu_metal_shared_surface_read(
    uint64_t surface,
    uint8_t *out,
    size_t out_len
) {
    (void)surface; (void)out; (void)out_len;
    return 1;
}

int32_t ae_gpu_metal_shared_surface_write(
    uint64_t surface,
    const uint8_t *bytes,
    size_t len
) {
    (void)surface; (void)bytes; (void)len;
    return 1;
}

int32_t ae_gpu_metal_shared_surface_clear_signal(
    uint64_t device,
    uint64_t surface,
    double clear_red,
    double clear_green,
    double clear_blue,
    double clear_alpha,
    uint64_t event,
    uint32_t has_wait,
    uint64_t wait_value,
    uint64_t signal_value,
    uint32_t wait_completed
) {
    (void)device; (void)surface; (void)clear_red; (void)clear_green;
    (void)clear_blue; (void)clear_alpha; (void)event; (void)has_wait;
    (void)wait_value; (void)signal_value; (void)wait_completed;
    return 1;
}

int32_t ae_gpu_metal_shared_event_create(uint64_t device, uint64_t *out_event) {
    (void)device;
    if (out_event != NULL) { *out_event = 0; }
    return 1;
}

void ae_gpu_metal_shared_event_release(uint64_t event) { (void)event; }

int32_t ae_gpu_metal_shared_event_signaled_value(uint64_t event, uint64_t *out_value) {
    (void)event;
    if (out_value != NULL) { *out_value = 0; }
    return 1;
}

int32_t ae_gpu_metal_shared_event_set_signaled_value(uint64_t event, uint64_t value) {
    (void)event; (void)value;
    return 1;
}

#endif
