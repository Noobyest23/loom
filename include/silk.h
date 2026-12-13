/*
 * Silk Programming Language - C Embedding API Header
 *
 * Designed as a lightweight, embeddable scripting runtime alternative to Lua.
 * Provides multi-instance VM lifecycle, sandboxing, fuel limits, and bidirectional FFI.
 */

#ifndef SILK_H
#define SILK_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* ========================================================================= */
/* Opaque Types                                                              */
/* ========================================================================= */

/**
 * Opaque handle to an isolated Silk Virtual Machine instance.
 * Thread-safety: Each instance is self-contained. Distinct instances can run
 * concurrently on separate host threads.
 */
typedef struct SilkVM SilkVM;

/**
 * Opaque handle to a dynamic Silk Value (Null, Int, Float, Bool, String, etc.).
 */
typedef struct SilkValue SilkValue;

/**
 * Function signature for C native callbacks callable from Silk.
 *
 * @param vm Pointer to the calling SilkVM instance.
 * @param argc Number of arguments passed to the function.
 * @param argv Array of pointers to SilkValue arguments.
 * @return A newly allocated SilkValue* (caller VM takes ownership and frees).
 */
typedef SilkValue* (*SilkCNativeFn)(
    SilkVM* vm,
    size_t argc,
    const SilkValue* const* argv
);

/**
 * Destructor callback invoked when a SilkUserData object is dropped by the VM.
 */
typedef void (*SilkUserDataDestructor)(void* ptr);

/**
 * Execution engine type.
 */
typedef enum SilkEngineType {
    SILK_ENGINE_BYTECODE = 0,
    SILK_ENGINE_AST = 1,
} SilkEngineType;

/* ========================================================================= */
/* VM Lifecycle & Sandboxing                                                 */
/* ========================================================================= */

/**
 * Creates a new Silk VM with standard modules initialized (io, math, string,
 * list, map, json, time, random, builtin).
 *
 * @return A newly allocated SilkVM pointer. Must be freed with silk_free().
 */
SilkVM* silk_new(void);

/**
 * Creates a secure, sandboxed Silk VM with NO file/OS I/O capabilities.
 * Safe modules (math, string, list, map, json, time, random) are loaded.
 *
 * @return A newly allocated sandboxed SilkVM pointer. Must be freed with silk_free().
 */
SilkVM* silk_new_sandboxed(void);

/**
 * Destroys a Silk VM instance and frees all associated memory, heap objects,
 * and user data.
 */
void silk_free(SilkVM* vm);

/* ========================================================================= */
/* Script Execution & Control                                                */
/* ========================================================================= */

/**
 * Evaluates a string of Silk source code in the given VM instance.
 * Does not terminate the host process on script errors.
 *
 * @param vm Target VM instance.
 * @param source Null-terminated UTF-8 source string.
 * @return true on success, false on compile or runtime error.
 */
bool silk_eval(SilkVM* vm, const char* source);

/**
 * Reads and evaluates a Silk source file from disk.
 *
 * @param vm Target VM instance.
 * @param path Null-terminated file path.
 * @return true on success, false on error.
 */
bool silk_eval_file(SilkVM* vm, const char* path);

/**
 * Sets an instruction execution limit (fuel) to prevent runaway/infinite loops.
 *
 * @param vm Target VM instance.
 * @param limit Maximum number of bytecode/AST operations before aborting. 0 disables limit.
 */
void silk_set_instruction_limit(SilkVM* vm, uint64_t limit);

/**
 * Resets the VM's executed instruction counter back to 0.
 *
 * @param vm Target VM instance.
 */
void silk_reset_instruction_count(SilkVM* vm);

/**
 * Sets the maximum call stack depth (recursion limit) to prevent host thread stack overflow.
 *
 * @param vm Target VM instance.
 * @param depth Maximum call stack frames (default: 1024).
 */
void silk_set_max_call_depth(SilkVM* vm, size_t depth);

/**
 * Sets the execution engine for the VM instance (Bytecode or AST).
 *
 * @param vm Target VM instance.
 * @param engine Desired engine type (SILK_ENGINE_BYTECODE or SILK_ENGINE_AST).
 */
void silk_set_engine(SilkVM* vm, SilkEngineType engine);

/**
 * Configures whether the compiler automatically attempts to evaluate all functions with constant
 * arguments at compile time.
 *
 * @param vm Target VM instance.
 * @param enable True to automatically attempt constant evaluation; false to require explicit `const func`.
 */
void silk_set_auto_const_eval(SilkVM* vm, bool enable);

/**
 * Adds a filesystem directory to the module resolution search path (used by `import`).
 *
 * @param vm Target VM instance.
 * @param path Directory path to append to module search paths.
 * @return true on success.
 */
bool silk_add_module_path(SilkVM* vm, const char* path);

/**
 * Triggers an immediate cycle-collecting garbage collection cycle on the VM heap.
 *
 * @param vm Target VM instance.
 * @return Total bytes reclaimed/freed.
 */
size_t silk_gc_collect(SilkVM* vm);

/**
 * Pauses automatic allocation-triggered garbage collection.
 *
 * @param vm Target VM instance.
 */
void silk_gc_pause(SilkVM* vm);

/**
 * Resumes automatic garbage collection.
 *
 * @param vm Target VM instance.
 */
void silk_gc_resume(SilkVM* vm);

/**
 * Returns the total bytes currently allocated on the VM heap.
 *
 * @param vm Target VM instance.
 * @return Heap memory used in bytes.
 */
size_t silk_gc_memory_used(const SilkVM* vm);

/**
 * Copies the last error message recorded by the VM into a host-provided buffer.
 *
 * @param vm Target VM instance.
 * @param out_buf Buffer to receive the null-terminated error string.
 * @param max_len Maximum bytes to write into out_buf (including null terminator).
 * @return Number of bytes written (excluding null terminator).
 */
size_t silk_get_last_error_copy(const SilkVM* vm, char* out_buf, size_t max_len);

/* ========================================================================= */
/* Bidirectional Function Calls & Globals                                    */
/* ========================================================================= */

/**
 * Calls a Silk function stored in the VM globals.
 *
 * @param vm Target VM instance.
 * @param fn_name Name of the Silk function to call.
 * @param args Array of pointers to SilkValue arguments.
 * @param argc Number of arguments.
 * @param out_result Output pointer receiving the return value. Must be freed with silk_val_free().
 * @return true if call succeeded, false on error.
 */
bool silk_call(
    SilkVM* vm,
    const char* fn_name,
    const SilkValue* const* args,
    size_t argc,
    SilkValue** out_result
);

/**
 * Registers a native C callback function as a global callable in the VM.
 *
 * @param vm Target VM instance.
 * @param name Variable identifier for the function in Silk.
 * @param func C callback function pointer.
 * @param description Documentation string for the function.
 * @return true on success.
 */
bool silk_register_c_fn(
    SilkVM* vm,
    const char* name,
    SilkCNativeFn func,
    const char* description
);

/**
 * Binds a method to a specific UserData type ID. When scripts call `user_obj.method(args...)`,
 * the method is invoked with `user_obj` automatically passed as the first argument (argv[0]).
 *
 * @param vm Target VM instance.
 * @param type_id Type ID of the target UserData objects.
 * @param name Method name accessible via dot notation in Silk.
 * @param func C callback function pointer.
 * @param description Documentation string for the method.
 * @return true on success.
 */
bool silk_register_userdata_method(
    SilkVM* vm,
    size_t type_id,
    const char* name,
    SilkCNativeFn func,
    const char* description
);

/**
 * Sets or creates a global variable in the VM.
 *
 * @param vm Target VM instance.
 * @param name Variable identifier.
 * @param val Value to assign (deep-copied by VM).
 * @return true on success.
 */
bool silk_set_global(SilkVM* vm, const char* name, const SilkValue* val);

/**
 * Retrieves a global variable by name from the VM.
 *
 * @param vm Target VM instance.
 * @param name Variable identifier.
 * @return A newly allocated copy of the SilkValue*, or NULL if not found.
 *         Must be freed with silk_val_free().
 */
SilkValue* silk_get_global(SilkVM* vm, const char* name);

/**
 * Evaluates a string of Silk source code in an isolated per-script environment.
 *
 * @param vm Target VM instance.
 * @param script_name Identifier for this script (e.g., "player.silk" or "player").
 * @param source Null-terminated UTF-8 source string.
 * @return true on success, false on error.
 */
bool silk_eval_script(SilkVM* vm, const char* script_name, const char* source);

/**
 * Checks whether an isolated script environment exists in the VM.
 *
 * @param vm Target VM instance.
 * @param script_name Identifier for the script.
 * @return true if script environment exists, false otherwise.
 */
bool silk_has_script(const SilkVM* vm, const char* script_name);

/**
 * Retrieves a variable from a specific script's isolated environment.
 *
 * @param vm Target VM instance.
 * @param script_name Identifier for the script.
 * @param var_name Variable identifier within the script.
 * @return A newly allocated copy of the SilkValue*, or NULL if not found.
 *         Must be freed with silk_val_free().
 */
SilkValue* silk_get_script_variable(SilkVM* vm, const char* script_name, const char* var_name);

/**
 * Sets or mutates a variable in a specific script's isolated environment.
 *
 * @param vm Target VM instance.
 * @param script_name Identifier for the script.
 * @param var_name Variable identifier within the script.
 * @param val Value to assign (deep-copied by VM).
 * @return true on success.
 */
bool silk_set_script_variable(SilkVM* vm, const char* script_name, const char* var_name, const SilkValue* val);

/**
 * Calls a function defined in a specific script's isolated environment.
 *
 * @param vm Target VM instance.
 * @param script_name Identifier for the script.
 * @param fn_name Function identifier within the script.
 * @param args Array of pointers to SilkValue arguments.
 * @param argc Number of arguments.
 * @param out_result Output pointer receiving the return value. Must be freed with silk_val_free().
 * @return true if call succeeded, false on error.
 */
bool silk_call_script_fn(
    SilkVM* vm,
    const char* script_name,
    const char* fn_name,
    const SilkValue* const* args,
    size_t argc,
    SilkValue** out_result
);

/* ========================================================================= */
/* SilkValue Constructors & Accessors                                        */
/* ========================================================================= */

SilkValue* silk_val_new_null(void);
SilkValue* silk_val_new_int(int32_t val);
SilkValue* silk_val_new_float(float val);
SilkValue* silk_val_new_bool(int val);
SilkValue* silk_val_new_string(const char* val);

/**
 * Creates a Silk UserData value wrapping an arbitrary host C pointer with an
 * optional cleanup destructor and type identifier.
 */
SilkValue* silk_val_new_userdata(
    void* ptr,
    size_t type_id,
    SilkUserDataDestructor destructor
);

/**
 * Frees a SilkValue pointer allocated by the host or returned by silk_call/silk_get_global.
 */
void silk_val_free(SilkValue* val);

int32_t silk_val_as_int(const SilkValue* val);
float silk_val_as_float(const SilkValue* val);
int silk_val_as_bool(const SilkValue* val);

/**
 * Copies the string representation of a SilkValue::String into a host buffer.
 *
 * @return Number of bytes copied (excluding null terminator).
 */
size_t silk_val_as_string_copy(const SilkValue* val, char* out_buf, size_t max_len);

/**
 * Extracts the underlying raw pointer from a SilkUserData value.
 *
 * @param val Target SilkValue.
 * @param expected_type_id Type tag to match against.
 * @return The underlying host pointer, or NULL if type tag mismatches or value is not UserData.
 */
void* silk_val_as_userdata(const SilkValue* val, size_t expected_type_id);

/* ========================================================================= */
/* Virtual Filesystem (VFS) Hooks                                            */
/* ========================================================================= */

typedef char* (*SilkCReadFn)(const char* path, void* userdata);
typedef int (*SilkCWriteFn)(const char* path, const char* content, void* userdata);
typedef int (*SilkCExistsFn)(const char* path, void* userdata);

void silk_set_vfs(
    SilkVM* vm,
    SilkCReadFn read_fn,
    SilkCWriteFn write_fn,
    SilkCExistsFn exists_fn,
    void* userdata
);

#ifdef __cplusplus
}
#endif

#endif /* SILK_H */
