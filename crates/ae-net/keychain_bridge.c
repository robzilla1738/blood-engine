// C shim for opt-in native macOS Keychain certificate/key storage in `ae-net`.
//
// Blood has no `unsafe`; this bridge owns every Security.framework and
// CoreFoundation call and exposes only raw-buffer C ABI symbols with numeric
// status codes. No JSON and no heap buffers are handed back to Blood.
//
// Status codes (int64_t returns, matching keychain.blood):
//    0  success
//   -1  item not found
//   -2  keychain unavailable on this platform/build
//   -3  invalid argument (bad service/account/data/path/password)
//   -4  item data exceeds AE_NET_KEYCHAIN_MAX_DATA_LEN
//   -5  user interaction denied, authentication failed, or canceled
//   -6  caller buffer too small (load only)
//   -7  other Security.framework failure
//
// Load returns the item byte length when `out` is NULL or `out_cap` is zero
// (size probe). Otherwise it copies the bytes and returns their length, or
// -6 when the caller buffer is too small. Four extra isolated-keychain entry
// points create/open/unlock a dedicated keychain file with an explicit password
// (no UI prompts) for standalone fixture verification and sandboxed callers.

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#if defined(__APPLE__)
#include <TargetConditionals.h>
#endif

#if defined(__APPLE__) && defined(TARGET_OS_OSX) && TARGET_OS_OSX
#define AE_NET_KEYCHAIN_MACOS 1
#else
#define AE_NET_KEYCHAIN_MACOS 0
#endif

#define AE_NET_KEYCHAIN_OK ((int64_t)0)
#define AE_NET_KEYCHAIN_NOT_FOUND ((int64_t)-1)
#define AE_NET_KEYCHAIN_UNAVAILABLE ((int64_t)-2)
#define AE_NET_KEYCHAIN_INVALID_ARGUMENT ((int64_t)-3)
#define AE_NET_KEYCHAIN_TOO_LARGE ((int64_t)-4)
#define AE_NET_KEYCHAIN_DENIED ((int64_t)-5)
#define AE_NET_KEYCHAIN_BUFFER_TOO_SMALL ((int64_t)-6)
#define AE_NET_KEYCHAIN_FAILED ((int64_t)-7)

#define AE_NET_KEYCHAIN_MAX_KEY_LEN ((size_t)1024)
#define AE_NET_KEYCHAIN_MAX_PATH_LEN ((size_t)4096)
#define AE_NET_KEYCHAIN_MAX_DATA_LEN ((size_t)(16 * 1024 * 1024))

#if AE_NET_KEYCHAIN_MACOS

static int ae_keychain_component_valid(const uint8_t *bytes, size_t len, size_t max_len) {
    if (bytes == NULL || len == 0 || len > max_len) {
        return 0;
    }
    for (size_t i = 0; i < len; i++) {
        uint8_t b = bytes[i];
        if (b == 0 || b < 0x20 || b == 0x7f) {
            return 0;
        }
    }
    return 1;
}

static int ae_keychain_path_valid(const uint8_t *path, size_t len) {
    if (path == NULL || len == 0 || len > AE_NET_KEYCHAIN_MAX_PATH_LEN) {
        return 0;
    }
    for (size_t i = 0; i < len; i++) {
        if (path[i] == 0) {
            return 0;
        }
    }
    return 1;
}

static int ae_keychain_password_valid(const uint8_t *password, size_t len) {
    if (password == NULL || len == 0 || len > AE_NET_KEYCHAIN_MAX_KEY_LEN) {
        return 0;
    }
    for (size_t i = 0; i < len; i++) {
        if (password[i] == 0) {
            return 0;
        }
    }
    return 1;
}

static int64_t ae_keychain_data_status(const uint8_t *data, size_t data_len) {
    if (data == NULL || data_len == 0) {
        return AE_NET_KEYCHAIN_INVALID_ARGUMENT;
    }
    if (data_len > AE_NET_KEYCHAIN_MAX_DATA_LEN) {
        return AE_NET_KEYCHAIN_TOO_LARGE;
    }
    return AE_NET_KEYCHAIN_OK;
}

#include <CoreFoundation/CoreFoundation.h>
#include <Security/Security.h>

static int64_t ae_keychain_map_status(OSStatus status) {
    switch (status) {
        case errSecSuccess:
            return AE_NET_KEYCHAIN_OK;
        case errSecItemNotFound:
            return AE_NET_KEYCHAIN_NOT_FOUND;
        case errSecAuthFailed:
        case errSecUserCanceled:
        case errSecInteractionNotAllowed:
        case errSecNoAccessForItem:
            return AE_NET_KEYCHAIN_DENIED;
        case errSecParam:
        case errSecDecode:
            return AE_NET_KEYCHAIN_INVALID_ARGUMENT;
        case errSecNotAvailable:
            return AE_NET_KEYCHAIN_UNAVAILABLE;
        case errSecAllocate:
        default:
            return AE_NET_KEYCHAIN_FAILED;
    }
}

static CFStringRef ae_keychain_make_string(const uint8_t *bytes, size_t len) {
    return CFStringCreateWithBytes(
        kCFAllocatorDefault,
        bytes,
        (CFIndex)len,
        kCFStringEncodingUTF8,
        false
    );
}

static CFMutableDictionaryRef ae_keychain_new_query(
    const uint8_t *service,
    size_t service_len,
    const uint8_t *account,
    size_t account_len,
    SecKeychainRef keychain
) {
    CFStringRef cf_service = ae_keychain_make_string(service, service_len);
    CFStringRef cf_account = ae_keychain_make_string(account, account_len);
    if (cf_service == NULL || cf_account == NULL) {
        if (cf_service != NULL) {
            CFRelease(cf_service);
        }
        if (cf_account != NULL) {
            CFRelease(cf_account);
        }
        return NULL;
    }
    CFMutableDictionaryRef query = CFDictionaryCreateMutable(
        kCFAllocatorDefault,
        0,
        &kCFTypeDictionaryKeyCallBacks,
        &kCFTypeDictionaryValueCallBacks
    );
    if (query != NULL) {
        CFDictionarySetValue(query, kSecClass, kSecClassGenericPassword);
        CFDictionarySetValue(query, kSecAttrService, cf_service);
        CFDictionarySetValue(query, kSecAttrAccount, cf_account);
        if (keychain != NULL) {
            const void *keychain_value = (const void *)keychain;
            CFArrayRef search_list = CFArrayCreate(
                kCFAllocatorDefault,
                &keychain_value,
                1,
                &kCFTypeArrayCallBacks
            );
            if (search_list == NULL) {
                CFRelease(query);
                query = NULL;
            } else {
                CFDictionarySetValue(query, kSecMatchSearchList, search_list);
                CFRelease(search_list);
            }
        }
    }
    CFRelease(cf_service);
    CFRelease(cf_account);
    return query;
}

static int64_t ae_keychain_store_in(
    SecKeychainRef keychain,
    const uint8_t *service,
    size_t service_len,
    const uint8_t *account,
    size_t account_len,
    const uint8_t *data,
    size_t data_len
) {
    if (!ae_keychain_component_valid(service, service_len, AE_NET_KEYCHAIN_MAX_KEY_LEN)
        || !ae_keychain_component_valid(account, account_len, AE_NET_KEYCHAIN_MAX_KEY_LEN)) {
        return AE_NET_KEYCHAIN_INVALID_ARGUMENT;
    }
    int64_t data_status = ae_keychain_data_status(data, data_len);
    if (data_status != AE_NET_KEYCHAIN_OK) {
        return data_status;
    }
    CFMutableDictionaryRef query = ae_keychain_new_query(
        service,
        service_len,
        account,
        account_len,
        keychain
    );
    if (query == NULL) {
        return AE_NET_KEYCHAIN_FAILED;
    }
    CFDataRef cf_data = CFDataCreate(kCFAllocatorDefault, data, (CFIndex)data_len);
    if (cf_data == NULL) {
        CFRelease(query);
        return AE_NET_KEYCHAIN_FAILED;
    }
    CFMutableDictionaryRef attributes = CFDictionaryCreateMutableCopy(
        kCFAllocatorDefault,
        0,
        query
    );
    if (attributes == NULL) {
        CFRelease(cf_data);
        CFRelease(query);
        return AE_NET_KEYCHAIN_FAILED;
    }
    if (keychain != NULL) {
        CFDictionarySetValue(attributes, kSecUseKeychain, keychain);
    }
    CFDictionarySetValue(attributes, kSecValueData, cf_data);
    OSStatus status = SecItemAdd(attributes, NULL);
    if (status == errSecDuplicateItem) {
        CFMutableDictionaryRef changes = CFDictionaryCreateMutable(
            kCFAllocatorDefault,
            0,
            &kCFTypeDictionaryKeyCallBacks,
            &kCFTypeDictionaryValueCallBacks
        );
        if (changes == NULL) {
            CFRelease(attributes);
            CFRelease(cf_data);
            CFRelease(query);
            return AE_NET_KEYCHAIN_FAILED;
        }
        CFDictionarySetValue(changes, kSecValueData, cf_data);
        status = SecItemUpdate(query, changes);
        CFRelease(changes);
    }
    CFRelease(attributes);
    CFRelease(cf_data);
    CFRelease(query);
    return ae_keychain_map_status(status);
}

static int64_t ae_keychain_load_in(
    SecKeychainRef keychain,
    const uint8_t *service,
    size_t service_len,
    const uint8_t *account,
    size_t account_len,
    uint8_t *out,
    size_t out_cap
) {
    if (!ae_keychain_component_valid(service, service_len, AE_NET_KEYCHAIN_MAX_KEY_LEN)
        || !ae_keychain_component_valid(account, account_len, AE_NET_KEYCHAIN_MAX_KEY_LEN)) {
        return AE_NET_KEYCHAIN_INVALID_ARGUMENT;
    }
    CFMutableDictionaryRef query = ae_keychain_new_query(
        service,
        service_len,
        account,
        account_len,
        keychain
    );
    if (query == NULL) {
        return AE_NET_KEYCHAIN_FAILED;
    }
    CFDictionarySetValue(query, kSecReturnData, kCFBooleanTrue);
    CFDictionarySetValue(query, kSecMatchLimit, kSecMatchLimitOne);
    CFTypeRef result = NULL;
    OSStatus status = SecItemCopyMatching(query, &result);
    CFRelease(query);
    if (status != errSecSuccess) {
        return ae_keychain_map_status(status);
    }
    if (result == NULL) {
        return AE_NET_KEYCHAIN_FAILED;
    }
    if (CFGetTypeID(result) != CFDataGetTypeID()) {
        CFRelease(result);
        return AE_NET_KEYCHAIN_FAILED;
    }
    CFDataRef cf_data = (CFDataRef)result;
    CFIndex cf_len = CFDataGetLength(cf_data);
    if (cf_len < 0) {
        CFRelease(result);
        return AE_NET_KEYCHAIN_FAILED;
    }
    if ((uint64_t)cf_len > (uint64_t)AE_NET_KEYCHAIN_MAX_DATA_LEN) {
        CFRelease(result);
        return AE_NET_KEYCHAIN_TOO_LARGE;
    }
    size_t needed = (size_t)cf_len;
    if (out == NULL || out_cap == 0) {
        CFRelease(result);
        return (int64_t)needed;
    }
    if (out_cap < needed) {
        CFRelease(result);
        return AE_NET_KEYCHAIN_BUFFER_TOO_SMALL;
    }
    if (needed > 0) {
        const uint8_t *bytes = CFDataGetBytePtr(cf_data);
        if (bytes == NULL) {
            CFRelease(result);
            return AE_NET_KEYCHAIN_FAILED;
        }
        memcpy(out, bytes, needed);
    }
    CFRelease(result);
    return (int64_t)needed;
}

static int64_t ae_keychain_delete_in(
    SecKeychainRef keychain,
    const uint8_t *service,
    size_t service_len,
    const uint8_t *account,
    size_t account_len
) {
    if (!ae_keychain_component_valid(service, service_len, AE_NET_KEYCHAIN_MAX_KEY_LEN)
        || !ae_keychain_component_valid(account, account_len, AE_NET_KEYCHAIN_MAX_KEY_LEN)) {
        return AE_NET_KEYCHAIN_INVALID_ARGUMENT;
    }
    CFMutableDictionaryRef query = ae_keychain_new_query(
        service,
        service_len,
        account,
        account_len,
        keychain
    );
    if (query == NULL) {
        return AE_NET_KEYCHAIN_FAILED;
    }
    OSStatus status = SecItemDelete(query);
    CFRelease(query);
    return ae_keychain_map_status(status);
}

static OSStatus ae_keychain_open_file(
    const uint8_t *path,
    size_t path_len,
    const uint8_t *password,
    size_t password_len,
    int create,
    SecKeychainRef *out_keychain
) {
    if (!ae_keychain_path_valid(path, path_len)
        || !ae_keychain_password_valid(password, password_len)) {
        return errSecParam;
    }
    char *c_path = (char *)malloc(path_len + 1);
    if (c_path == NULL) {
        return errSecAllocate;
    }
    memcpy(c_path, path, path_len);
    c_path[path_len] = '\0';

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
    SecKeychainRef keychain = NULL;
    OSStatus status = errSecSuccess;
    if (create != 0) {
        status = SecKeychainCreate(
            c_path,
            (UInt32)password_len,
            password,
            (Boolean)0,
            NULL,
            &keychain
        );
    } else {
        status = SecKeychainOpen(c_path, &keychain);
    }
    free(c_path);
    if (status != errSecSuccess) {
        if (keychain != NULL) {
            CFRelease(keychain);
        }
        return status;
    }
    if (keychain == NULL) {
        return errSecAllocate;
    }
    status = SecKeychainUnlock(keychain, (UInt32)password_len, password, (Boolean)1);
#pragma clang diagnostic pop
    if (status != errSecSuccess) {
        CFRelease(keychain);
        return status;
    }
    *out_keychain = keychain;
    return errSecSuccess;
}

#endif

int32_t ae_net_keychain_available(void) {
#if AE_NET_KEYCHAIN_MACOS
    return 1;
#else
    return 0;
#endif
}

int64_t ae_net_keychain_store(
    const uint8_t *service,
    size_t service_len,
    const uint8_t *account,
    size_t account_len,
    const uint8_t *data,
    size_t data_len
) {
#if AE_NET_KEYCHAIN_MACOS
    return ae_keychain_store_in(
        NULL,
        service,
        service_len,
        account,
        account_len,
        data,
        data_len
    );
#else
    (void)service;
    (void)service_len;
    (void)account;
    (void)account_len;
    (void)data;
    (void)data_len;
    return AE_NET_KEYCHAIN_UNAVAILABLE;
#endif
}

int64_t ae_net_keychain_load(
    const uint8_t *service,
    size_t service_len,
    const uint8_t *account,
    size_t account_len,
    uint8_t *out,
    size_t out_cap
) {
#if AE_NET_KEYCHAIN_MACOS
    return ae_keychain_load_in(
        NULL,
        service,
        service_len,
        account,
        account_len,
        out,
        out_cap
    );
#else
    (void)service;
    (void)service_len;
    (void)account;
    (void)account_len;
    (void)out;
    (void)out_cap;
    return AE_NET_KEYCHAIN_UNAVAILABLE;
#endif
}

int64_t ae_net_keychain_delete(
    const uint8_t *service,
    size_t service_len,
    const uint8_t *account,
    size_t account_len
) {
#if AE_NET_KEYCHAIN_MACOS
    return ae_keychain_delete_in(NULL, service, service_len, account, account_len);
#else
    (void)service;
    (void)service_len;
    (void)account;
    (void)account_len;
    return AE_NET_KEYCHAIN_UNAVAILABLE;
#endif
}

int64_t ae_net_keychain_isolated_create(
    const uint8_t *path,
    size_t path_len,
    const uint8_t *password,
    size_t password_len
) {
#if AE_NET_KEYCHAIN_MACOS
    SecKeychainRef keychain = NULL;
    OSStatus status = ae_keychain_open_file(
        path,
        path_len,
        password,
        password_len,
        1,
        &keychain
    );
    if (status != errSecSuccess) {
        return ae_keychain_map_status(status);
    }
    if (keychain != NULL) {
        CFRelease(keychain);
    }
    return AE_NET_KEYCHAIN_OK;
#else
    (void)path;
    (void)path_len;
    (void)password;
    (void)password_len;
    return AE_NET_KEYCHAIN_UNAVAILABLE;
#endif
}

int64_t ae_net_keychain_isolated_store(
    const uint8_t *path,
    size_t path_len,
    const uint8_t *password,
    size_t password_len,
    const uint8_t *service,
    size_t service_len,
    const uint8_t *account,
    size_t account_len,
    const uint8_t *data,
    size_t data_len
) {
#if AE_NET_KEYCHAIN_MACOS
    if (!ae_keychain_component_valid(service, service_len, AE_NET_KEYCHAIN_MAX_KEY_LEN)
        || !ae_keychain_component_valid(account, account_len, AE_NET_KEYCHAIN_MAX_KEY_LEN)) {
        return AE_NET_KEYCHAIN_INVALID_ARGUMENT;
    }
    int64_t data_status = ae_keychain_data_status(data, data_len);
    if (data_status != AE_NET_KEYCHAIN_OK) {
        return data_status;
    }
    SecKeychainRef keychain = NULL;
    OSStatus status = ae_keychain_open_file(
        path,
        path_len,
        password,
        password_len,
        0,
        &keychain
    );
    if (status != errSecSuccess) {
        return ae_keychain_map_status(status);
    }
    int64_t result = ae_keychain_store_in(
        keychain,
        service,
        service_len,
        account,
        account_len,
        data,
        data_len
    );
    CFRelease(keychain);
    return result;
#else
    (void)path;
    (void)path_len;
    (void)password;
    (void)password_len;
    (void)service;
    (void)service_len;
    (void)account;
    (void)account_len;
    (void)data;
    (void)data_len;
    return AE_NET_KEYCHAIN_UNAVAILABLE;
#endif
}

int64_t ae_net_keychain_isolated_load(
    const uint8_t *path,
    size_t path_len,
    const uint8_t *password,
    size_t password_len,
    const uint8_t *service,
    size_t service_len,
    const uint8_t *account,
    size_t account_len,
    uint8_t *out,
    size_t out_cap
) {
#if AE_NET_KEYCHAIN_MACOS
    if (!ae_keychain_component_valid(service, service_len, AE_NET_KEYCHAIN_MAX_KEY_LEN)
        || !ae_keychain_component_valid(account, account_len, AE_NET_KEYCHAIN_MAX_KEY_LEN)) {
        return AE_NET_KEYCHAIN_INVALID_ARGUMENT;
    }
    SecKeychainRef keychain = NULL;
    OSStatus status = ae_keychain_open_file(
        path,
        path_len,
        password,
        password_len,
        0,
        &keychain
    );
    if (status != errSecSuccess) {
        return ae_keychain_map_status(status);
    }
    int64_t result = ae_keychain_load_in(
        keychain,
        service,
        service_len,
        account,
        account_len,
        out,
        out_cap
    );
    CFRelease(keychain);
    return result;
#else
    (void)path;
    (void)path_len;
    (void)password;
    (void)password_len;
    (void)service;
    (void)service_len;
    (void)account;
    (void)account_len;
    (void)out;
    (void)out_cap;
    return AE_NET_KEYCHAIN_UNAVAILABLE;
#endif
}

int64_t ae_net_keychain_isolated_delete(
    const uint8_t *path,
    size_t path_len,
    const uint8_t *password,
    size_t password_len,
    const uint8_t *service,
    size_t service_len,
    const uint8_t *account,
    size_t account_len
) {
#if AE_NET_KEYCHAIN_MACOS
    if (!ae_keychain_component_valid(service, service_len, AE_NET_KEYCHAIN_MAX_KEY_LEN)
        || !ae_keychain_component_valid(account, account_len, AE_NET_KEYCHAIN_MAX_KEY_LEN)) {
        return AE_NET_KEYCHAIN_INVALID_ARGUMENT;
    }
    SecKeychainRef keychain = NULL;
    OSStatus status = ae_keychain_open_file(
        path,
        path_len,
        password,
        password_len,
        0,
        &keychain
    );
    if (status != errSecSuccess) {
        return ae_keychain_map_status(status);
    }
    int64_t result = ae_keychain_delete_in(
        keychain,
        service,
        service_len,
        account,
        account_len
    );
    CFRelease(keychain);
    return result;
#else
    (void)path;
    (void)path_len;
    (void)password;
    (void)password_len;
    (void)service;
    (void)service_len;
    (void)account;
    (void)account_len;
    return AE_NET_KEYCHAIN_UNAVAILABLE;
#endif
}
