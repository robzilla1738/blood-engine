// C shim for the Vulkan 1.3 native backend of `ae-gpu`.
//
// Mirrors the Rust reference implementation in `crates/ae-gpu/src/vulkan/mod.rs`:
// `libvulkan.so.1` is loaded with dlopen/dlsym, and a surfaceless Vulkan 1.3
// instance, physical device with a combined graphics+compute queue family,
// logical device, host-visible buffers, SPIR-V shader modules, and compute
// pipelines are driven through Vulkan core entry points. No Vulkan SDK headers
// or link-time Vulkan dependency are required.
//
// Blood reaches this bridge only through the safe `VulkanFfi` extern service;
// no raw pointers or unsafe operations exist in Blood. Handles are opaque
// `uint64_t` values owned by the caller until the matching `*_release` call.
// The device is reference-counted so child objects keep the Vulkan device and
// loader mapped until the last released handle (matching the Rust `Rc` order).
//
// The graphics pipeline, texture, and render-pass entry points preserve the
// Rust compile-time backend's explicit typed milestone errors instead of
// faking execution. Off Linux the bridge compiles to the same symbol set with
// stubs, returning `2` (backend unavailable) from loader/device creation.

#include <stddef.h>
#include <stdint.h>

#if defined(__linux__)

#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef int32_t VkResult;
typedef uint32_t VkBool32;
typedef void *VkInstance;
typedef void *VkPhysicalDevice;
typedef void *VkDevice;
typedef void *VkQueue;
typedef void *VkCommandBuffer;
typedef uint64_t VkDeviceMemory;
typedef uint64_t VkBuffer;
typedef uint64_t VkShaderModule;
typedef uint64_t VkPipeline;
typedef uint64_t VkPipelineLayout;
typedef uint64_t VkDescriptorSetLayout;
typedef uint64_t VkDescriptorPool;
typedef uint64_t VkDescriptorSet;
typedef uint64_t VkCommandPool;

enum {
    AE_VK_SUCCESS = 0,
    AE_VK_INCOMPLETE = 5,
    AE_VK_STRUCTURE_TYPE_APPLICATION_INFO = 0,
    AE_VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO = 1,
    AE_VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO = 2,
    AE_VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO = 3,
    AE_VK_STRUCTURE_TYPE_SUBMIT_INFO = 4,
    AE_VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO = 5,
    AE_VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE = 6,
    AE_VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO = 12,
    AE_VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO = 16,
    AE_VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO = 18,
    AE_VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO = 29,
    AE_VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO = 30,
    AE_VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO = 32,
    AE_VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO = 33,
    AE_VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO = 34,
    AE_VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET = 35,
    AE_VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO = 39,
    AE_VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO = 40,
    AE_VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO = 42,
    AE_VK_QUEUE_GRAPHICS_BIT = 1,
    AE_VK_QUEUE_COMPUTE_BIT = 2,
    AE_VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT = 1,
    AE_VK_MEMORY_PROPERTY_HOST_COHERENT_BIT = 4,
    AE_VK_DESCRIPTOR_TYPE_STORAGE_BUFFER = 7,
    AE_VK_SHADER_STAGE_COMPUTE_BIT = 0x20,
    AE_VK_PIPELINE_BIND_POINT_COMPUTE = 1,
    AE_VK_COMMAND_POOL_CREATE_TRANSIENT_BIT = 1,
    AE_VK_COMMAND_BUFFER_LEVEL_PRIMARY = 0,
    AE_VK_API_VERSION_1_3 = (1u << 22) | (3u << 12),
    AE_VK_SPIRV_MAGIC = 0x07230203u
};

#define AE_VK_WHOLE_SIZE UINT64_MAX

typedef struct {
    uint32_t s_type;
    const void *p_next;
    const char *p_application_name;
    uint32_t application_version;
    const char *p_engine_name;
    uint32_t engine_version;
    uint32_t api_version;
} VkApplicationInfo;

typedef struct {
    uint32_t s_type;
    const void *p_next;
    uint32_t flags;
    const VkApplicationInfo *p_application_info;
    uint32_t enabled_layer_count;
    const char *const *pp_enabled_layer_names;
    uint32_t enabled_extension_count;
    const char *const *pp_enabled_extension_names;
} VkInstanceCreateInfo;

typedef struct {
    uint32_t width;
    uint32_t height;
    uint32_t depth;
} VkExtent3D;

typedef struct {
    uint32_t queue_flags;
    uint32_t queue_count;
    uint32_t timestamp_valid_bits;
    VkExtent3D min_image_transfer_granularity;
} VkQueueFamilyProperties;

typedef struct {
    uint32_t property_flags;
    uint32_t heap_index;
} VkMemoryType;

typedef struct {
    uint64_t size;
    uint32_t flags;
} VkMemoryHeap;

typedef struct {
    uint32_t type_count;
    VkMemoryType types[32];
    uint32_t heap_count;
    VkMemoryHeap heaps[16];
} VkPhysicalDeviceMemoryProperties;

typedef struct {
    uint32_t s_type;
    const void *p_next;
    uint32_t flags;
    uint32_t queue_family_index;
    uint32_t queue_count;
    const float *p_queue_priorities;
} VkDeviceQueueCreateInfo;

typedef struct {
    uint32_t s_type;
    const void *p_next;
    uint32_t flags;
    uint32_t queue_create_info_count;
    const VkDeviceQueueCreateInfo *p_queue_create_infos;
    uint32_t enabled_layer_count;
    const char *const *pp_enabled_layer_names;
    uint32_t enabled_extension_count;
    const char *const *pp_enabled_extension_names;
    const void *p_enabled_features;
} VkDeviceCreateInfo;

typedef struct {
    uint32_t s_type;
    const void *p_next;
    uint32_t flags;
    uint64_t size;
    uint32_t usage;
    uint32_t sharing_mode;
    uint32_t queue_family_index_count;
    const uint32_t *p_queue_family_indices;
} VkBufferCreateInfo;

typedef struct {
    uint64_t size;
    uint64_t alignment;
    uint32_t memory_type_bits;
} VkMemoryRequirements;

typedef struct {
    uint32_t s_type;
    const void *p_next;
    uint64_t allocation_size;
    uint32_t memory_type_index;
} VkMemoryAllocateInfo;

typedef struct {
    uint32_t s_type;
    const void *p_next;
    VkDeviceMemory memory;
    uint64_t offset;
    uint64_t size;
} VkMappedMemoryRange;

typedef struct {
    uint32_t s_type;
    const void *p_next;
    uint32_t flags;
    size_t code_size;
    const uint32_t *p_code;
} VkShaderModuleCreateInfo;

typedef struct {
    uint32_t binding;
    uint32_t descriptor_type;
    uint32_t descriptor_count;
    uint32_t stage_flags;
    const void *p_immutable_samplers;
} VkDescriptorSetLayoutBinding;

typedef struct {
    uint32_t s_type;
    const void *p_next;
    uint32_t flags;
    uint32_t binding_count;
    const VkDescriptorSetLayoutBinding *p_bindings;
} VkDescriptorSetLayoutCreateInfo;

typedef struct {
    uint32_t s_type;
    const void *p_next;
    uint32_t flags;
    uint32_t set_layout_count;
    const VkDescriptorSetLayout *p_set_layouts;
    uint32_t push_constant_range_count;
    const void *p_push_constant_ranges;
} VkPipelineLayoutCreateInfo;

typedef struct {
    uint32_t s_type;
    const void *p_next;
    uint32_t flags;
    uint32_t stage;
    VkShaderModule module;
    const char *p_name;
    const void *p_specialization_info;
} VkPipelineShaderStageCreateInfo;

typedef struct {
    uint32_t s_type;
    const void *p_next;
    uint32_t flags;
    VkPipelineShaderStageCreateInfo stage;
    VkPipelineLayout layout;
    VkPipeline base_pipeline_handle;
    int32_t base_pipeline_index;
} VkComputePipelineCreateInfo;

typedef struct {
    uint32_t ty;
    uint32_t descriptor_count;
} VkDescriptorPoolSize;

typedef struct {
    uint32_t s_type;
    const void *p_next;
    uint32_t flags;
    uint32_t max_sets;
    uint32_t pool_size_count;
    const VkDescriptorPoolSize *p_pool_sizes;
} VkDescriptorPoolCreateInfo;

typedef struct {
    uint32_t s_type;
    const void *p_next;
    VkDescriptorPool descriptor_pool;
    uint32_t descriptor_set_count;
    const VkDescriptorSetLayout *p_set_layouts;
} VkDescriptorSetAllocateInfo;

typedef struct {
    VkBuffer buffer;
    uint64_t offset;
    uint64_t range;
} VkDescriptorBufferInfo;

typedef struct {
    uint32_t s_type;
    const void *p_next;
    VkDescriptorSet dst_set;
    uint32_t dst_binding;
    uint32_t dst_array_element;
    uint32_t descriptor_count;
    uint32_t descriptor_type;
    const void *p_image_info;
    const VkDescriptorBufferInfo *p_buffer_info;
    const void *p_texel_buffer_view;
} VkWriteDescriptorSet;

typedef struct {
    uint32_t s_type;
    const void *p_next;
    uint32_t flags;
    uint32_t queue_family_index;
} VkCommandPoolCreateInfo;

typedef struct {
    uint32_t s_type;
    const void *p_next;
    VkCommandPool command_pool;
    uint32_t level;
    uint32_t command_buffer_count;
} VkCommandBufferAllocateInfo;

typedef struct {
    uint32_t s_type;
    const void *p_next;
    uint32_t flags;
    const void *p_inheritance_info;
} VkCommandBufferBeginInfo;

typedef struct {
    uint32_t s_type;
    const void *p_next;
    uint32_t wait_semaphore_count;
    const void *p_wait_semaphores;
    const uint32_t *p_wait_dst_stage_mask;
    uint32_t command_buffer_count;
    const VkCommandBuffer *p_command_buffers;
    uint32_t signal_semaphore_count;
    const void *p_signal_semaphores;
} VkSubmitInfo;

typedef VkResult (*PFN_vkCreateInstance)(
    const VkInstanceCreateInfo *,
    const void *,
    VkInstance *
);
typedef void (*PFN_vkDestroyInstance)(VkInstance, const void *);
typedef VkResult (*PFN_vkEnumeratePhysicalDevices)(
    VkInstance,
    uint32_t *,
    VkPhysicalDevice *
);
typedef void (*PFN_vkGetPhysicalDeviceQueueFamilyProperties)(
    VkPhysicalDevice,
    uint32_t *,
    VkQueueFamilyProperties *
);
typedef void (*PFN_vkGetPhysicalDeviceMemoryProperties)(
    VkPhysicalDevice,
    VkPhysicalDeviceMemoryProperties *
);
typedef VkResult (*PFN_vkCreateDevice)(
    VkPhysicalDevice,
    const VkDeviceCreateInfo *,
    const void *,
    VkDevice *
);
typedef void (*PFN_vkDestroyDevice)(VkDevice, const void *);
typedef void (*PFN_vkGetDeviceQueue)(VkDevice, uint32_t, uint32_t, VkQueue *);
typedef VkResult (*PFN_vkCreateBuffer)(
    VkDevice,
    const VkBufferCreateInfo *,
    const void *,
    VkBuffer *
);
typedef void (*PFN_vkDestroyBuffer)(VkDevice, VkBuffer, const void *);
typedef void (*PFN_vkGetBufferMemoryRequirements)(
    VkDevice,
    VkBuffer,
    VkMemoryRequirements *
);
typedef VkResult (*PFN_vkAllocateMemory)(
    VkDevice,
    const VkMemoryAllocateInfo *,
    const void *,
    VkDeviceMemory *
);
typedef void (*PFN_vkFreeMemory)(VkDevice, VkDeviceMemory, const void *);
typedef VkResult (*PFN_vkBindBufferMemory)(
    VkDevice,
    VkBuffer,
    VkDeviceMemory,
    uint64_t
);
typedef VkResult (*PFN_vkMapMemory)(
    VkDevice,
    VkDeviceMemory,
    uint64_t,
    uint64_t,
    uint32_t,
    void **
);
typedef void (*PFN_vkUnmapMemory)(VkDevice, VkDeviceMemory);
typedef VkResult (*PFN_vkFlushMappedMemoryRanges)(
    VkDevice,
    uint32_t,
    const VkMappedMemoryRange *
);
typedef VkResult (*PFN_vkInvalidateMappedMemoryRanges)(
    VkDevice,
    uint32_t,
    const VkMappedMemoryRange *
);
typedef VkResult (*PFN_vkCreateShaderModule)(
    VkDevice,
    const VkShaderModuleCreateInfo *,
    const void *,
    VkShaderModule *
);
typedef void (*PFN_vkDestroyShaderModule)(VkDevice, VkShaderModule, const void *);
typedef VkResult (*PFN_vkCreateDescriptorSetLayout)(
    VkDevice,
    const VkDescriptorSetLayoutCreateInfo *,
    const void *,
    VkDescriptorSetLayout *
);
typedef void (*PFN_vkDestroyDescriptorSetLayout)(
    VkDevice,
    VkDescriptorSetLayout,
    const void *
);
typedef VkResult (*PFN_vkCreatePipelineLayout)(
    VkDevice,
    const VkPipelineLayoutCreateInfo *,
    const void *,
    VkPipelineLayout *
);
typedef void (*PFN_vkDestroyPipelineLayout)(
    VkDevice,
    VkPipelineLayout,
    const void *
);
typedef VkResult (*PFN_vkCreateComputePipelines)(
    VkDevice,
    uint64_t,
    uint32_t,
    const VkComputePipelineCreateInfo *,
    const void *,
    VkPipeline *
);
typedef void (*PFN_vkDestroyPipeline)(VkDevice, VkPipeline, const void *);
typedef VkResult (*PFN_vkCreateDescriptorPool)(
    VkDevice,
    const VkDescriptorPoolCreateInfo *,
    const void *,
    VkDescriptorPool *
);
typedef void (*PFN_vkDestroyDescriptorPool)(
    VkDevice,
    VkDescriptorPool,
    const void *
);
typedef VkResult (*PFN_vkAllocateDescriptorSets)(
    VkDevice,
    const VkDescriptorSetAllocateInfo *,
    VkDescriptorSet *
);
typedef void (*PFN_vkUpdateDescriptorSets)(
    VkDevice,
    uint32_t,
    const VkWriteDescriptorSet *,
    uint32_t,
    const void *
);
typedef VkResult (*PFN_vkCreateCommandPool)(
    VkDevice,
    const VkCommandPoolCreateInfo *,
    const void *,
    VkCommandPool *
);
typedef void (*PFN_vkDestroyCommandPool)(VkDevice, VkCommandPool, const void *);
typedef VkResult (*PFN_vkAllocateCommandBuffers)(
    VkDevice,
    const VkCommandBufferAllocateInfo *,
    VkCommandBuffer *
);
typedef void (*PFN_vkFreeCommandBuffers)(
    VkDevice,
    VkCommandPool,
    uint32_t,
    const VkCommandBuffer *
);
typedef VkResult (*PFN_vkBeginCommandBuffer)(
    VkCommandBuffer,
    const VkCommandBufferBeginInfo *
);
typedef VkResult (*PFN_vkEndCommandBuffer)(VkCommandBuffer);
typedef void (*PFN_vkCmdBindPipeline)(VkCommandBuffer, uint32_t, VkPipeline);
typedef void (*PFN_vkCmdBindDescriptorSets)(
    VkCommandBuffer,
    uint32_t,
    VkPipelineLayout,
    uint32_t,
    uint32_t,
    const VkDescriptorSet *,
    uint32_t,
    const uint32_t *
);
typedef void (*PFN_vkCmdDispatch)(VkCommandBuffer, uint32_t, uint32_t, uint32_t);
typedef VkResult (*PFN_vkQueueSubmit)(
    VkQueue,
    uint32_t,
    const VkSubmitInfo *,
    uint64_t
);
typedef VkResult (*PFN_vkQueueWaitIdle)(VkQueue);

typedef struct {
    void *library;
    PFN_vkCreateInstance create_instance;
    PFN_vkDestroyInstance destroy_instance;
    PFN_vkEnumeratePhysicalDevices enumerate_physical_devices;
    PFN_vkGetPhysicalDeviceQueueFamilyProperties queue_family_properties;
    PFN_vkGetPhysicalDeviceMemoryProperties memory_properties;
    PFN_vkCreateDevice create_device;
    PFN_vkDestroyDevice destroy_device;
    PFN_vkGetDeviceQueue get_device_queue;
    PFN_vkCreateBuffer create_buffer;
    PFN_vkDestroyBuffer destroy_buffer;
    PFN_vkGetBufferMemoryRequirements buffer_memory_requirements;
    PFN_vkAllocateMemory allocate_memory;
    PFN_vkFreeMemory free_memory;
    PFN_vkBindBufferMemory bind_buffer_memory;
    PFN_vkMapMemory map_memory;
    PFN_vkUnmapMemory unmap_memory;
    PFN_vkFlushMappedMemoryRanges flush_memory;
    PFN_vkInvalidateMappedMemoryRanges invalidate_memory;
    PFN_vkCreateShaderModule create_shader_module;
    PFN_vkDestroyShaderModule destroy_shader_module;
    PFN_vkCreateDescriptorSetLayout create_descriptor_set_layout;
    PFN_vkDestroyDescriptorSetLayout destroy_descriptor_set_layout;
    PFN_vkCreatePipelineLayout create_pipeline_layout;
    PFN_vkDestroyPipelineLayout destroy_pipeline_layout;
    PFN_vkCreateComputePipelines create_compute_pipelines;
    PFN_vkDestroyPipeline destroy_pipeline;
    PFN_vkCreateDescriptorPool create_descriptor_pool;
    PFN_vkDestroyDescriptorPool destroy_descriptor_pool;
    PFN_vkAllocateDescriptorSets allocate_descriptor_sets;
    PFN_vkUpdateDescriptorSets update_descriptor_sets;
    PFN_vkCreateCommandPool create_command_pool;
    PFN_vkDestroyCommandPool destroy_command_pool;
    PFN_vkAllocateCommandBuffers allocate_command_buffers;
    PFN_vkFreeCommandBuffers free_command_buffers;
    PFN_vkBeginCommandBuffer begin_command_buffer;
    PFN_vkEndCommandBuffer end_command_buffer;
    PFN_vkCmdBindPipeline cmd_bind_pipeline;
    PFN_vkCmdBindDescriptorSets cmd_bind_descriptor_sets;
    PFN_vkCmdDispatch cmd_dispatch;
    PFN_vkQueueSubmit queue_submit;
    PFN_vkQueueWaitIdle queue_wait_idle;
} ae_vk_api;

typedef struct {
    ae_vk_api api;
    VkInstance instance;
    VkDevice device;
    VkQueue queue;
    uint32_t queue_family_index;
    VkPhysicalDeviceMemoryProperties memory_properties;
    size_t refs;
} ae_vk_device;

typedef struct {
    ae_vk_device *device;
    VkShaderModule module;
} ae_vk_shader_library;

typedef struct {
    ae_vk_device *device;
    VkPipeline pipeline;
    VkPipelineLayout layout;
    VkDescriptorSetLayout descriptor_layout;
} ae_vk_compute_pipeline;

typedef struct {
    ae_vk_device *device;
    VkBuffer buffer;
    VkDeviceMemory memory;
    uint64_t len;
    int coherent;
} ae_vk_buffer;

static _Thread_local char ae_vk_error_text[8192];

static inline uint64_t ae_vk_u64(const void *ptr) {
    return (uint64_t)(uintptr_t)ptr;
}

static inline void *ae_vk_ptr(uint64_t raw) {
    return (void *)(uintptr_t)raw;
}

static void ae_vk_clear_error(void) {
    ae_vk_error_text[0] = '\0';
}

static void ae_vk_set_error_text(const char *text) {
    if (text == NULL) {
        text = "unknown Vulkan error";
    }
    snprintf(ae_vk_error_text, sizeof(ae_vk_error_text), "%s", text);
}

static void ae_vk_set_error_prefixed(const char *prefix, const char *detail) {
    if (detail == NULL || detail[0] == '\0') {
        snprintf(ae_vk_error_text, sizeof(ae_vk_error_text), "%s", prefix);
        return;
    }
    snprintf(ae_vk_error_text, sizeof(ae_vk_error_text), "%s%s", prefix, detail);
}

static void ae_vk_set_vk_error(const char *operation, VkResult result) {
    snprintf(
        ae_vk_error_text,
        sizeof(ae_vk_error_text),
        "%s failed with VkResult %d",
        operation,
        (int)result
    );
}

_Static_assert(
    sizeof(void (*)(void)) == sizeof(void *),
    "POSIX dlsym function pointer representation requires equal pointer sizes"
);

#define AE_VK_LOAD(field, name)                                                   \
    do {                                                                          \
        void *symbol = dlsym(api->library, name);                                 \
        if (symbol == NULL) {                                                     \
            ae_vk_set_error_prefixed("Vulkan loader missing symbol ", name);      \
            dlclose(api->library);                                                \
            api->library = NULL;                                                  \
            return 1;                                                             \
        }                                                                         \
        memcpy(&api->field, &symbol, sizeof(symbol));                             \
    } while (0)

static int32_t ae_vk_api_load_path(ae_vk_api *api, const char *soname) {
    memset(api, 0, sizeof(*api));
    if (soname == NULL || soname[0] == '\0') {
        soname = "libvulkan.so.1";
    }
    api->library = dlopen(soname, RTLD_NOW);
    if (api->library == NULL) {
        if (strcmp(soname, "libvulkan.so.1") == 0) {
            ae_vk_set_error_text("libvulkan.so.1 is not installed or not loadable");
        } else {
            snprintf(
                ae_vk_error_text,
                sizeof(ae_vk_error_text),
                "Vulkan loader %s is not installed or not loadable",
                soname
            );
        }
        return 2;
    }
    AE_VK_LOAD(create_instance, "vkCreateInstance");
    AE_VK_LOAD(destroy_instance, "vkDestroyInstance");
    AE_VK_LOAD(enumerate_physical_devices, "vkEnumeratePhysicalDevices");
    AE_VK_LOAD(queue_family_properties, "vkGetPhysicalDeviceQueueFamilyProperties");
    AE_VK_LOAD(memory_properties, "vkGetPhysicalDeviceMemoryProperties");
    AE_VK_LOAD(create_device, "vkCreateDevice");
    AE_VK_LOAD(destroy_device, "vkDestroyDevice");
    AE_VK_LOAD(get_device_queue, "vkGetDeviceQueue");
    AE_VK_LOAD(create_buffer, "vkCreateBuffer");
    AE_VK_LOAD(destroy_buffer, "vkDestroyBuffer");
    AE_VK_LOAD(buffer_memory_requirements, "vkGetBufferMemoryRequirements");
    AE_VK_LOAD(allocate_memory, "vkAllocateMemory");
    AE_VK_LOAD(free_memory, "vkFreeMemory");
    AE_VK_LOAD(bind_buffer_memory, "vkBindBufferMemory");
    AE_VK_LOAD(map_memory, "vkMapMemory");
    AE_VK_LOAD(unmap_memory, "vkUnmapMemory");
    AE_VK_LOAD(flush_memory, "vkFlushMappedMemoryRanges");
    AE_VK_LOAD(invalidate_memory, "vkInvalidateMappedMemoryRanges");
    AE_VK_LOAD(create_shader_module, "vkCreateShaderModule");
    AE_VK_LOAD(destroy_shader_module, "vkDestroyShaderModule");
    AE_VK_LOAD(create_descriptor_set_layout, "vkCreateDescriptorSetLayout");
    AE_VK_LOAD(destroy_descriptor_set_layout, "vkDestroyDescriptorSetLayout");
    AE_VK_LOAD(create_pipeline_layout, "vkCreatePipelineLayout");
    AE_VK_LOAD(destroy_pipeline_layout, "vkDestroyPipelineLayout");
    AE_VK_LOAD(create_compute_pipelines, "vkCreateComputePipelines");
    AE_VK_LOAD(destroy_pipeline, "vkDestroyPipeline");
    AE_VK_LOAD(create_descriptor_pool, "vkCreateDescriptorPool");
    AE_VK_LOAD(destroy_descriptor_pool, "vkDestroyDescriptorPool");
    AE_VK_LOAD(allocate_descriptor_sets, "vkAllocateDescriptorSets");
    AE_VK_LOAD(update_descriptor_sets, "vkUpdateDescriptorSets");
    AE_VK_LOAD(create_command_pool, "vkCreateCommandPool");
    AE_VK_LOAD(destroy_command_pool, "vkDestroyCommandPool");
    AE_VK_LOAD(allocate_command_buffers, "vkAllocateCommandBuffers");
    AE_VK_LOAD(free_command_buffers, "vkFreeCommandBuffers");
    AE_VK_LOAD(begin_command_buffer, "vkBeginCommandBuffer");
    AE_VK_LOAD(end_command_buffer, "vkEndCommandBuffer");
    AE_VK_LOAD(cmd_bind_pipeline, "vkCmdBindPipeline");
    AE_VK_LOAD(cmd_bind_descriptor_sets, "vkCmdBindDescriptorSets");
    AE_VK_LOAD(cmd_dispatch, "vkCmdDispatch");
    AE_VK_LOAD(queue_submit, "vkQueueSubmit");
    AE_VK_LOAD(queue_wait_idle, "vkQueueWaitIdle");
    return 0;
}

static int32_t ae_vk_api_load(ae_vk_api *api) {
    return ae_vk_api_load_path(api, "libvulkan.so.1");
}

#undef AE_VK_LOAD

static void ae_vk_device_destroy(ae_vk_device *device) {
    if (device == NULL) {
        return;
    }
    if (device->device != NULL) {
        device->api.destroy_device(device->device, NULL);
        device->device = NULL;
    }
    if (device->instance != NULL) {
        device->api.destroy_instance(device->instance, NULL);
        device->instance = NULL;
    }
    if (device->api.library != NULL) {
        dlclose(device->api.library);
        device->api.library = NULL;
    }
    free(device);
}

static void ae_vk_device_ref(ae_vk_device *device) {
    if (device != NULL) {
        device->refs += 1;
    }
}

static void ae_vk_device_unref(ae_vk_device *device) {
    if (device == NULL) {
        return;
    }
    if (device->refs > 1) {
        device->refs -= 1;
        return;
    }
    ae_vk_device_destroy(device);
}

static int32_t ae_vk_choose_memory_type(
    const VkPhysicalDeviceMemoryProperties *properties,
    uint32_t type_bits,
    uint32_t required,
    uint32_t *out_index
) {
    for (uint32_t index = 0; index < properties->type_count && index < 32; index++) {
        if ((type_bits & (1u << index)) != 0
            && (properties->types[index].property_flags & required) == required) {
            *out_index = index;
            return 1;
        }
    }
    return 0;
}

static int32_t ae_vk_buffer_write_bytes(
    ae_vk_buffer *buffer,
    uint64_t offset,
    const uint8_t *bytes,
    size_t len
) {
    if (offset > buffer->len || (uint64_t)len > buffer->len - offset) {
        ae_vk_set_error_text("Vulkan buffer write range exceeds allocation");
        return 0;
    }
    // Spec: Vulkan 1.3 VUID-vkMapMemory-size-00680 requires `size` to be non-zero.
    if (len == 0) {
        return 1;
    }
    if (bytes == NULL) {
        ae_vk_set_error_text("Vulkan buffer write pointer is null");
        return 0;
    }
    ae_vk_device *device = buffer->device;
    void *mapped = NULL;
    VkResult result = device->api.map_memory(
        device->device,
        buffer->memory,
        0,
        AE_VK_WHOLE_SIZE,
        0,
        &mapped
    );
    if (result != AE_VK_SUCCESS) {
        ae_vk_set_vk_error("vkMapMemory", result);
        return 0;
    }
    if (mapped == NULL) {
        device->api.unmap_memory(device->device, buffer->memory);
        ae_vk_set_error_text("vkMapMemory returned null pointer");
        return 0;
    }
    memcpy((uint8_t *)mapped + offset, bytes, len);
    int32_t ok = 1;
    if (!buffer->coherent) {
        VkMappedMemoryRange range;
        memset(&range, 0, sizeof(range));
        range.s_type = AE_VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE;
        range.memory = buffer->memory;
        range.offset = 0;
        range.size = AE_VK_WHOLE_SIZE;
        result = device->api.flush_memory(device->device, 1, &range);
        if (result != AE_VK_SUCCESS) {
            ae_vk_set_vk_error("vkFlushMappedMemoryRanges", result);
            ok = 0;
        }
    }
    device->api.unmap_memory(device->device, buffer->memory);
    return ok;
}

static int32_t ae_vk_buffer_read_bytes(
    ae_vk_buffer *buffer,
    uint64_t offset,
    uint8_t *out,
    size_t len
) {
    if (offset > buffer->len || (uint64_t)len > buffer->len - offset) {
        ae_vk_set_error_text("Vulkan buffer read range exceeds allocation");
        return 0;
    }
    // Spec: Vulkan 1.3 VUID-vkMapMemory-size-00680 requires `size` to be non-zero.
    if (len == 0) {
        return 1;
    }
    if (out == NULL) {
        ae_vk_set_error_text("Vulkan buffer read pointer is null");
        return 0;
    }
    ae_vk_device *device = buffer->device;
    void *mapped = NULL;
    VkResult result = device->api.map_memory(
        device->device,
        buffer->memory,
        0,
        AE_VK_WHOLE_SIZE,
        0,
        &mapped
    );
    if (result != AE_VK_SUCCESS) {
        ae_vk_set_vk_error("vkMapMemory", result);
        return 0;
    }
    if (mapped == NULL) {
        device->api.unmap_memory(device->device, buffer->memory);
        ae_vk_set_error_text("vkMapMemory returned null pointer");
        return 0;
    }
    int32_t ok = 1;
    if (!buffer->coherent) {
        // Spec: Vulkan 1.3 VUID-VkMappedMemoryRange-memory-00684 requires memory
        // to be host-mapped BEFORE calling `vkInvalidateMappedMemoryRanges`.
        VkMappedMemoryRange range;
        memset(&range, 0, sizeof(range));
        range.s_type = AE_VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE;
        range.memory = buffer->memory;
        range.offset = 0;
        range.size = AE_VK_WHOLE_SIZE;
        result = device->api.invalidate_memory(device->device, 1, &range);
        if (result != AE_VK_SUCCESS) {
            ae_vk_set_vk_error("vkInvalidateMappedMemoryRanges", result);
            ok = 0;
        }
    }
    if (ok) {
        memcpy(out, (const uint8_t *)mapped + offset, len);
    }
    device->api.unmap_memory(device->device, buffer->memory);
    return ok;
}

static int32_t ae_vk_buffer_allocate(
    ae_vk_device *device,
    uint64_t len,
    uint32_t usage_bits,
    const uint8_t *initial,
    size_t initial_len,
    uint64_t *out_buffer
) {
    VkBufferCreateInfo info;
    memset(&info, 0, sizeof(info));
    info.s_type = AE_VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    info.size = len;
    info.usage = usage_bits;
    info.sharing_mode = 0;

    VkBuffer buffer = 0;
    VkResult result = device->api.create_buffer(device->device, &info, NULL, &buffer);
    if (result != AE_VK_SUCCESS) {
        ae_vk_set_vk_error("vkCreateBuffer", result);
        return 0;
    }
    ae_vk_buffer *object = (ae_vk_buffer *)calloc(1, sizeof(ae_vk_buffer));
    if (object == NULL) {
        device->api.destroy_buffer(device->device, buffer, NULL);
        ae_vk_set_error_text("Vulkan buffer allocation out of memory");
        return 0;
    }
    object->device = device;
    object->buffer = buffer;
    object->memory = 0;
    object->len = len;
    object->coherent = 0;

    VkMemoryRequirements requirements;
    memset(&requirements, 0, sizeof(requirements));
    device->api.buffer_memory_requirements(device->device, object->buffer, &requirements);
    uint32_t memory_type = 0;
    if (!ae_vk_choose_memory_type(
            &device->memory_properties,
            requirements.memory_type_bits,
            AE_VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT,
            &memory_type
        )) {
        device->api.destroy_buffer(device->device, object->buffer, NULL);
        free(object);
        ae_vk_set_error_text(
            "no Vulkan memory type satisfies host-visible buffer requirements"
        );
        return 0;
    }

    VkMemoryAllocateInfo allocate;
    memset(&allocate, 0, sizeof(allocate));
    allocate.s_type = AE_VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocate.allocation_size = requirements.size;
    allocate.memory_type_index = memory_type;
    VkDeviceMemory memory = 0;
    result = device->api.allocate_memory(device->device, &allocate, NULL, &memory);
    if (result != AE_VK_SUCCESS) {
        ae_vk_set_vk_error("vkAllocateMemory", result);
        device->api.destroy_buffer(device->device, object->buffer, NULL);
        free(object);
        return 0;
    }
    object->memory = memory;
    object->coherent =
        (device->memory_properties.types[memory_type].property_flags
         & AE_VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)
        != 0;

    result = device->api.bind_buffer_memory(
        device->device,
        object->buffer,
        object->memory,
        0
    );
    if (result != AE_VK_SUCCESS) {
        ae_vk_set_vk_error("vkBindBufferMemory", result);
        device->api.free_memory(device->device, object->memory, NULL);
        device->api.destroy_buffer(device->device, object->buffer, NULL);
        free(object);
        return 0;
    }
    if (initial != NULL) {
        if (!ae_vk_buffer_write_bytes(object, 0, initial, initial_len)) {
            device->api.free_memory(device->device, object->memory, NULL);
            device->api.destroy_buffer(device->device, object->buffer, NULL);
            free(object);
            return 0;
        }
    }
    ae_vk_device_ref(device);
    *out_buffer = ae_vk_u64(object);
    return 1;
}

int32_t ae_gpu_vulkan_loader_probe(void) {
    ae_vk_clear_error();
    ae_vk_api api;
    int32_t result = ae_vk_api_load(&api);
    if (result != 0) {
        return result;
    }
    if (api.library != NULL) {
        dlclose(api.library);
    }
    return 0;
}

int32_t ae_gpu_vulkan_loader_probe_path(
    const uint8_t *path,
    size_t path_len
) {
    ae_vk_clear_error();
    if (path == NULL && path_len != 0) {
        ae_vk_set_error_text("Vulkan loader path pointer is null");
        return 1;
    }
    if (path_len == SIZE_MAX) {
        ae_vk_set_error_text("Vulkan loader path length overflows");
        return 1;
    }
    if (path == NULL || path_len == 0) {
        return ae_gpu_vulkan_loader_probe();
    }
    char *soname = (char *)calloc(path_len + 1, 1);
    if (soname == NULL) {
        ae_vk_set_error_text("Vulkan loader path allocation out of memory");
        return 1;
    }
    for (size_t index = 0; index < path_len; index++) {
        if (path[index] == 0) {
            free(soname);
            ae_vk_set_error_text("Vulkan loader path contains NUL");
            return 1;
        }
        soname[index] = (char)path[index];
    }
    soname[path_len] = '\0';
    ae_vk_api api;
    int32_t result = ae_vk_api_load_path(&api, soname);
    free(soname);
    if (result != 0) {
        return result;
    }
    if (api.library != NULL) {
        dlclose(api.library);
    }
    return 0;
}

uint64_t ae_gpu_vulkan_last_error(uint8_t *buf, size_t cap) {
    size_t len = strlen(ae_vk_error_text);
    if (buf != NULL && cap > 0) {
        size_t count = len < cap ? len : cap;
        memcpy(buf, ae_vk_error_text, count);
        return (uint64_t)count;
    }
    return (uint64_t)len;
}

int32_t ae_gpu_vulkan_device_create(uint64_t *out_device) {
    ae_vk_clear_error();
    if (out_device == NULL) {
        ae_vk_set_error_text("Vulkan device output pointer is null");
        return 1;
    }
    *out_device = 0;
    ae_vk_device *device = (ae_vk_device *)calloc(1, sizeof(ae_vk_device));
    if (device == NULL) {
        ae_vk_set_error_text("Vulkan device allocation out of memory");
        return 1;
    }
    device->refs = 1;
    int32_t load_result = ae_vk_api_load(&device->api);
    if (load_result != 0) {
        free(device);
        return load_result;
    }

    VkApplicationInfo app;
    memset(&app, 0, sizeof(app));
    app.s_type = AE_VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app.p_application_name = "Aux Engine";
    app.application_version = 1;
    app.p_engine_name = "Aux Engine";
    app.engine_version = 1;
    app.api_version = AE_VK_API_VERSION_1_3;

    VkInstanceCreateInfo instance_info;
    memset(&instance_info, 0, sizeof(instance_info));
    instance_info.s_type = AE_VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    instance_info.p_application_info = &app;

    VkInstance instance = NULL;
    VkResult result = device->api.create_instance(&instance_info, NULL, &instance);
    if (result != AE_VK_SUCCESS) {
        ae_vk_set_vk_error("vkCreateInstance", result);
        ae_vk_device_destroy(device);
        return 1;
    }
    device->instance = instance;

    uint32_t count = 0;
    result = device->api.enumerate_physical_devices(device->instance, &count, NULL);
    if (result != AE_VK_SUCCESS && result != AE_VK_INCOMPLETE) {
        snprintf(
            ae_vk_error_text,
            sizeof(ae_vk_error_text),
            "vkEnumeratePhysicalDevices count failed with VkResult %d",
            (int)result
        );
        ae_vk_device_destroy(device);
        return 1;
    }
    if (count == 0) {
        ae_vk_set_error_text("no Vulkan physical devices");
        ae_vk_device_destroy(device);
        return 1;
    }

    VkPhysicalDevice *physical_devices =
        (VkPhysicalDevice *)calloc((size_t)count, sizeof(VkPhysicalDevice));
    if (physical_devices == NULL) {
        ae_vk_set_error_text("Vulkan physical device enumeration out of memory");
        ae_vk_device_destroy(device);
        return 1;
    }
    result = device->api.enumerate_physical_devices(
        device->instance,
        &count,
        physical_devices
    );
    if (result != AE_VK_SUCCESS) {
        ae_vk_set_vk_error("vkEnumeratePhysicalDevices", result);
        free(physical_devices);
        ae_vk_device_destroy(device);
        return 1;
    }

    VkPhysicalDevice selected = NULL;
    uint32_t queue_family_index = 0;
    for (uint32_t physical_index = 0;
         physical_index < count && selected == NULL;
         physical_index++) {
        VkPhysicalDevice physical = physical_devices[physical_index];
        uint32_t family_count = 0;
        device->api.queue_family_properties(physical, &family_count, NULL);
        if (family_count == 0) {
            continue;
        }
        VkQueueFamilyProperties *families = (VkQueueFamilyProperties *)calloc(
            (size_t)family_count,
            sizeof(VkQueueFamilyProperties)
        );
        if (families == NULL) {
            ae_vk_set_error_text("Vulkan queue family allocation out of memory");
            free(physical_devices);
            ae_vk_device_destroy(device);
            return 1;
        }
        device->api.queue_family_properties(physical, &family_count, families);
        for (uint32_t index = 0; index < family_count; index++) {
            uint32_t flags = families[index].queue_flags;
            if (families[index].queue_count > 0
                && (flags & AE_VK_QUEUE_GRAPHICS_BIT) != 0
                && (flags & AE_VK_QUEUE_COMPUTE_BIT) != 0) {
                selected = physical;
                queue_family_index = index;
                break;
            }
        }
        free(families);
    }
    free(physical_devices);
    if (selected == NULL) {
        ae_vk_set_error_text(
            "no Vulkan queue family supports both graphics and compute"
        );
        ae_vk_device_destroy(device);
        return 1;
    }

    float priority = 1.0f;
    VkDeviceQueueCreateInfo queue_info;
    memset(&queue_info, 0, sizeof(queue_info));
    queue_info.s_type = AE_VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queue_info.queue_family_index = queue_family_index;
    queue_info.queue_count = 1;
    queue_info.p_queue_priorities = &priority;

    VkDeviceCreateInfo device_info;
    memset(&device_info, 0, sizeof(device_info));
    device_info.s_type = AE_VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    device_info.queue_create_info_count = 1;
    device_info.p_queue_create_infos = &queue_info;

    VkDevice logical_device = NULL;
    result = device->api.create_device(
        selected,
        &device_info,
        NULL,
        &logical_device
    );
    if (result != AE_VK_SUCCESS) {
        ae_vk_set_vk_error("vkCreateDevice", result);
        ae_vk_device_destroy(device);
        return 1;
    }
    device->device = logical_device;
    device->queue_family_index = queue_family_index;
    device->api.get_device_queue(
        device->device,
        queue_family_index,
        0,
        &device->queue
    );
    if (device->queue == NULL) {
        ae_vk_set_error_text("vkGetDeviceQueue returned null queue");
        ae_vk_device_destroy(device);
        return 1;
    }
    device->api.memory_properties(selected, &device->memory_properties);
    *out_device = ae_vk_u64(device);
    return 0;
}

void ae_gpu_vulkan_device_release(uint64_t device_handle) {
    ae_vk_clear_error();
    if (device_handle == 0) {
        return;
    }
    ae_vk_device *device = (ae_vk_device *)ae_vk_ptr(device_handle);
    ae_vk_device_unref(device);
}

int32_t ae_gpu_vulkan_shader_library_create(
    uint64_t device_handle,
    const uint32_t *words,
    size_t words_len,
    uint64_t *out_library
) {
    ae_vk_clear_error();
    if (out_library == NULL) {
        ae_vk_set_error_text("Vulkan shader library output pointer is null");
        return 1;
    }
    *out_library = 0;
    if (device_handle == 0) {
        ae_vk_set_error_text("Vulkan device handle is invalid");
        return 1;
    }
    if (words == NULL || words_len < 5 || words[0] != AE_VK_SPIRV_MAGIC) {
        ae_vk_set_error_text("Vulkan shader module input is not SPIR-V");
        return 1;
    }
    if (words_len > (SIZE_MAX / sizeof(uint32_t))) {
        ae_vk_set_error_text("Vulkan shader module byte size overflows size_t");
        return 1;
    }
    ae_vk_device *device = (ae_vk_device *)ae_vk_ptr(device_handle);

    VkShaderModuleCreateInfo info;
    memset(&info, 0, sizeof(info));
    info.s_type = AE_VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    info.code_size = words_len * sizeof(uint32_t);
    info.p_code = words;
    VkShaderModule module = 0;
    VkResult result = device->api.create_shader_module(
        device->device,
        &info,
        NULL,
        &module
    );
    if (result != AE_VK_SUCCESS) {
        ae_vk_set_vk_error("vkCreateShaderModule", result);
        return 1;
    }
    ae_vk_shader_library *library =
        (ae_vk_shader_library *)calloc(1, sizeof(ae_vk_shader_library));
    if (library == NULL) {
        device->api.destroy_shader_module(device->device, module, NULL);
        ae_vk_set_error_text("Vulkan shader library allocation out of memory");
        return 1;
    }
    library->device = device;
    library->module = module;
    ae_vk_device_ref(device);
    *out_library = ae_vk_u64(library);
    return 0;
}

void ae_gpu_vulkan_shader_library_release(uint64_t library_handle) {
    ae_vk_clear_error();
    if (library_handle == 0) {
        return;
    }
    ae_vk_shader_library *library =
        (ae_vk_shader_library *)ae_vk_ptr(library_handle);
    if (library->device != NULL && library->module != 0) {
        library->device->api.destroy_shader_module(
            library->device->device,
            library->module,
            NULL
        );
    }
    ae_vk_device_unref(library->device);
    free(library);
}

int32_t ae_gpu_vulkan_compute_pipeline_create(
    uint64_t device_handle,
    uint64_t library_handle,
    const uint8_t *entry_point,
    size_t entry_len,
    uint64_t *out_pipeline
) {
    ae_vk_clear_error();
    if (out_pipeline == NULL) {
        ae_vk_set_error_text("Vulkan compute pipeline output pointer is null");
        return 1;
    }
    *out_pipeline = 0;
    if (device_handle == 0) {
        ae_vk_set_error_text("Vulkan device handle is invalid");
        return 1;
    }
    if (library_handle == 0) {
        ae_vk_set_error_text("Vulkan shader library handle is invalid");
        return 1;
    }
    if (entry_point == NULL && entry_len != 0) {
        ae_vk_set_error_text("Vulkan compute entry point pointer is null");
        return 1;
    }
    ae_vk_device *device = (ae_vk_device *)ae_vk_ptr(device_handle);
    ae_vk_shader_library *library =
        (ae_vk_shader_library *)ae_vk_ptr(library_handle);
    if (library->device != device) {
        ae_vk_set_error_text("Vulkan shader library belongs to a different device");
        return 1;
    }
    if (entry_len == SIZE_MAX) {
        ae_vk_set_error_text("Vulkan compute entry point length overflows");
        return 1;
    }
    char *name = (char *)calloc(entry_len + 1, 1);
    if (name == NULL) {
        ae_vk_set_error_text("Vulkan compute entry point allocation out of memory");
        return 1;
    }
    for (size_t index = 0; index < entry_len; index++) {
        if (entry_point[index] == 0) {
            free(name);
            ae_vk_set_error_text("Vulkan compute entry point contains NUL");
            return 1;
        }
        name[index] = (char)entry_point[index];
    }
    name[entry_len] = '\0';

    VkDescriptorSetLayoutBinding bindings[32];
    memset(bindings, 0, sizeof(bindings));
    for (uint32_t binding = 0; binding < 32; binding++) {
        bindings[binding].binding = binding;
        bindings[binding].descriptor_type = AE_VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        bindings[binding].descriptor_count = 1;
        bindings[binding].stage_flags = AE_VK_SHADER_STAGE_COMPUTE_BIT;
    }
    VkDescriptorSetLayoutCreateInfo layout_info;
    memset(&layout_info, 0, sizeof(layout_info));
    layout_info.s_type = AE_VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    layout_info.binding_count = 32;
    layout_info.p_bindings = bindings;
    VkDescriptorSetLayout descriptor_layout = 0;
    VkResult result = device->api.create_descriptor_set_layout(
        device->device,
        &layout_info,
        NULL,
        &descriptor_layout
    );
    if (result != AE_VK_SUCCESS) {
        ae_vk_set_vk_error("vkCreateDescriptorSetLayout", result);
        free(name);
        return 1;
    }

    VkPipelineLayoutCreateInfo pipeline_layout_info;
    memset(&pipeline_layout_info, 0, sizeof(pipeline_layout_info));
    pipeline_layout_info.s_type = AE_VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pipeline_layout_info.set_layout_count = 1;
    pipeline_layout_info.p_set_layouts = &descriptor_layout;
    VkPipelineLayout pipeline_layout = 0;
    result = device->api.create_pipeline_layout(
        device->device,
        &pipeline_layout_info,
        NULL,
        &pipeline_layout
    );
    if (result != AE_VK_SUCCESS) {
        ae_vk_set_vk_error("vkCreatePipelineLayout", result);
        device->api.destroy_descriptor_set_layout(
            device->device,
            descriptor_layout,
            NULL
        );
        free(name);
        return 1;
    }

    VkPipelineShaderStageCreateInfo stage;
    memset(&stage, 0, sizeof(stage));
    stage.s_type = AE_VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stage.stage = AE_VK_SHADER_STAGE_COMPUTE_BIT;
    stage.module = library->module;
    stage.p_name = name;

    VkComputePipelineCreateInfo pipeline_info;
    memset(&pipeline_info, 0, sizeof(pipeline_info));
    pipeline_info.s_type = AE_VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;
    pipeline_info.stage = stage;
    pipeline_info.layout = pipeline_layout;
    pipeline_info.base_pipeline_handle = 0;
    pipeline_info.base_pipeline_index = -1;

    VkPipeline pipeline = 0;
    result = device->api.create_compute_pipelines(
        device->device,
        0,
        1,
        &pipeline_info,
        NULL,
        &pipeline
    );
    if (result != AE_VK_SUCCESS) {
        ae_vk_set_vk_error("vkCreateComputePipelines", result);
        device->api.destroy_pipeline_layout(device->device, pipeline_layout, NULL);
        device->api.destroy_descriptor_set_layout(
            device->device,
            descriptor_layout,
            NULL
        );
        free(name);
        return 1;
    }
    free(name);

    ae_vk_compute_pipeline *object =
        (ae_vk_compute_pipeline *)calloc(1, sizeof(ae_vk_compute_pipeline));
    if (object == NULL) {
        device->api.destroy_pipeline(device->device, pipeline, NULL);
        device->api.destroy_pipeline_layout(device->device, pipeline_layout, NULL);
        device->api.destroy_descriptor_set_layout(
            device->device,
            descriptor_layout,
            NULL
        );
        ae_vk_set_error_text("Vulkan compute pipeline allocation out of memory");
        return 1;
    }
    object->device = device;
    object->pipeline = pipeline;
    object->layout = pipeline_layout;
    object->descriptor_layout = descriptor_layout;
    ae_vk_device_ref(device);
    *out_pipeline = ae_vk_u64(object);
    return 0;
}

void ae_gpu_vulkan_compute_pipeline_release(uint64_t pipeline_handle) {
    ae_vk_clear_error();
    if (pipeline_handle == 0) {
        return;
    }
    ae_vk_compute_pipeline *pipeline =
        (ae_vk_compute_pipeline *)ae_vk_ptr(pipeline_handle);
    if (pipeline->device != NULL) {
        ae_vk_device *device = pipeline->device;
        if (pipeline->pipeline != 0) {
            device->api.destroy_pipeline(device->device, pipeline->pipeline, NULL);
        }
        if (pipeline->layout != 0) {
            device->api.destroy_pipeline_layout(
                device->device,
                pipeline->layout,
                NULL
            );
        }
        if (pipeline->descriptor_layout != 0) {
            device->api.destroy_descriptor_set_layout(
                device->device,
                pipeline->descriptor_layout,
                NULL
            );
        }
    }
    ae_vk_device_unref(pipeline->device);
    free(pipeline);
}

int32_t ae_gpu_vulkan_render_pipeline_create(
    uint64_t device_handle,
    uint64_t library_handle,
    const uint8_t *vertex_name,
    size_t vertex_len,
    const uint8_t *fragment_name,
    size_t fragment_len,
    uint32_t pixel_format,
    uint64_t *out_pipeline
) {
    (void)device_handle;
    (void)library_handle;
    (void)vertex_name;
    (void)vertex_len;
    (void)fragment_name;
    (void)fragment_len;
    (void)pixel_format;
    ae_vk_clear_error();
    if (out_pipeline == NULL) {
        ae_vk_set_error_text("Vulkan render pipeline output pointer is null");
        return 1;
    }
    *out_pipeline = 0;
    ae_vk_set_error_text(
        "Vulkan graphics pipeline/render-pass backend is not yet implemented in this compile-time milestone"
    );
    return 1;
}

void ae_gpu_vulkan_render_pipeline_release(uint64_t pipeline_handle) {
    ae_vk_clear_error();
    (void)pipeline_handle;
}

int32_t ae_gpu_vulkan_buffer_create(
    uint64_t device_handle,
    uint64_t len,
    uint32_t usage_bits,
    uint64_t *out_buffer
) {
    ae_vk_clear_error();
    if (out_buffer == NULL) {
        ae_vk_set_error_text("Vulkan buffer output pointer is null");
        return 1;
    }
    *out_buffer = 0;
    if (device_handle == 0) {
        ae_vk_set_error_text("Vulkan device handle is invalid");
        return 1;
    }
    ae_vk_device *device = (ae_vk_device *)ae_vk_ptr(device_handle);
    if (!ae_vk_buffer_allocate(device, len, usage_bits, NULL, 0, out_buffer)) {
        return 1;
    }
    return 0;
}

int32_t ae_gpu_vulkan_buffer_create_with_bytes(
    uint64_t device_handle,
    const uint8_t *bytes,
    size_t len,
    uint32_t usage_bits,
    uint64_t *out_buffer
) {
    ae_vk_clear_error();
    if (out_buffer == NULL) {
        ae_vk_set_error_text("Vulkan buffer output pointer is null");
        return 1;
    }
    *out_buffer = 0;
    if (device_handle == 0) {
        ae_vk_set_error_text("Vulkan device handle is invalid");
        return 1;
    }
    if (bytes == NULL && len != 0) {
        ae_vk_set_error_text("Vulkan buffer initial data pointer is null");
        return 1;
    }
    ae_vk_device *device = (ae_vk_device *)ae_vk_ptr(device_handle);
    if (!ae_vk_buffer_allocate(
            device,
            (uint64_t)len,
            usage_bits,
            bytes,
            len,
            out_buffer
        )) {
        return 1;
    }
    return 0;
}

void ae_gpu_vulkan_buffer_release(uint64_t buffer_handle) {
    ae_vk_clear_error();
    if (buffer_handle == 0) {
        return;
    }
    ae_vk_buffer *buffer = (ae_vk_buffer *)ae_vk_ptr(buffer_handle);
    if (buffer->device != NULL) {
        ae_vk_device *device = buffer->device;
        if (buffer->buffer != 0) {
            device->api.destroy_buffer(device->device, buffer->buffer, NULL);
        }
        if (buffer->memory != 0) {
            device->api.free_memory(device->device, buffer->memory, NULL);
        }
    }
    ae_vk_device_unref(buffer->device);
    free(buffer);
}

int32_t ae_gpu_vulkan_buffer_write(
    uint64_t buffer_handle,
    uint64_t offset,
    const uint8_t *bytes,
    size_t len
) {
    ae_vk_clear_error();
    if (buffer_handle == 0) {
        ae_vk_set_error_text("Vulkan buffer handle is invalid");
        return 1;
    }
    ae_vk_buffer *buffer = (ae_vk_buffer *)ae_vk_ptr(buffer_handle);
    if (!ae_vk_buffer_write_bytes(buffer, offset, bytes, len)) {
        return 1;
    }
    return 0;
}

int32_t ae_gpu_vulkan_buffer_read(
    uint64_t buffer_handle,
    uint64_t offset,
    uint8_t *out,
    size_t out_len
) {
    ae_vk_clear_error();
    if (buffer_handle == 0) {
        ae_vk_set_error_text("Vulkan buffer handle is invalid");
        return 1;
    }
    ae_vk_buffer *buffer = (ae_vk_buffer *)ae_vk_ptr(buffer_handle);
    if (!ae_vk_buffer_read_bytes(buffer, offset, out, out_len)) {
        return 1;
    }
    return 0;
}

int32_t ae_gpu_vulkan_texture_create(
    uint64_t device_handle,
    uint64_t width,
    uint64_t height,
    uint32_t pixel_format,
    uint32_t usage_bits,
    uint64_t *out_texture
) {
    (void)device_handle;
    (void)width;
    (void)height;
    (void)pixel_format;
    (void)usage_bits;
    ae_vk_clear_error();
    if (out_texture == NULL) {
        ae_vk_set_error_text("Vulkan texture output pointer is null");
        return 1;
    }
    *out_texture = 0;
    ae_vk_set_error_text(
        "Vulkan image/render-target backend is not yet implemented in this compile-time milestone"
    );
    return 1;
}

void ae_gpu_vulkan_texture_release(uint64_t texture_handle) {
    ae_vk_clear_error();
    (void)texture_handle;
}

int32_t ae_gpu_vulkan_texture_write(
    uint64_t texture_handle,
    uint64_t width,
    uint64_t height,
    uint32_t pixel_format,
    const uint8_t *bytes,
    size_t len
) {
    (void)texture_handle;
    (void)width;
    (void)height;
    (void)pixel_format;
    (void)bytes;
    (void)len;
    ae_vk_clear_error();
    ae_vk_set_error_text(
        "Vulkan texture upload is not yet implemented in this compile-time milestone"
    );
    return 1;
}

int32_t ae_gpu_vulkan_texture_read(
    uint64_t texture_handle,
    uint64_t width,
    uint64_t height,
    uint32_t pixel_format,
    uint8_t *out,
    size_t out_len
) {
    (void)texture_handle;
    (void)width;
    (void)height;
    (void)pixel_format;
    (void)out;
    (void)out_len;
    ae_vk_clear_error();
    ae_vk_set_error_text(
        "Vulkan texture readback is not yet implemented in this compile-time milestone"
    );
    return 1;
}

static uint32_t ae_vk_div_ceil_u32(uint32_t value, uint32_t divisor) {
    return value / divisor + (value % divisor != 0 ? 1u : 0u);
}

int32_t ae_gpu_vulkan_execute_compute(
    uint64_t device_handle,
    uint64_t pipeline_handle,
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
    ae_vk_clear_error();
    if (device_handle == 0) {
        ae_vk_set_error_text("Vulkan device handle is invalid");
        return 1;
    }
    if (pipeline_handle == 0) {
        ae_vk_set_error_text("Vulkan compute pipeline handle is invalid");
        return 1;
    }
    if (buffers_len != offsets_len || buffers_len != indices_len) {
        ae_vk_set_error_text("Vulkan binding arrays length mismatch");
        return 1;
    }
    if (buffers_len > 32) {
        ae_vk_set_error_text("too many Vulkan descriptor writes for descriptor layout");
        return 1;
    }
    if ((buffers == NULL || offsets == NULL || indices == NULL) && buffers_len != 0) {
        ae_vk_set_error_text("Vulkan binding array pointer is null");
        return 1;
    }
    if (grid_width == 0 || grid_height == 0 || grid_depth == 0) {
        ae_vk_set_error_text("Vulkan compute grid dimensions must be non-zero");
        return 1;
    }
    if (group_width == 0 || group_height == 0 || group_depth == 0) {
        ae_vk_set_error_text("Vulkan dispatch workgroup dimensions must be non-zero");
        return 1;
    }
    if (grid_width > UINT32_MAX || grid_height > UINT32_MAX
        || grid_depth > UINT32_MAX || group_width > UINT32_MAX
        || group_height > UINT32_MAX || group_depth > UINT32_MAX) {
        ae_vk_set_error_text("Vulkan dispatch extents exceed u32 range");
        return 1;
    }
    ae_vk_device *device = (ae_vk_device *)ae_vk_ptr(device_handle);
    ae_vk_compute_pipeline *pipeline =
        (ae_vk_compute_pipeline *)ae_vk_ptr(pipeline_handle);
    if (pipeline->device != device) {
        ae_vk_set_error_text("Vulkan compute pipeline belongs to a different device");
        return 1;
    }

    ae_vk_buffer *resolved[32];
    VkDescriptorBufferInfo infos[32];
    memset(resolved, 0, sizeof(resolved));
    memset(infos, 0, sizeof(infos));
    for (size_t index = 0; index < buffers_len; index++) {
        if (buffers[index] == 0) {
            ae_vk_set_error_text("Vulkan buffer binding handle is invalid");
            return 1;
        }
        ae_vk_buffer *buffer = (ae_vk_buffer *)ae_vk_ptr(buffers[index]);
        if (buffer->device != device) {
            ae_vk_set_error_text("Vulkan buffer binding belongs to a different device");
            return 1;
        }
        if (indices[index] >= 32) {
            ae_vk_set_error_text("Vulkan binding index exceeds descriptor layout");
            return 1;
        }
        for (size_t other = 0; other < index; other++) {
            if (indices[other] == indices[index]) {
                ae_vk_set_error_text("duplicate Vulkan binding index");
                return 1;
            }
        }
        if (offsets[index] > buffer->len) {
            ae_vk_set_error_text("Vulkan buffer binding offset exceeds allocation");
            return 1;
        }
        resolved[index] = buffer;
        infos[index].buffer = buffer->buffer;
        infos[index].offset = offsets[index];
        infos[index].range = buffer->len - offsets[index];
    }

    VkDescriptorPool descriptor_pool = 0;
    VkCommandPool command_pool = 0;
    VkCommandBuffer command_buffer = NULL;
    int32_t retain_after_failed_wait = 0;
    int32_t ok = 0;

    do {
        VkDescriptorPoolSize pool_size;
        memset(&pool_size, 0, sizeof(pool_size));
        pool_size.ty = AE_VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        pool_size.descriptor_count = 32;

        VkDescriptorPoolCreateInfo pool_info;
        memset(&pool_info, 0, sizeof(pool_info));
        pool_info.s_type = AE_VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
        pool_info.max_sets = 1;
        pool_info.pool_size_count = 1;
        pool_info.p_pool_sizes = &pool_size;
        VkResult result = device->api.create_descriptor_pool(
            device->device,
            &pool_info,
            NULL,
            &descriptor_pool
        );
        if (result != AE_VK_SUCCESS) {
            ae_vk_set_vk_error("vkCreateDescriptorPool", result);
            break;
        }

        VkDescriptorSetAllocateInfo allocate_info;
        memset(&allocate_info, 0, sizeof(allocate_info));
        allocate_info.s_type = AE_VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
        allocate_info.descriptor_pool = descriptor_pool;
        allocate_info.descriptor_set_count = 1;
        allocate_info.p_set_layouts = &pipeline->descriptor_layout;
        VkDescriptorSet descriptor_set = 0;
        result = device->api.allocate_descriptor_sets(
            device->device,
            &allocate_info,
            &descriptor_set
        );
        if (result != AE_VK_SUCCESS) {
            ae_vk_set_vk_error("vkAllocateDescriptorSets", result);
            break;
        }

        VkWriteDescriptorSet writes[32];
        memset(writes, 0, sizeof(writes));
        for (size_t index = 0; index < buffers_len; index++) {
            writes[index].s_type = AE_VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
            writes[index].dst_set = descriptor_set;
            writes[index].dst_binding = indices[index];
            writes[index].dst_array_element = 0;
            writes[index].descriptor_count = 1;
            writes[index].descriptor_type = AE_VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
            writes[index].p_image_info = NULL;
            writes[index].p_buffer_info = &infos[index];
            writes[index].p_texel_buffer_view = NULL;
        }
        if (buffers_len > 0) {
            device->api.update_descriptor_sets(
                device->device,
                (uint32_t)buffers_len,
                writes,
                0,
                NULL
            );
        }

        VkCommandPoolCreateInfo command_pool_info;
        memset(&command_pool_info, 0, sizeof(command_pool_info));
        command_pool_info.s_type = AE_VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
        command_pool_info.flags = AE_VK_COMMAND_POOL_CREATE_TRANSIENT_BIT;
        command_pool_info.queue_family_index = device->queue_family_index;
        result = device->api.create_command_pool(
            device->device,
            &command_pool_info,
            NULL,
            &command_pool
        );
        if (result != AE_VK_SUCCESS) {
            ae_vk_set_vk_error("vkCreateCommandPool", result);
            break;
        }

        VkCommandBufferAllocateInfo allocate_command;
        memset(&allocate_command, 0, sizeof(allocate_command));
        allocate_command.s_type = AE_VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        allocate_command.command_pool = command_pool;
        allocate_command.level = AE_VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        allocate_command.command_buffer_count = 1;
        result = device->api.allocate_command_buffers(
            device->device,
            &allocate_command,
            &command_buffer
        );
        if (result != AE_VK_SUCCESS) {
            ae_vk_set_vk_error("vkAllocateCommandBuffers", result);
            break;
        }

        VkCommandBufferBeginInfo begin;
        memset(&begin, 0, sizeof(begin));
        begin.s_type = AE_VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        result = device->api.begin_command_buffer(command_buffer, &begin);
        if (result != AE_VK_SUCCESS) {
            ae_vk_set_vk_error("vkBeginCommandBuffer", result);
            break;
        }

        device->api.cmd_bind_pipeline(
            command_buffer,
            AE_VK_PIPELINE_BIND_POINT_COMPUTE,
            pipeline->pipeline
        );
        device->api.cmd_bind_descriptor_sets(
            command_buffer,
            AE_VK_PIPELINE_BIND_POINT_COMPUTE,
            pipeline->layout,
            0,
            1,
            &descriptor_set,
            0,
            NULL
        );
        device->api.cmd_dispatch(
            command_buffer,
            ae_vk_div_ceil_u32((uint32_t)grid_width, (uint32_t)group_width),
            ae_vk_div_ceil_u32((uint32_t)grid_height, (uint32_t)group_height),
            ae_vk_div_ceil_u32((uint32_t)grid_depth, (uint32_t)group_depth)
        );
        result = device->api.end_command_buffer(command_buffer);
        if (result != AE_VK_SUCCESS) {
            ae_vk_set_vk_error("vkEndCommandBuffer", result);
            break;
        }

        VkSubmitInfo submit;
        memset(&submit, 0, sizeof(submit));
        submit.s_type = AE_VK_STRUCTURE_TYPE_SUBMIT_INFO;
        submit.command_buffer_count = 1;
        submit.p_command_buffers = &command_buffer;
        result = device->api.queue_submit(device->queue, 1, &submit, 0);
        if (result != AE_VK_SUCCESS) {
            ae_vk_set_vk_error("vkQueueSubmit", result);
            break;
        }
        result = device->api.queue_wait_idle(device->queue);
        if (result != AE_VK_SUCCESS) {
            retain_after_failed_wait = 1;
            ae_vk_set_vk_error("vkQueueWaitIdle", result);
            break;
        }
        ok = 1;
    } while (0);

    if (!retain_after_failed_wait) {
        if (command_buffer != NULL) {
            device->api.free_command_buffers(
                device->device,
                command_pool,
                1,
                &command_buffer
            );
        }
        if (command_pool != 0) {
            device->api.destroy_command_pool(device->device, command_pool, NULL);
        }
        if (descriptor_pool != 0) {
            device->api.destroy_descriptor_pool(device->device, descriptor_pool, NULL);
        }
    }
    return ok ? 0 : 1;
}

int32_t ae_gpu_vulkan_execute_render_pass(
    uint64_t device_handle,
    uint64_t pipeline_handle,
    uint64_t target_handle,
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
    (void)device_handle;
    (void)pipeline_handle;
    (void)target_handle;
    (void)has_clear;
    (void)clear_red;
    (void)clear_green;
    (void)clear_blue;
    (void)clear_alpha;
    (void)buffers;
    (void)buffers_len;
    (void)offsets;
    (void)offsets_len;
    (void)indices;
    (void)indices_len;
    (void)topology;
    (void)first_vertex;
    (void)vertex_count;
    (void)instance_count;
    ae_vk_clear_error();
    ae_vk_set_error_text(
        "Vulkan render-pass execution is not yet implemented in this compile-time milestone"
    );
    return 1;
}

#else

// Non-Linux builds compile the bridge with the same symbols; the Blood layer
// returns `BackendUnavailable` before any call.

static const char ae_vk_stub_error[] = "Vulkan backend is unavailable on this platform";

uint64_t ae_gpu_vulkan_last_error(uint8_t *buf, size_t cap) {
    size_t len = sizeof(ae_vk_stub_error) - 1;
    if (buf != NULL && cap > 0) {
        size_t count = len < cap ? len : cap;
        for (size_t i = 0; i < count; i++) {
            buf[i] = (uint8_t)ae_vk_stub_error[i];
        }
        return (uint64_t)count;
    }
    return (uint64_t)len;
}

int32_t ae_gpu_vulkan_loader_probe(void) {
    return 2;
}

int32_t ae_gpu_vulkan_loader_probe_path(
    const uint8_t *path,
    size_t path_len
) {
    (void)path;
    (void)path_len;
    return 2;
}

int32_t ae_gpu_vulkan_device_create(uint64_t *out_device) {
    if (out_device != NULL) {
        *out_device = 0;
    }
    return 2;
}

void ae_gpu_vulkan_device_release(uint64_t device_handle) {
    (void)device_handle;
}

int32_t ae_gpu_vulkan_shader_library_create(
    uint64_t device_handle,
    const uint32_t *words,
    size_t words_len,
    uint64_t *out_library
) {
    (void)device_handle;
    (void)words;
    (void)words_len;
    if (out_library != NULL) {
        *out_library = 0;
    }
    return 1;
}

void ae_gpu_vulkan_shader_library_release(uint64_t library_handle) {
    (void)library_handle;
}

int32_t ae_gpu_vulkan_compute_pipeline_create(
    uint64_t device_handle,
    uint64_t library_handle,
    const uint8_t *entry_point,
    size_t entry_len,
    uint64_t *out_pipeline
) {
    (void)device_handle;
    (void)library_handle;
    (void)entry_point;
    (void)entry_len;
    if (out_pipeline != NULL) {
        *out_pipeline = 0;
    }
    return 1;
}

void ae_gpu_vulkan_compute_pipeline_release(uint64_t pipeline_handle) {
    (void)pipeline_handle;
}

int32_t ae_gpu_vulkan_render_pipeline_create(
    uint64_t device_handle,
    uint64_t library_handle,
    const uint8_t *vertex_name,
    size_t vertex_len,
    const uint8_t *fragment_name,
    size_t fragment_len,
    uint32_t pixel_format,
    uint64_t *out_pipeline
) {
    (void)device_handle;
    (void)library_handle;
    (void)vertex_name;
    (void)vertex_len;
    (void)fragment_name;
    (void)fragment_len;
    (void)pixel_format;
    if (out_pipeline != NULL) {
        *out_pipeline = 0;
    }
    return 1;
}

void ae_gpu_vulkan_render_pipeline_release(uint64_t pipeline_handle) {
    (void)pipeline_handle;
}

int32_t ae_gpu_vulkan_buffer_create(
    uint64_t device_handle,
    uint64_t len,
    uint32_t usage_bits,
    uint64_t *out_buffer
) {
    (void)device_handle;
    (void)len;
    (void)usage_bits;
    if (out_buffer != NULL) {
        *out_buffer = 0;
    }
    return 1;
}

int32_t ae_gpu_vulkan_buffer_create_with_bytes(
    uint64_t device_handle,
    const uint8_t *bytes,
    size_t len,
    uint32_t usage_bits,
    uint64_t *out_buffer
) {
    (void)device_handle;
    (void)bytes;
    (void)len;
    (void)usage_bits;
    if (out_buffer != NULL) {
        *out_buffer = 0;
    }
    return 1;
}

void ae_gpu_vulkan_buffer_release(uint64_t buffer_handle) {
    (void)buffer_handle;
}

int32_t ae_gpu_vulkan_buffer_write(
    uint64_t buffer_handle,
    uint64_t offset,
    const uint8_t *bytes,
    size_t len
) {
    (void)buffer_handle;
    (void)offset;
    (void)bytes;
    (void)len;
    return 1;
}

int32_t ae_gpu_vulkan_buffer_read(
    uint64_t buffer_handle,
    uint64_t offset,
    uint8_t *out,
    size_t out_len
) {
    (void)buffer_handle;
    (void)offset;
    (void)out;
    (void)out_len;
    return 1;
}

int32_t ae_gpu_vulkan_texture_create(
    uint64_t device_handle,
    uint64_t width,
    uint64_t height,
    uint32_t pixel_format,
    uint32_t usage_bits,
    uint64_t *out_texture
) {
    (void)device_handle;
    (void)width;
    (void)height;
    (void)pixel_format;
    (void)usage_bits;
    if (out_texture != NULL) {
        *out_texture = 0;
    }
    return 1;
}

void ae_gpu_vulkan_texture_release(uint64_t texture_handle) {
    (void)texture_handle;
}

int32_t ae_gpu_vulkan_texture_write(
    uint64_t texture_handle,
    uint64_t width,
    uint64_t height,
    uint32_t pixel_format,
    const uint8_t *bytes,
    size_t len
) {
    (void)texture_handle;
    (void)width;
    (void)height;
    (void)pixel_format;
    (void)bytes;
    (void)len;
    return 1;
}

int32_t ae_gpu_vulkan_texture_read(
    uint64_t texture_handle,
    uint64_t width,
    uint64_t height,
    uint32_t pixel_format,
    uint8_t *out,
    size_t out_len
) {
    (void)texture_handle;
    (void)width;
    (void)height;
    (void)pixel_format;
    (void)out;
    (void)out_len;
    return 1;
}

int32_t ae_gpu_vulkan_execute_compute(
    uint64_t device_handle,
    uint64_t pipeline_handle,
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
    (void)device_handle;
    (void)pipeline_handle;
    (void)buffers;
    (void)buffers_len;
    (void)offsets;
    (void)offsets_len;
    (void)indices;
    (void)indices_len;
    (void)grid_width;
    (void)grid_height;
    (void)grid_depth;
    (void)group_width;
    (void)group_height;
    (void)group_depth;
    return 1;
}

int32_t ae_gpu_vulkan_execute_render_pass(
    uint64_t device_handle,
    uint64_t pipeline_handle,
    uint64_t target_handle,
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
    (void)device_handle;
    (void)pipeline_handle;
    (void)target_handle;
    (void)has_clear;
    (void)clear_red;
    (void)clear_green;
    (void)clear_blue;
    (void)clear_alpha;
    (void)buffers;
    (void)buffers_len;
    (void)offsets;
    (void)offsets_len;
    (void)indices;
    (void)indices_len;
    (void)topology;
    (void)first_vertex;
    (void)vertex_count;
    (void)instance_count;
    return 1;
}

#endif
