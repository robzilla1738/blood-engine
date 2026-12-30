// C shim for the opt-in Core Text system-font metadata bridge in `ae-text`.
//
// Blood has no `unsafe`; this bridge owns every Core Foundation / Core Text
// call and exposes one safe C ABI symbol:
//
//   int64_t ae_text_coretext_scan(uint8_t *out, size_t cap)
//
// It enumerates the installed font descriptors with Core Text, serializes the
// metadata (`family`, `postscript`, `style`, `path`, raw weight/width traits,
// and symbolic traits) into a length-prefixed big-endian buffer, and returns
// the required byte count. When `out` is non-NULL and `cap` is large enough
// the bytes are copied into the caller's buffer. A negative return means the
// enumeration failed or produced no usable descriptors.
//
// Record layout (big-endian):
//   u32 count
//   count times:
//     u16 family_len     + UTF-8 bytes
//     u16 postscript_len + UTF-8 bytes
//     u16 style_len      + UTF-8 bytes
//     u16 path_len       + UTF-8 bytes
//     u64 weight_trait bits (IEEE-754 double)
//     u64 width_trait bits  (IEEE-754 double)
//     u32 symbolic traits

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#if defined(__APPLE__)

#include <CoreFoundation/CoreFoundation.h>
#include <CoreText/CoreText.h>

#define AE_CT_MAX_FONTS 200000
#define AE_CT_MAX_FIELD (1024 * 1024)

typedef struct {
    uint8_t *data;
    size_t len;
    size_t cap;
    int failed;
} AeCtBuffer;

static void ae_ct_reserve(AeCtBuffer *buffer, size_t extra) {
    if (buffer->failed) {
        return;
    }
    if (extra > SIZE_MAX - buffer->len) {
        buffer->failed = 1;
        return;
    }
    size_t needed = buffer->len + extra;
    if (needed <= buffer->cap) {
        return;
    }
    size_t next = buffer->cap ? buffer->cap : 4096;
    while (next < needed) {
        if (next > SIZE_MAX / 2) {
            next = needed;
            break;
        }
        next *= 2;
    }
    uint8_t *grown = (uint8_t *)realloc(buffer->data, next);
    if (grown == NULL) {
        buffer->failed = 1;
        return;
    }
    buffer->data = grown;
    buffer->cap = next;
}

static void ae_ct_push_bytes(AeCtBuffer *buffer, const uint8_t *bytes, size_t len) {
    ae_ct_reserve(buffer, len);
    if (buffer->failed) {
        return;
    }
    if (len != 0) {
        memcpy(buffer->data + buffer->len, bytes, len);
        buffer->len += len;
    }
}

static void ae_ct_push_u16(AeCtBuffer *buffer, uint16_t value) {
    uint8_t bytes[2];
    bytes[0] = (uint8_t)(value >> 8);
    bytes[1] = (uint8_t)(value & 0xFF);
    ae_ct_push_bytes(buffer, bytes, sizeof(bytes));
}

static void ae_ct_push_u32(AeCtBuffer *buffer, uint32_t value) {
    uint8_t bytes[4];
    bytes[0] = (uint8_t)(value >> 24);
    bytes[1] = (uint8_t)((value >> 16) & 0xFF);
    bytes[2] = (uint8_t)((value >> 8) & 0xFF);
    bytes[3] = (uint8_t)(value & 0xFF);
    ae_ct_push_bytes(buffer, bytes, sizeof(bytes));
}

static void ae_ct_push_u64(AeCtBuffer *buffer, uint64_t value) {
    uint8_t bytes[8];
    bytes[0] = (uint8_t)(value >> 56);
    bytes[1] = (uint8_t)((value >> 48) & 0xFF);
    bytes[2] = (uint8_t)((value >> 40) & 0xFF);
    bytes[3] = (uint8_t)((value >> 32) & 0xFF);
    bytes[4] = (uint8_t)((value >> 24) & 0xFF);
    bytes[5] = (uint8_t)((value >> 16) & 0xFF);
    bytes[6] = (uint8_t)((value >> 8) & 0xFF);
    bytes[7] = (uint8_t)(value & 0xFF);
    ae_ct_push_bytes(buffer, bytes, sizeof(bytes));
}

static void ae_ct_patch_u32(AeCtBuffer *buffer, size_t at, uint32_t value) {
    if (buffer->failed || at + 4 > buffer->len) {
        return;
    }
    buffer->data[at] = (uint8_t)(value >> 24);
    buffer->data[at + 1] = (uint8_t)((value >> 16) & 0xFF);
    buffer->data[at + 2] = (uint8_t)((value >> 8) & 0xFF);
    buffer->data[at + 3] = (uint8_t)(value & 0xFF);
}

static void ae_ct_release(CFTypeRef item) {
    if (item != NULL) {
        CFRelease(item);
    }
}

static int ae_ct_copy_string(CFStringRef string, uint8_t **out_bytes, size_t *out_len) {
    *out_bytes = NULL;
    *out_len = 0;
    if (string == NULL || CFGetTypeID(string) != CFStringGetTypeID()) {
        return 0;
    }
    CFIndex length = CFStringGetLength(string);
    if (length < 0 || length > AE_CT_MAX_FIELD) {
        return 0;
    }
    CFIndex capacity = CFStringGetMaximumSizeForEncoding(length, kCFStringEncodingUTF8);
    if (capacity < 0 || capacity > AE_CT_MAX_FIELD) {
        return 0;
    }
    size_t size = (size_t)capacity + 1;
    uint8_t *bytes = (uint8_t *)malloc(size);
    if (bytes == NULL) {
        return 0;
    }
    if (!CFStringGetCString(string, (char *)bytes, (CFIndex)size, kCFStringEncodingUTF8)) {
        free(bytes);
        return 0;
    }
    size_t actual = strlen((const char *)bytes);
    if (actual > AE_CT_MAX_FIELD || actual > 65535) {
        free(bytes);
        return 0;
    }
    *out_bytes = bytes;
    *out_len = actual;
    return 1;
}

static int ae_ct_copy_attribute_string(
    CTFontDescriptorRef descriptor,
    CFStringRef attribute,
    uint8_t **out_bytes,
    size_t *out_len,
    int required
) {
    CFTypeRef value = CTFontDescriptorCopyAttribute(descriptor, attribute);
    if (value == NULL) {
        return required ? 0 : 1;
    }
    int ok = 1;
    if (CFGetTypeID(value) == CFStringGetTypeID()) {
        ok = ae_ct_copy_string((CFStringRef)value, out_bytes, out_len);
        if (!ok) {
            ok = required ? 0 : 1;
        }
    } else if (required) {
        ok = 0;
    }
    ae_ct_release(value);
    return ok;
}

static int ae_ct_copy_path(
    CTFontDescriptorRef descriptor,
    uint8_t **out_bytes,
    size_t *out_len
) {
    *out_bytes = NULL;
    *out_len = 0;
    CFTypeRef value = CTFontDescriptorCopyAttribute(descriptor, kCTFontURLAttribute);
    if (value == NULL) {
        return 0;
    }
    if (CFGetTypeID(value) != CFURLGetTypeID()) {
        ae_ct_release(value);
        return 0;
    }
    CFStringRef path = CFURLCopyFileSystemPath((CFURLRef)value, kCFURLPOSIXPathStyle);
    ae_ct_release(value);
    if (path == NULL) {
        return 0;
    }
    int ok = ae_ct_copy_string(path, out_bytes, out_len);
    ae_ct_release(path);
    return ok && *out_len != 0;
}

static double ae_ct_dict_f64(CFDictionaryRef dict, CFStringRef key) {
    if (dict == NULL) {
        return 0.0;
    }
    CFTypeRef value = CFDictionaryGetValue(dict, key);
    if (value == NULL || CFGetTypeID(value) != CFNumberGetTypeID()) {
        return 0.0;
    }
    double number = 0.0;
    if (!CFNumberGetValue((CFNumberRef)value, kCFNumberFloat64Type, &number)) {
        return 0.0;
    }
    return number;
}

static uint32_t ae_ct_round_u32(double value) {
    if (!(value > 0.0) || value > 4294967295.0) {
        return 0;
    }
    return (uint32_t)(value + 0.5);
}

static int ae_ct_append_field(AeCtBuffer *buffer, const uint8_t *bytes, size_t len) {
    if (len > 65535) {
        return 0;
    }
    ae_ct_push_u16(buffer, (uint16_t)len);
    ae_ct_push_bytes(buffer, bytes, len);
    return !buffer->failed;
}

static uint64_t ae_ct_f64_bits(double value) {
    uint64_t bits = 0;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

#endif

int64_t ae_text_coretext_scan(uint8_t *out, size_t cap) {
#if defined(__APPLE__)
    CTFontCollectionRef collection = CTFontCollectionCreateFromAvailableFonts(NULL);
    if (collection == NULL) {
        return -1;
    }
    CFArrayRef descriptors = CTFontCollectionCreateMatchingFontDescriptors(collection);
    CFRelease(collection);
    if (descriptors == NULL) {
        return -1;
    }
    CFIndex total = CFArrayGetCount(descriptors);
    if (total < 0 || total > AE_CT_MAX_FONTS) {
        CFRelease(descriptors);
        return -1;
    }

    AeCtBuffer buffer;
    memset(&buffer, 0, sizeof(buffer));
    ae_ct_push_u32(&buffer, 0);
    uint32_t count = 0;

    for (CFIndex index = 0; index < total && !buffer.failed; index++) {
        const void *item = CFArrayGetValueAtIndex(descriptors, index);
        if (item == NULL) {
            continue;
        }
        CTFontDescriptorRef descriptor = (CTFontDescriptorRef)item;
        uint8_t *family = NULL;
        size_t family_len = 0;
        uint8_t *postscript = NULL;
        size_t postscript_len = 0;
        uint8_t *style = NULL;
        size_t style_len = 0;
        uint8_t *path = NULL;
        size_t path_len = 0;

        if (!ae_ct_copy_attribute_string(
                descriptor, kCTFontFamilyNameAttribute, &family, &family_len, 1)) {
            continue;
        }
        if (!ae_ct_copy_attribute_string(
                descriptor, kCTFontNameAttribute, &postscript, &postscript_len, 0)) {
            free(family);
            continue;
        }
        if (!ae_ct_copy_attribute_string(
                descriptor, kCTFontStyleNameAttribute, &style, &style_len, 0)) {
            free(family);
            free(postscript);
            continue;
        }
        if (!ae_ct_copy_path(descriptor, &path, &path_len)) {
            free(family);
            free(postscript);
            free(style);
            continue;
        }

        double weight_trait = 0.0;
        double width_trait = 0.0;
        uint32_t symbolic = 0;
        CFTypeRef traits = CTFontDescriptorCopyAttribute(descriptor, kCTFontTraitsAttribute);
        if (traits != NULL) {
            if (CFGetTypeID(traits) == CFDictionaryGetTypeID()) {
                CFDictionaryRef dict = (CFDictionaryRef)traits;
                weight_trait = ae_ct_dict_f64(dict, kCTFontWeightTrait);
                width_trait = ae_ct_dict_f64(dict, kCTFontWidthTrait);
                double symbolic_value = ae_ct_dict_f64(dict, kCTFontSymbolicTrait);
                symbolic = ae_ct_round_u32(symbolic_value);
            }
            ae_ct_release(traits);
        }

        if (!ae_ct_append_field(&buffer, family, family_len)
            || !ae_ct_append_field(&buffer, postscript, postscript_len)
            || !ae_ct_append_field(&buffer, style, style_len)
            || !ae_ct_append_field(&buffer, path, path_len)) {
            free(family);
            free(postscript);
            free(style);
            free(path);
            continue;
        }
        ae_ct_push_u64(&buffer, ae_ct_f64_bits(weight_trait));
        ae_ct_push_u64(&buffer, ae_ct_f64_bits(width_trait));
        ae_ct_push_u32(&buffer, symbolic);
        free(family);
        free(postscript);
        free(style);
        free(path);
        if (!buffer.failed) {
            count++;
        }
    }
    CFRelease(descriptors);

    if (buffer.failed || count == 0) {
        free(buffer.data);
        return -1;
    }
    ae_ct_patch_u32(&buffer, 0, count);
    int64_t result = (int64_t)buffer.len;
    if (out != NULL && cap >= buffer.len) {
        memcpy(out, buffer.data, buffer.len);
    }
    free(buffer.data);
    return result;
#else
    (void)out;
    (void)cap;
    return -1;
#endif
}
