#pragma once
#include "base/base.h"

MakeId(GFX_Image);
MakeId(GFX_Sampler);
MakeId(GFX_Shader);
MakeId(GFX_Pipeline);
MakeId(GFX_View);

enum {
	GFX_FramesInFlight   			= 2,
	GFX_MaxImagesInFlight   = 4,
	GFX_MaxColorAttachments = 4,
	GFX_MaxShaders          = 16,
	GFX_MaxPipelines        = 16,
	GFX_MaxViews            = 128,
	GFX_MaxImages           = 128,
	GFX_MaxSamplers         = 8,
	GFX_MaxCubeViews     			= 8,
	GFX_MaxStorageBuffers   = 16,
	GFX_MaxBindings         = 64,
	GFX_DefaultSampleCount  = 4,
	GFX_StageBufferSize     = MB(40),
	GFX_CpuMemSize          = MB(50),
	GFX_GpuMemSize          = MB(200),
	GFX_GpuAddressOff							= GB(1),
	GFX_MaxTimeStamps 						= KB(1),
	GFX_Prof_HistoryCount = Prof_HistoryCount - GFX_FramesInFlight,
};

//    - unsigned normalized
// S  - signed normalized
// UI - unsigned integer
// SI - signed integer
enum GFX_Format {
	GFX_Format_Default,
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
	GFX_PrimitiveType_Default,
	GFX_PrimitiveType_Point,
	GFX_PrimitiveType_Line,
	GFX_PrimitiveType_Triangle,
	GFX_PrimitiveType_TriangleStrip,
};

enum GFX_Filter {
	GFX_Filter_Default,
	GFX_Filter_Nearest,
	GFX_Filter_Linear,
};

enum GFX_Wrap {
	GFX_Wrap_Default,
	GFX_Wrap_Repeat,
	GFX_Wrap_CalmpToEdge,
	GFX_Wrap_CalmpToBorder,
	GFX_Wrap_MirroredRepeat,
};

enum GFX_BorderColor {
	GFX_BorderColor_Default,
	GFX_BorderColor_TransparentBlack,
	GFX_BorderColor_OpaqueBlack,
	GFX_BorderColor_OpaqueWhite,
};

enum GFX_CullMode {
	GFX_CullMode_Default,
	GFX_CullMode_None,
	GFX_CullMode_Front,
	GFX_CullMode_Back,
};

enum GFX_FaceWinding {
	GFX_FaceWinding_Default,
	GFX_FaceWinding_CCW,
	GFX_FaceWinding_CW,
};

enum GFX_CompareOp {
	GFX_CompareOp_Default,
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
	GFX_StencilOp_Default,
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
	GFX_BlendFactor_Default,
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
	GFX_BlendOp_Default,
	GFX_BlendOp_Add,
	GFX_BlendOp_Subtract,
	GFX_BlendOp_ReverseSubtract,
	GFX_BlendOp_Min,
	GFX_BlendOp_Max,
};

enum GFX_ColorMask {
	GFX_ColorMask_Default = 0,
	GFX_ColorMask_None   = 0x10,
	GFX_ColorMask_R      = 0x1,
	GFX_ColorMask_G      = 0x2,
	GFX_ColorMask_RG     = 0x3,
	GFX_ColorMask_B      = 0x4,
	GFX_ColorMask_RB     = 0x5,
	GFX_ColorMask_GB     = 0x6,
	GFX_ColorMask_RGB    = 0x7,
	GFX_ColorMask_A      = 0x8,
	GFX_ColorMask_RA     = 0x9,
	GFX_ColorMask_GA     = 0xA,
	GFX_ColorMask_RGA    = 0xB,
	GFX_ColorMask_BA     = 0xC,
	GFX_ColorMask_RBA    = 0xD,
	GFX_ColorMask_GBA    = 0xE,
	GFX_ColorMask_RGBA   = 0xF,
};

enum GFX_LoadOp {
	GFX_LoadOp_Default,
	GFX_LoadOp_Clear,
	GFX_LoadOp_Load,
	GFX_LoadOp_DontCare,
};

enum GFX_StoreOp {
	GFX_StoreOp_Default,
	GFX_StoreOp_Store,
	GFX_StoreOp_DontCare,
};

struct GFX_Pass {
	GFX_View color;
	GFX_View resolve;
	GFX_View depth_stencil;
	GFX_LoadOp color_load;
	GFX_StoreOp color_store;
	GFX_LoadOp depth_load;
	GFX_StoreOp depth_store;
	GFX_LoadOp stencil_load;
	GFX_StoreOp stencil_store;
	V4 color_clear;
	f32 depth_clear;
	u8 stencil_clear;
};

enum GFX_ImageType {
	GFX_ImageType_Default,
	GFX_ImageType_2D,
	GFX_ImageType_Cube,
	GFX_ImageType_3D,
	GFX_ImageType_Array,
};

struct GFX_ImageDesc {
	GFX_ImageType type;
	u32 width;
	u32 height;
	u32 slices_count;
	b32 mipmaps;
	GFX_Format format;
	u32 samples;
};

struct GFX_ViewDesc {
	GFX_Image image;
	u32 mip_level;
	u32 mip_level_count;
	u32 slice;
	u32 slice_count;
	b32 stencil;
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
	b32 compute;
	GFX_Shader shader;
	GFX_Format pixel_format;
	GFX_Format depth_pixel_format;
	V4 blend_color;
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

struct GFX_Mesh {
	u32 base_vert;
	u32 vert_count;
	u32 base_index;
	u32 index_count;
	Rng3 aabb;
};

enum GFX_BindType {
	GFX_BindType_Default,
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

enum GFX_StageType {
	GFX_StageType_Texture = 1,
	GFX_StageType_Buffer,
	GFX_StageType_VertIndex,
};

struct GFX_Stage {
	GFX_StageType type;
	GFX_Image img;
	u64 buf;
	u64 index_buf;
	u64 stage_off;
	u64 index_stage_off;
	u64 buf_size;
	u64 index_size;
};

struct GFX_DrawCtx {
	u32 idx;
};

struct GFX_DoubleBuffer {
	void** p;
	u64 size;
};

struct GFX_UploadOp {
	u64 dst;
	GFX_Image img;
	Slice<Bytes> src;
	u64 stage_off;
	u64 size;
};

////////////////////////////////////////////////////////////////////////
// @Vulkan
#include "vulkan/vulkan_core.h"

#if BUILD_DEBUG
	#define VK_CHECK(expr)                 \
		{                                     \
			if(expr != VK_SUCCESS) {           \
				log_error("%s", vk_result_str(expr)); \
				InvalidPath;                      \
			}                                   \
		}
#else
	#define VK_CHECK(expr) expr
#endif
#define vkdevice st->gfx.device.logical_device

#define VK_SyncMaxBatch 16
#define VK_SyncShaderStages (VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT   | \
                            VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | \
                            VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT)
enum VK_Sync {
	VK_Sync_Undefined,
	VK_Sync_TransferSrc,
	VK_Sync_TransferDst,
	VK_Sync_VertexIndexBuffer,
	VK_Sync_IndirectBuffer,
	VK_Sync_ShaderRead,
	VK_Sync_Storage,
	VK_Sync_ColorAttachment,
	VK_Sync_DepthAttachment,
	VK_Sync_Present,
	VK_Sync_HostRead,
	VK_Sync_General,
	VK_Sync_COUNT,
};

struct VK_SyncBatch {
	VkCommandBuffer cmd;
	Array<VkImageMemoryBarrier2, VK_SyncMaxBatch> images;
	Array<VkBufferMemoryBarrier2, VK_SyncMaxBatch> buffers;
};

struct VK_SyncInfo {
	VkPipelineStageFlags2 stage;
	VkAccessFlags2 access;
	VkImageLayout layout;
	b32 writes;
};

// struct VK_SyncBuffer {
// 	VkBuffer buffer;
// 	VkDeviceSize offset;
// 	VkDeviceSize size;
// 	VK_Sync state;
// };

struct VK_SemaphoreSubmit {
	VkSemaphore semaphore;
	u64 value;
};
struct VK_Submit {
	Slice<VK_SemaphoreSubmit> wait;
	Slice<VkCommandBuffer> cmds;
	Slice<VK_SemaphoreSubmit> signal;
};

struct VK_Image {
	VkImage h;
	VkDeviceMemory memory;
	u64 mem_size;
	GFX_ImageType type;
	u32 width;
	u32 height;
	u32 count;
	u32 mip_count;
	GFX_Format format;
	u32 sample_count;
	VK_Sync sync;
};

struct VK_View {
	VkImageView h;
	GFX_Image img;
	u32 mip_level;
	u32 slice;
	u32 mip_level_count;
	u32 slice_count;
};

struct VK_Sampler {
	VkSampler h;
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

struct VK_Shader {
	VkShaderModule h;
};

struct VK_Pipeline {
	VkPipeline h;
	GFX_Shader shader;
	b32 compute;
	GFX_Format pixel_format;
	GFX_Format depth_pixel_format;
	V4 blend_color;
	b32 only_vert;
	b32 only_depth;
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
	VkImage images[GFX_MaxImagesInFlight];
	VkImageView views[GFX_MaxImagesInFlight];
	VK_Image depth_attachment;
	VkSwapchainKHR h_old;
	VkImageView old_view[GFX_MaxImagesInFlight];
};

VkBool32 vk_debug_callback(VkDebugUtilsMessageSeverityFlagBitsEXT message_severity, VkDebugUtilsMessageTypeFlagsEXT message_types, const VkDebugUtilsMessengerCallbackDataEXT* callback_data, void* user_data);
void vk_surface_create();
String vk_result_str(VkResult result);
VkImageCreateFlags vk_image_create_flags(GFX_ImageType t);
VkImageType vk_image_type(GFX_ImageType t);
VkImageUsageFlags vk_image_usage(GFX_Format fmt);
VkFormat vk_format(GFX_Format fmt);
VkImageAspectFlagBits vk_aspect(GFX_Format fmt);

VkPrimitiveTopology vk_primitive_topology(GFX_PrimitiveType t);
VkCullModeFlags vk_cullmode(GFX_CullMode cm);
VkFrontFace vk_frontface(GFX_FaceWinding fw);
VkCompareOp vk_compare_op(GFX_CompareOp op);
VkStencilOp vk_stencil_op(GFX_StencilOp op);
VkBlendOp vk_blend_op(GFX_BlendOp op);
VkBlendFactor vk_blend_factor(GFX_BlendFactor f);
VkColorComponentFlags vk_color_write_mask(GFX_ColorMask m);
VkAttachmentLoadOp vk_load_op(GFX_LoadOp a);
VkAttachmentStoreOp vk_store_op(GFX_StoreOp a);
VkImageViewType vk_image_view_type(GFX_ImageType t);
VkFilter vk_sampler_minmag_filter(GFX_Filter f);
VkSamplerMipmapMode vk_sampler_mipmap_mode(GFX_Filter f);
VkSamplerAddressMode vk_sampler_address_mode(GFX_Wrap f);
VkBorderColor vk_sampler_border_color(GFX_BorderColor c);

b32 vk_sync_needed(VK_Sync prev, VK_Sync next);
VkImageMemoryBarrier2 vk_sync_make_image_barrier(VkImage image, VkImageSubresourceRange range, VK_Sync prev, VK_Sync next);
// VkBufferMemoryBarrier2 vk_sync_make_buffer_barrier(VK_SyncBuffer buf, VK_Sync prev, VK_Sync next);
VK_SyncBatch vk_sync_begin(VkCommandBuffer cmd);
void vk_sync_end(VK_SyncBatch& b);
void vk_sync_image(VK_SyncBatch& b, VK_Image& img, VK_Sync next);
// void vk_sync_buffer(VK_SyncBatch& b, VK_SyncBuffer& buf, VK_Sync next);
void vk_sync_image_now(VkCommandBuffer cmd, VK_Image& img, VK_Sync next);
// void vk_sync_buffer_now(VkCommandBuffer cmd, VK_SyncBuffer& buf, VK_Sync next);
void vk_sync_everything(VkCommandBuffer cmd);

VkSemaphore vk_get_cur_image_available_semaphore();
VkSemaphore vk_get_cur_render_complete_semaphore();
VkCommandBuffer vk_cur_cmd();
u32 vk_find_memory_idx(u32 type_filter, u32 property_flags);
VkSemaphore vk_make_semaphore(u64 initial_counter);

void vk_make_cmd(VkCommandPool pool, u32 count, VkCommandBuffer* out);
void vk_begin_cmd(VkCommandBuffer cmd);
void vk_end_cmd(VkCommandBuffer cmd);
void vk_submit_cmd(VkCommandBuffer cmd);

VkShaderModule vk_make_shader(Slice<u8> code);
VkPipeline vk_make_pipeline(GFX_PipelineDesc desc);
void vk_loader_load_core();
void vk_loader_load_instance();
void vk_loader_load_device();
void vk_instance_init();
void vk_device_init();
void vk_swapchain_create();
void vk_copy_buffer_to_image(VkCommandBuffer cmd, VK_Image image, u64 src);
void vk_copy_buffer(VkCommandBuffer cmd, u64 dst, u64 src, u64 size);
void vk_submit(VK_Submit submit, VkFence fence = null);
void vk_make_mipmaps(VkCommandBuffer cmd, VK_Image& image);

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

	VkQueryPool query_pools[GFX_FramesInFlight];
	VkQueryPool stats_query_pools[GFX_FramesInFlight];
	u32 stack_depth;
	u32 stack_idx[32];
	u32 inflight_query_count[GFX_FramesInFlight];
	Array<GFX_ProfEvent, 32> inflight_events[GFX_FramesInFlight];
	f32 ns_per_tick;
	struct {
		u64 gpu_cal;
		u64 tsc_cal;
	} inflight_cal[GFX_FramesInFlight];
	// ProfTrack track;

	VkSemaphore image_available_semaphores[GFX_MaxImagesInFlight];
	VkSemaphore render_complete_semaphores[GFX_MaxImagesInFlight];
	VkSemaphore compute_complete_semaphores[GFX_MaxImagesInFlight];
	VkFence in_flight_fences[GFX_FramesInFlight];

	VkCommandBuffer render_cmds[GFX_FramesInFlight];
	VkCommandBuffer upload_cmds[GFX_FramesInFlight];

	VkDescriptorPool descriptor_pool;
	VkDescriptorSetLayout descriptor_set_layout;
	VkDescriptorSet descriptor_set;
	VkPipelineLayout pipeline_layout;

	u64 images_mem_usage;
	u64 target_images_mem_usage;

	struct {
		VkDescriptorBindingFlags binding_flags[GFX_MaxBindings];
		VkDescriptorSetLayoutBinding bindings[GFX_MaxBindings];
		u32 binds_count;
		VkDescriptorBufferInfo buffers[GFX_MaxBindings];
		VkWriteDescriptorSet writes[GFX_MaxBindings];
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
	u64 stage_buffer;
	// u64 gpu_buf_address;
	// u64 cpu_buf_address;

	V2u size;
	b32 swapchain_resized;
	u32 images_in_flight;
	u32 cur_image;
	u32 cur_frame;

	PoolGen<VK_Shader, GFX_MaxShaders, GFX_Shader> shaders;
	PoolGen<VK_Pipeline, GFX_MaxPipelines, GFX_Pipeline> pipelines;
	PoolGen<VK_Image, GFX_MaxImages, GFX_Image> images;
	PoolGen<VK_View, GFX_MaxViews, GFX_View> views;
	PoolGen<VK_View, GFX_MaxCubeViews, GFX_View> cubemap_views;
	PoolGen<VK_Sampler, GFX_MaxSamplers, GFX_Sampler> samplers;

	RingBuffer stage_ring;
	VkSemaphore stage_semaphore;
	u64 stage_next_value;
	Mutex stage_mutex;
	Queue<GFX_UploadOp, 256> stage_ops;
	Futex stage_epoch;
	struct StageBatch {
		VkCommandBuffer cmd;
		u64 val;
		u64 ring_end;
	};
	Queue<StageBatch, GFX_FramesInFlight> inflight;

	GFX_Pass prev_pass;
	b32 is_first_pass;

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

GFX_Shader gfx_make_shader(Slice<u8> shd);
GFX_Pipeline gfx_make_pipeline(GFX_PipelineDesc desc);
GFX_Image gfx_make_image(GFX_ImageDesc desc);
GFX_View gfx_make_view(GFX_ViewDesc desc);
GFX_Sampler gfx_make_sampler(GFX_SamplerDesc desc);
u64 gfx_make_buffer(u64 size, b32 gpu, u64 align = 16);

GFX_PipelineDesc gfx_query_pipeline_desc(GFX_Pipeline pip);
GFX_ImageDesc gfx_query_image_desc(GFX_Image img);

void gfx_update_shader(GFX_Shader shd, Slice<u8> code);
void gfx_update_pipeline(GFX_Pipeline pip, GFX_PipelineDesc desc);
u64 gfx_upload(Slice<GFX_UploadOp> ops);
void gfx_stage_pump();
void gfx_wait(u64 ticket);
u64 gfx_completed();

void gfx_destroy_image(GFX_Image img);
void gfx_destroy_view(GFX_View view);
void gfx_destroy_shader(GFX_Shader shd);
void gfx_destroy_pipeline(GFX_Pipeline pip);

void gfx_apply_viewport(Rng2 rect, b32 y_origin_at_bottom = false);
void gfx_apply_scissor(Rng2 rect);
void gfx_apply_primitive_type(GFX_PrimitiveType t);
void gfx_apply_cull_mode(GFX_CullMode cm);
void gfx_apply_face_winding(GFX_FaceWinding fw);
void gfx_apply_depth_test(b32 disable);
void gfx_apply_depth_write(b32 enable);
void gfx_apply_depth_compare(GFX_CompareOp op);
void gfx_apply_color_blend_enable(b32 enable);
void gfx_apply_color_blend_equation(GFX_BlendState bs);
void gfx_apply_color_blend_mask(GFX_BlendState bs);
void gfx_apply_sample(u32 sample_count);
void gfx_apply_sample_mask(u32 sample_count, u32 mask);
void gfx_apply_alpha_to_coverage(b32 enable);

void gfx_push_ctx(GFX_DrawCtx constants);
void gfx_draw(u32 base_vert, u32 vert_count, u32 instance_count = 1, u32 base_instance = 0);
void gfx_draw_indirect(Region region, u64 buf, u32 offset, u32 stride);
void gfx_draw_mesh(GFX_Mesh mesh);

void gfx_begin_pass(GFX_Pass pass);
void gfx_end_pass();

void gfx_bind_pipeline(GFX_Pipeline pip);
void gfx_make_bind(GFX_DescriptorDesc desc);
void gfx_bind_buffer(u64 buf, u64 size, u32 binding);
void gfx_make_binding_buffers(Slice<GFX_BufferDesc> descs);
void gfx_flush_descriptors();
void gfx_idle();

void gfx_begin_timestamp(String name);
void gfx_end_timestamp();

void gfx_init();
void gfx_begin();
void gfx_end();

#if BUILD_DEV
 #define GfxBeginBlock(name) gfx_begin_timestamp(name)			
 #define GfxEndBlock() gfx_end_timestamp()		
#else
	#define GfxBeginBlock(name)
	#define GfxEndBlock()
#endif

