#pragma once
#include "base/base.h"
#include "vulkan/vulkan_core.h"

typedef VkShaderModule GFX_Shader;
typedef VkPipeline GFX_Pipeline;
typedef VkImageView GFX_View;
typedef VkSampler GFX_Sampler;
typedef VkCommandBuffer GFX_Cmd;
typedef VkSemaphore GFX_Semaphore;
typedef VkFence GFX_Fence;

struct GFX_Image { VkImage h; VkDeviceMemory mem; };

#define	GFX_FRAMES_IN_FLIGHT   		2
#define	GFX_MAX_IMAGES_IN_FLIGHT 4
#define	GFX_MAX_SHADERS          16
#define	GFX_MAX_PIPELINES        16
#define	GFX_MAX_VIEWS            128
#define	GFX_MAX_IMAGES           128
#define	GFX_MAX_SAMPLERS         8
#define	GFX_MAX_CUBE_VIEWS     		8
#define	GFX_MAX_STORAGE_BUFFERS  16
#define	GFX_MAX_BINDINGS         64
#define	GFX_DEFAULT_SAMPLE_COUNT 4
#define	GFX_STAGE_BUFFER_SIZE    (40*MB)
#define	GFX_CPU_MEM_SIZE         (50*MB)
#define	GFX_GPU_MEM_SIZE         (200*MB)
#define	GFX_GPU_ADDRESS_OFF						GB
#define	GFX_MAX_TIME_STAMPS 					KB
#define	GFX_PROF_HISTORY_COUNT (PROF_HISTORY_COUNT - GFX_FRAMES_IN_FLIGHT)

//    - unsigned normalized
// S  - signed normalized
// UI - unsigned integer
// SI - signed integer
enum GFX_Format {
	GFX_Format_None,
	GFX_Format_R8_UI,
	GFX_Format_R8,
	GFX_Format_BGRA8,
	GFX_Format_BGRA8_SRGB,
	GFX_Format_RGBA8,
	GFX_Format_RGBA8_SRGB,
	// GFX_Format_Depth,
	GFX_Format_DepthStencil,
};

enum GFX_PrimitiveType {
	GFX_PrimitiveType_None,
	GFX_PrimitiveType_Point,
	GFX_PrimitiveType_Line,
	GFX_PrimitiveType_Triangle,
	GFX_PrimitiveType_TriangleStrip,
};

enum GFX_Filter {
	GFX_Filter_None,
	GFX_Filter_Nearest,
	GFX_Filter_Linear,
};

enum GFX_Wrap {
	GFX_Wrap_None,
	GFX_Wrap_Repeat,
	GFX_Wrap_ClampToEdge,
	GFX_Wrap_ClampToBorder,
	GFX_Wrap_MirroredRepeat,
};

enum GFX_BorderColor {
	GFX_BorderColor_None,
	GFX_BorderColor_TransparentBlack,
	GFX_BorderColor_OpaqueBlack,
	GFX_BorderColor_OpaqueWhite,
};

enum GFX_CullMode {
	GFX_CullMode_None,
	GFX_CullMode_Front,
	GFX_CullMode_Back,
};

enum GFX_FaceWinding {
	GFX_FaceWinding_None,
	GFX_FaceWinding_CCW,
	GFX_FaceWinding_CW,
};

enum GFX_CompareOp {
	GFX_CompareOp_None,
	GFX_CompareOp_Never,
	GFX_CompareOp_Always,
	GFX_CompareOp_Less,
	GFX_CompareOp_LessEqual,
	GFX_CompareOp_Greater,
	GFX_CompareOp_GreaterEqual,
	GFX_CompareOp_Equal,
	GFX_CompareOp_NotEqual,
};

enum GFX_StencilOp {
	GFX_StencilOp_None,
	GFX_StencilOp_Keep,
	GFX_StencilOp_Zero,
	GFX_StencilOp_Replace,
	GFX_StencilOp_IncrClamp,
	GFX_StencilOp_DecrClamp,
	GFX_StencilOp_Invert,
	GFX_StencilOp_IncrWrap,
	GFX_StencilOp_DecrWrap,
};

enum GFX_BlendFactor {
	GFX_BlendFactor_None,
	GFX_BlendFactor_Zero,
	GFX_BlendFactor_One,
	GFX_BlendFactor_SrcColor,
	GFX_BlendFactor_OneMinusSrcColor,
	GFX_BlendFactor_SrcAlpha,
	GFX_BlendFactor_OneMinusSrcAlpha,
	GFX_BlendFactor_DstAlpha,
	GFX_BlendFactor_OneMinusDstAlpha,
	GFX_BlendFactor_SrcAlphaSaturated,
	GFX_BlendFactor_BlendColor,
	GFX_BlendFactor_OneMinusBlendColor,
	GFX_BlendFactor_BlendAlpha,
	GFX_BlendFactor_OneMinusBlendAlpha,
	GFX_BlendFactor_Src1Color,
	GFX_BlendFactor_OneMinusSrc1Color,
	GFX_BlendFactor_Src1Alpha,
	GFX_BlendFactor_OneMinusSrc1Alpha,
};

enum GFX_BlendOp {
	GFX_BlendOp_None,
	GFX_BlendOp_Add,
	GFX_BlendOp_Subtract,
	GFX_BlendOp_ReverseSubtract,
	GFX_BlendOp_Min,
	GFX_BlendOp_Max,
};

enum GFX_ColorMask {
	GFX_ColorMask_R    = 1<<0,
	GFX_ColorMask_G    = 1<<1,
	GFX_ColorMask_B    = 1<<2,
	GFX_ColorMask_A    = 1<<3,
	GFX_ColorMask_RGBA = GFX_ColorMask_R | GFX_ColorMask_G | GFX_ColorMask_B | GFX_ColorMask_A,
};

enum GFX_LoadOp {
	GFX_LoadOp_DontCare,
	GFX_LoadOp_Clear,
	GFX_LoadOp_Load,
};

enum GFX_StoreOp {
	GFX_StoreOp_None,
	GFX_StoreOp_DontCare = GFX_StoreOp_None,
	GFX_StoreOp_Store,
};

enum GFX_ImageType {
	GFX_ImageType_None,
	GFX_ImageType_2D,
	GFX_ImageType_3D,
	GFX_ImageType_Cube,
};

enum GFX_ImageLayout {
	GFX_ImageLayout_None,
	GFX_ImageLayout_ColorAttachment,
	GFX_ImageLayout_DepthAttachment,
};

struct GFX_ImageDesc {
	GFX_ImageType type;
	u32 width;
	u32 height;
	u32 count;
	b32 mipmaps;
	GFX_Format format;
	u32 samples;
};

enum GFX_ViewType {
	GFX_ViewType_None,
	GFX_ViewType_2D,
	GFX_ViewType_3D,
	GFX_ViewType_Cube,
};

struct GFX_ViewDesc {
	u32 base_mip;
	u32 mip_count;
	u32 base;
	u32 count;
	b32 stencil;
	GFX_Image img;
	GFX_Format format;
	GFX_ViewType type;
};

struct GFX_SamplerDesc {
	GFX_Filter min_filter;
	GFX_Filter mag_filter;
	GFX_Filter mipmap_filter;
	GFX_Wrap wrap_u;
	GFX_Wrap wrap_v;
	GFX_Wrap wrap_w;
	f32 min_lod;
	f32 max_lod;
	GFX_BorderColor border_color;
	GFX_CompareOp compare;
	u32 max_anisotropy;
};

struct GFX_PipelineDesc {
	GFX_Shader shader;
	GFX_Format color;
	GFX_Format depth;
	b32 only_vert;
	b32 only_depth;
};

struct GFX_DepthState {
	GFX_Format pixel_format;
	GFX_CompareOp compare;
	b32 write_enabled;
	b32 test_disable;
	f32 bias;
	f32 bias_slope_scale;
	f32 bias_clamp;
};

struct GFX_BlendState {
	b32 enabled;
	GFX_BlendFactor src_factor_rgb;
	GFX_BlendFactor dst_factor_rgb;
	GFX_BlendOp op_rgb;
	GFX_BlendFactor src_factor_alpha;
	GFX_BlendFactor dst_factor_alpha;
	GFX_BlendOp op_alpha;
	GFX_ColorMask write_mask;
};

struct GFX_PipelineState {
	GFX_DepthState depth;
	GFX_BlendState blend;
	GFX_PrimitiveType primitive_type;
	GFX_CullMode cull_mode;
	GFX_FaceWinding face_winding;
	u32 sample_count;
};

enum GFX_BindType {
	GFX_BindType_None,
	GFX_BindType_Storage,
	GFX_BindType_Image,
	GFX_BindType_Sampler,
};

struct GFX_DescriptorDesc {
	GFX_BindType type;
	u32 binding;
	u32 count;
};

struct GFX_BufferDesc {
	u32 binding;
	u64 size;
	b32 gpu;
	u64* out_buf;
	b32 no_double;
};

struct GFX_DrawCtx {
	u32 idx;
};

struct GFX_DoubleBuffer {
	void** p;
	u64 size;
};

////////////////////////////////////////////////////////////////////////
// @Vulkan

#if BUILD_DEBUG
	#define vk_check(expr)                 \
		{                                     \
			if(expr != VK_SUCCESS) {           \
				log_error("%s", vk_result_str(expr)); \
				InvalidPath;                      \
			}                                   \
		}
#else
	#define vk_check(expr) expr
#endif
#define vkdevice st->gfx.device.logical_device

enum GFX_Sync {
	GFX_Sync_None,
	GFX_Sync_TransferSrc,
	GFX_Sync_TransferDst,
	GFX_Sync_VertexIndexBuffer,
	GFX_Sync_IndirectBuffer,
	GFX_Sync_ShaderRead,
	GFX_Sync_Storage,
	GFX_Sync_ColorAttachment,
	GFX_Sync_DepthAttachment,
	GFX_Sync_Present,
	GFX_Sync_HostRead,
	GFX_Sync_General,
	GFX_Sync_COUNT,
};

struct GFX_SyncInfo {
	VkPipelineStageFlags2 stage;
	VkAccessFlags2 access;
	VkImageLayout layout;
	b32 writes;
};

struct GFX_SemaphoreSubmit {
	VkSemaphore semaphore;
	u64 value;
};
struct GFX_Submit {
	Slice<GFX_SemaphoreSubmit> wait;
	Slice<GFX_Cmd> cmds;
	Slice<GFX_SemaphoreSubmit> signal;
};

struct VK_Device {
	VkPhysicalDevice physical_device;
	VkDevice logical_device;
	VkSurfaceCapabilitiesKHR surface_capabilities;
	u32 surface_format_count;
	VkSurfaceFormatKHR* surface_formats;
	u32 present_mode_count;
	VkPresentModeKHR* present_modes;
	u32 graphics_queue_family_idx;
	u32 transfer_queue_family_idx;
	u32 compute_queue_family_idx;
	VkQueue graphics_queue;
	VkQueue present_queue;
	VkQueue transfer_queue;
	VkQueue compute_queue;
	VkCommandPool cmd_pool;
	VkPhysicalDeviceProperties properties;
	VkPhysicalDeviceFeatures features;
	VkPhysicalDeviceMemoryProperties memory;
	u32 gpu_type_idx;
	u32 cpu_type_idx;
	VkFormat depth_format;
};

struct VK_Swapchain {
	VkSwapchainKHR h;
	VkSurfaceFormatKHR surface_format;  
	GFX_Format format;
	VkPresentModeKHR present_mode;
	VkImage images[GFX_MAX_IMAGES_IN_FLIGHT];
	VkImageView views[GFX_MAX_IMAGES_IN_FLIGHT];
	VkSwapchainKHR h_old;
	VkImageView old_view[GFX_MAX_IMAGES_IN_FLIGHT];
};

VkBool32 vk_debug_callback(VkDebugUtilsMessageSeverityFlagBitsEXT message_severity, VkDebugUtilsMessageTypeFlagsEXT message_types, const VkDebugUtilsMessengerCallbackDataEXT* callback_data, void* user_data);
String vk_result_str(VkResult result);
VkImageCreateFlags vk_image_create_flags(GFX_ImageType t);
VkImageType vk_image_type(GFX_ImageType t);
VkImageUsageFlags vk_image_usage(GFX_Format fmt);
VkFormat vk_format(GFX_Format fmt);
VkImageAspectFlagBits vk_aspect(GFX_Format fmt);

b32 vk_sync_needed(GFX_Sync prev, GFX_Sync next);
VkImageMemoryBarrier2 vk_sync_make_image_barrier(VkImage image, VkImageSubresourceRange range, GFX_Sync prev, GFX_Sync next);

VkCommandBuffer vk_cur_cmd();
u32 vk_find_memory_idx(u32 type_filter, u32 property_flags);

void vk_loader_load_core();
void vk_loader_load_instance();
void vk_loader_load_device();
void vk_instance_init();
void vk_device_init();
void vk_recreate_swapchain();

////////////////////////////////////////////////////////////////////////
// @Gfx
struct GFX_PipelineStats {
	u64 vert_invocations;
	u64 frag_invocations;
};

struct GFX_ProfEvent {
	String name;
	u32 depth : 8;
	u32 col : 24;
};

struct GFX_State {
	Arena arena;
	VkAllocationCallbacks allocator_;
	VkAllocationCallbacks* allocator;
	VkInstance instance;
	VkSurfaceKHR surface;
	VkDebugUtilsMessengerEXT debug_messenger;
	VK_Device device;
	VK_Swapchain swapchain;

	VkQueryPool query_pools[GFX_FRAMES_IN_FLIGHT];
	VkQueryPool stats_query_pools[GFX_FRAMES_IN_FLIGHT];
	u32 stack_depth;
	u32 stack_idx[32];
	u32 inflight_query_count[GFX_FRAMES_IN_FLIGHT];
	Array<GFX_ProfEvent, 32> inflight_events[GFX_FRAMES_IN_FLIGHT];
	f32 ns_per_tick;
	struct {
		u64 gpu_cal;
		u64 tsc_cal;
	} inflight_cal[GFX_FRAMES_IN_FLIGHT];

	VkSemaphore image_available_semaphores[GFX_MAX_IMAGES_IN_FLIGHT];
	VkSemaphore render_complete_semaphores[GFX_MAX_IMAGES_IN_FLIGHT];
	VkSemaphore compute_complete_semaphores[GFX_MAX_IMAGES_IN_FLIGHT];
	VkFence in_flight_fences[GFX_FRAMES_IN_FLIGHT];

	VkCommandBuffer render_cmds[GFX_FRAMES_IN_FLIGHT];

	VkDescriptorPool descriptor_pool;
	VkDescriptorSetLayout descriptor_set_layout;
	VkDescriptorSet descriptor_set;
	VkPipelineLayout pipeline_layout;

	struct {
		VkDescriptorBindingFlags binding_flags[GFX_MAX_BINDINGS];
		VkDescriptorSetLayoutBinding bindings[GFX_MAX_BINDINGS];
		u32 binds_count;
		VkDescriptorBufferInfo buffers[GFX_MAX_BINDINGS];
		VkWriteDescriptorSet writes[GFX_MAX_BINDINGS];
		u32 writes_count;
	} descriptor_writer;

	VkDeviceMemory cpu_mem;
	VkDeviceMemory gpu_mem;
	VkBuffer cpu_buf;
	VkBuffer gpu_buf;
	u8* cpu_mapped;
	u64 cpu_pos;
	u64 cpu_cap;
	u64 gpu_pos;
	u64 gpu_cap;
	// u64 gpu_buf_address;
	// u64 cpu_buf_address;

	V2u size;
	b32 swapchain_resized;
	u32 images_in_flight;
	u32 cur_image;
	u32 cur_frame;

	///////////////////////////////////
	// Vulkan loader
	#define VK_GET_PROC_LIST \
		X(GetInstanceProcAddr) \
		X(EnumerateInstanceExtensionProperties) \
		X(EnumerateInstanceVersion) \
		X(EnumerateInstanceLayerProperties) \
		X(CreateInstance) \

	#define VK_INSTANCE_GET_PROC_LIST \
		X(DestroyInstance) \
		X(EnumeratePhysicalDevices) \
		X(GetDeviceProcAddr) \
		X(GetPhysicalDeviceProperties) \
		X(GetPhysicalDeviceFeatures) \
		X(GetPhysicalDeviceMemoryProperties) \
		X(GetPhysicalDeviceQueueFamilyProperties) \
		X(GetPhysicalDeviceFormatProperties) \
		X(GetPhysicalDeviceSurfaceFormatsKHR) \
		X(GetPhysicalDeviceSurfaceCapabilitiesKHR) \
		X(GetPhysicalDeviceSurfacePresentModesKHR) \
		X(GetPhysicalDeviceSurfaceSupportKHR) \
		X(EnumerateDeviceExtensionProperties) \
		X(CreateDevice) \
		X(DestroySurfaceKHR) \
		X(GetPhysicalDeviceCalibrateableTimeDomainsKHR) \

	#define VK_DEVICE_GET_PROC_LIST \
		X(DestroyDevice) \
		X(GetDeviceQueue) \
		X(DeviceWaitIdle) \
		X(CreateCommandPool) \
		X(DestroyCommandPool) \
		X(CreateSwapchainKHR) \
		X(DestroySwapchainKHR) \
		X(GetSwapchainImagesKHR) \
		X(AcquireNextImageKHR) \
		X(CreateQueryPool) \
		X(GetQueryPoolResults) \
		X(CmdResetQueryPool) \
		X(CmdWriteTimestamp) \
		X(CmdBeginQuery) \
		X(CmdEndQuery) \
		X(GetCalibratedTimestampsKHR) \
		X(CreateImage) \
		X(CreateImageView) \
		X(DestroyImage) \
		X(DestroyImageView) \
		X(GetImageMemoryRequirements) \
		X(GetBufferMemoryRequirements) \
		X(GetBufferDeviceAddress) \
		X(AllocateMemory) \
		X(FreeMemory) \
		X(AllocateCommandBuffers) \
		X(FreeCommandBuffers) \
		X(BeginCommandBuffer) \
		X(EndCommandBuffer) \
		X(BindImageMemory) \
		X(CreateSemaphore) \
		X(DestroySemaphore) \
		X(WaitSemaphores) \
		X(GetSemaphoreCounterValue) \
		X(CreateFence) \
		X(DestroyFence) \
		X(WaitForFences) \
		X(ResetFences) \
		X(GetFenceStatus) \
		X(CreateDescriptorSetLayout) \
		X(DestroyDescriptorSetLayout) \
		X(CreateDescriptorPool) \
		X(DestroyDescriptorPool) \
		X(CreateShaderModule) \
		X(DestroyShaderModule) \
		X(CreateSampler) \
		X(DestroySampler) \
		X(CreateBuffer) \
		X(DestroyBuffer) \
		X(BindBufferMemory) \
		X(MapMemory) \
		X(UnmapMemory) \
		X(FlushMappedMemoryRanges) \
		X(CreatePipelineLayout) \
		X(DestroyPipelineLayout) \
		X(CreateGraphicsPipelines) \
		X(CreateComputePipelines) \
		X(DestroyPipeline) \
		X(AllocateDescriptorSets) \
		X(FreeDescriptorSets) \
		X(UpdateDescriptorSets) \
		X(CmdBindPipeline) \
		X(CmdPipelineBarrier) \
		X(CmdPipelineBarrier2) \
		X(CmdBlitImage2) \
		X(CmdCopyBuffer2) \
		X(CmdCopyBufferToImage2) \
		X(CmdCopyImageToBuffer2) \
		X(CmdExecuteCommands) \
		X(CmdSetViewport) \
		X(CmdSetScissor) \
		X(CmdSetFrontFace) \
		X(CmdSetCullMode) \
		X(CmdSetStencilTestEnable) \
		X(CmdSetDepthTestEnable) \
		X(CmdSetDepthWriteEnable) \
		X(CmdSetDepthCompareOp) \
		X(CmdSetColorBlendEnableEXT) \
		X(CmdSetColorBlendEquationEXT) \
		X(CmdSetColorWriteMaskEXT) \
		X(CmdSetStencilReference) \
		X(CmdSetStencilOp) \
		X(CmdSetStencilCompareMask) \
		X(CmdSetStencilWriteMask) \
		X(CmdSetPrimitiveTopology) \
		X(CmdSetPolygonModeEXT) \
		X(CmdSetRasterizationSamplesEXT) \
		X(CmdSetSampleMaskEXT) \
		X(CmdSetAlphaToCoverageEnableEXT) \
		X(CmdBeginRendering) \
		X(CmdEndRendering) \
		X(CmdClearColorImage) \
		X(CmdClearDepthStencilImage) \
		X(CmdPushConstants) \
		X(CmdBindVertexBuffers) \
		X(CmdBindIndexBuffer) \
		X(CmdDraw) \
		X(CmdDrawIndexed) \
		X(CmdDrawIndirect) \
		X(CmdDrawIndexedIndirect) \
		X(CmdBindDescriptorSets) \
		X(QueueSubmit2) \
		X(QueueWaitIdle) \
		X(QueuePresentKHR) \

	#define VK_DECL(name) Glue(PFN_, vk##name) name;
	#define VK_GET_PROC(name) g.name = (Glue(PFN_, vk##name))os_lib_get_proc(g.lib, Stringify(vk##name));
	#define VK_INSTANCE_GET_PROC(name) g.name = (Glue(PFN_, vk##name))g.GetInstanceProcAddr(g.instance, Stringify(vk##name));
	#define VK_DEVICE_GET_PROC(name) g.name = (Glue(PFN_, vk##name))g.GetDeviceProcAddr(vkdevice, Stringify(vk##name));

	OS_Handle lib;

#define X(name) VK_DECL(name)
	VK_GET_PROC_LIST;
	VK_INSTANCE_GET_PROC_LIST;
	VK_DEVICE_GET_PROC_LIST;
#undef X
};

u32 gfx_format_bytesize(GFX_Format fmt);

GFX_Shader gfx_make_shader(Bytes shd);
GFX_Pipeline gfx_make_pipeline(GFX_PipelineDesc desc);
GFX_Image gfx_make_image(GFX_ImageDesc desc);
GFX_View gfx_make_view(GFX_ViewDesc desc);
GFX_Sampler gfx_make_sampler(GFX_SamplerDesc desc);
u64 gfx_make_buffer(u64 size, b32 gpu, u64 align = 16);
GFX_Cmd gfx_make_cmd();
GFX_Semaphore gfx_make_semaphore(u64 initial_counter);
GFX_Fence gfx_make_fence();

void gfx_destroy_image(GFX_Image img);
void gfx_destroy_view(GFX_View view);
void gfx_destroy_pipeline(GFX_Pipeline pip);

void gfx_make_bind(GFX_DescriptorDesc desc);
void gfx_bind_buffer(u64 buf, u64 size, u32 binding);
void gfx_make_binding_buffers(Slice<GFX_BufferDesc> descs);
void gfx_flush_descriptors();
void gfx_bind_view(GFX_View view, u32 binding, u32 idx);
void gfx_bind_sampler(GFX_Sampler sampler, u32 binding, u32 idx);

void gfx_begin_cmd(VkCommandBuffer cmd);
void gfx_end_cmd(VkCommandBuffer cmd);

void gfx_cmd_viewport(GFX_Cmd cmd, Rng2 rect, b32 flip_y = false);
void gfx_cmd_scissor(GFX_Cmd cmd, Rng2 rect);
void gfx_cmd_primitive_type(GFX_Cmd cmd, GFX_PrimitiveType t);
void gfx_cmd_cull_mode(GFX_Cmd cmd, GFX_CullMode cm);
void gfx_cmd_face_winding(GFX_Cmd cmd, GFX_FaceWinding fw);
void gfx_cmd_depth_test(GFX_Cmd cmd, b32 disable);
void gfx_cmd_depth_write(GFX_Cmd cmd, b32 enable);
void gfx_cmd_depth_compare(GFX_Cmd cmd, GFX_CompareOp op);
void gfx_cmd_color_blend_enable(GFX_Cmd cmd, b32 enable);
void gfx_cmd_color_blend_equation(GFX_Cmd cmd, GFX_BlendState bs);
void gfx_cmd_color_blend_mask(GFX_Cmd cmd, GFX_BlendState bs);
void gfx_cmd_sample(GFX_Cmd cmd, u32 sample_count);
void gfx_cmd_sample_mask(GFX_Cmd cmd, u32 sample_count, u32 mask);
void gfx_cmd_alpha_to_coverage(GFX_Cmd cmd, b32 enable);

void gfx_cmd_bind_pipeline(GFX_Cmd cmd, GFX_Pipeline pip);

void gfx_cmd_push_constants(GFX_Cmd cmd, GFX_DrawCtx constants);
void gfx_cmd_draw(GFX_Cmd cmd, u32 base_vert, u32 vert_count, u32 instance_count = 1, u32 base_instance = 0);
void gfx_cmd_draw_indirect(GFX_Cmd cmd, Rng1u range, u64 buf, u32 offset, u32 stride);

void gfx_cmd_copy_buffer(GFX_Cmd cmd, u64 dst, u64 src, u64 size);
void gfx_cmd_copy_buffer_to_image(GFX_Cmd cmd, GFX_Image img, u32 width, u32 height, u32 count, u64 src);

struct GFX_Barriers {
	Array<VkImageMemoryBarrier2, 16> images;
	Array<VkBufferMemoryBarrier2, 16> buffers;
};
void gfx_barrier_image(GFX_Barriers& b, GFX_Image img, GFX_Format format, u32 mip_count, GFX_Sync* from, GFX_Sync to, u32 count = 1);
void gfx_cmd_flush_barriers(VkCommandBuffer cmd, GFX_Barriers& b);
void gfx_cmd_barrier_everything(GFX_Cmd cmd);

void gfx_submit(GFX_Submit submit, VkFence fence = 0);

struct GFX_ColorAtt {
	GFX_View view;
	GFX_View resolve;
	GFX_LoadOp load;
	GFX_StoreOp store;
	V4 clear;
	u32 width, height;
};
struct GFX_DepthAtt {
	GFX_View view;
	GFX_LoadOp load, stencil_load;
	GFX_StoreOp store, stencil_store;
	f32 clear; u8 stencil_clear;
	u32 width, height;
};
struct GFX_Pass2 {
	GFX_ColorAtt color;
	GFX_DepthAtt depth;
};
void gfx_cmd_begin_pass(VkCommandBuffer cmd, GFX_Pass2 pass);
void gfx_cmd_end_pass(VkCommandBuffer cmd);

u64 gfx_semaphore_counter(GFX_Semaphore sem);
void gfx_wait_semaphore(GFX_Semaphore sem, u64 ticket);
void gfx_reset_fence(GFX_Fence fence);
void gfx_wait_fence(GFX_Fence fence);

void gfx_idle();

void gfx_prof_begin_block(GFX_Cmd cmd, String name);
void gfx_prof_end_block(GFX_Cmd cmd);
void gfx_prof_update(GFX_Cmd cmd);

void gfx_init();
void gfx_begin();
void gfx_end();

#if BUILD_DEV
 #define GfxProfBeginBlock(cmd, str) gfx_prof_begin_block(cmd, str)
 #define GfxProfEndBlock() gfx_prof_end_block()
	#define GfxProfScope(cmd, str) DeferLoop(gfx_prof_begin_block(cmd, str), gfx_prof_end_block(cmd))
#else
	#define GfxProfBeginBlock(name)
	#define GfxProfEndBlock()
#endif

