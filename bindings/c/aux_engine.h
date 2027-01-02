/*
 * C ABI for libae_embed_ffi (Aux Engine / Blood Engine).
 *
 * Function declarations match:
 *   blood build ae.embed.ffi --emit cdylib --emit-header <out.h> -o <lib>
 *
 * Pointer aliasing contract for @export functions and @c_fn callbacks:
 *   - Non-null `const` pointer and slice (`const T *`, `size_t`) parameters
 *     without inline interior mutability may overlap other read-only parameters,
 *     but their pointed-to bytes must not be modified through any other pointer
 *     (including `extern` callbacks, ambient globals, or other threads) for the
 *     duration of the call.
 *   - Non-null mutable pointer and slice (`T *`, `size_t`) parameters require
 *     exclusive access for the duration of the call: their pointed-to bytes
 *     must not be read or written through any other pointer. Entry wrappers trap
 *     pairwise overlap when at least one passed argument is writable, while
 *     callers must uphold call-wide immutability and exclusivity against
 *     ambient globals, `extern` callbacks, and other threads.
 */
#ifndef AUX_ENGINE_H
#define AUX_ENGINE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* ABI version returned by aux_engine_abi_version. */
#define AUX_ENGINE_ABI_VERSION 1

/* Host contract version returned by aux_engine_contract_version. */
#define AUX_ENGINE_CONTRACT_VERSION 3

/* Status codes returned by aux_engine_eval and aux_engine_host_roundtrip. */
#define AUX_ENGINE_OK 0
#define AUX_ENGINE_NULL_POINTER 1
#define AUX_ENGINE_INVALID_UTF8 2
#define AUX_ENGINE_TRUNCATED 3
#define AUX_ENGINE_EVAL_ERROR 4
#define AUX_ENGINE_INVALID_LENGTH 5
#define AUX_ENGINE_CONTRACT_ERROR 6

#ifdef __cplusplus
extern "C" {
#endif

/* Returns AUX_ENGINE_ABI_VERSION. */
extern uint32_t aux_engine_abi_version(void);

/* Returns AUX_ENGINE_CONTRACT_VERSION. */
extern uint16_t aux_engine_contract_version(void);

/*
 * Evaluate one UTF-8 JavaScript expression in a fresh realm.
 *
 * expression and expression_len are the source. A null expression pointer
 * returns AUX_ENGINE_NULL_POINTER. Bytes that are not UTF-8 return
 * AUX_ENGINE_INVALID_UTF8. A length above the slice limit returns
 * AUX_ENGINE_INVALID_LENGTH.
 *
 * out and capacity are the caller buffer. On AUX_ENGINE_OK the value bytes
 * are written with no trailing NUL and *out_len is that byte count. When the
 * value does not fit, out is left untouched, *out_len is the required size,
 * and the status is AUX_ENGINE_TRUNCATED.
 *
 * out_len must be non-null (uint64_t matches size_t on 64-bit native targets).
 * A null out pointer with capacity greater than zero returns
 * AUX_ENGINE_NULL_POINTER. A null out pointer with capacity zero is an empty
 * buffer.
 *
 * JavaScript exceptions and devtools failures return AUX_ENGINE_EVAL_ERROR.
 * The function does not panic.
 */
extern int32_t aux_engine_eval(
    const uint8_t *expression,
    size_t expression_len,
    uint8_t *out,
    size_t capacity,
    uint64_t *out_len);

/*
 * Drive the host contract round trip from C without exposing an engine type
 * and write a compact JSON summary into the caller buffer.
 *
 * Returns AUX_ENGINE_OK on success, AUX_ENGINE_NULL_POINTER if out_len is null
 * (or out is null with capacity > 0), AUX_ENGINE_TRUNCATED if capacity is too
 * small (setting *out_len to the required size), AUX_ENGINE_INVALID_LENGTH if
 * the output exceeds the slice limit, or AUX_ENGINE_CONTRACT_ERROR on failure.
 */
extern int32_t aux_engine_host_roundtrip(
    uint8_t *out,
    size_t capacity,
    uint64_t *out_len);

/*
 * Blood embedding runtime: a foreign thread registers its exit hook (its arena
 * is adopted by its first allocation), and every refused call leaves a zero
 * sentinel plus this thread's trap record.
 */
extern int32_t blood_thread_enter(void);
extern void blood_thread_leave(void);
extern int32_t blood_last_trap_code(void);
extern const char *blood_last_trap_msg(void);
extern int32_t blood_cdylib_last_trap(void);

#ifdef __cplusplus
}
#endif

#endif /* AUX_ENGINE_H */
