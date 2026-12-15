#include "com.h"

#define GFX_SYNC_SHADER_STAGES (VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT)
const GFX_SyncInfo vk_sync_table[GFX_Sync_COUNT] {
	[GFX_Sync_None] = { VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, 0,
		VK_IMAGE_LAYOUT_UNDEFINED, false },
	[GFX_Sync_TransferSrc] = { VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_READ_BIT,
		VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, false },
	[GFX_Sync_TransferDst] = { VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
		VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, true },
	[GFX_Sync_VertexIndexBuffer] = { VK_PIPELINE_STAGE_2_VERTEX_INPUT_BIT, VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT | VK_ACCESS_2_INDEX_READ_BIT,
		VK_IMAGE_LAYOUT_UNDEFINED, false },
	[GFX_Sync_IndirectBuffer] = { VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT, VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT,
		VK_IMAGE_LAYOUT_UNDEFINED, false },
	[GFX_Sync_ShaderRead] = { GFX_SYNC_SHADER_STAGES, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_UNIFORM_READ_BIT,
		VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, false },
	[GFX_Sync_Storage] = { GFX_SYNC_SHADER_STAGES, VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
		VK_IMAGE_LAYOUT_GENERAL, true },
	[GFX_Sync_ColorAttachment] = { VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
		VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, true },
	[GFX_Sync_DepthAttachment] = { VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
		VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL, true },
	[GFX_Sync_Present] = { VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, 0,
		VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, false },
	[GFX_Sync_HostRead] = { VK_PIPELINE_STAGE_2_HOST_BIT, VK_ACCESS_2_HOST_READ_BIT,
		VK_IMAGE_LAYOUT_GENERAL, false },
	[GFX_Sync_General] = { VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT,
		VK_IMAGE_LAYOUT_GENERAL, true },
};

#if OS_WINDOW
	typedef void* HINSTANCE;
	typedef void* HWND;
	typedef void* HANDLE;
	typedef wchar_t* LPCWSTR;
	typedef u32 DWORD;
	typedef void* LPVOID;
	typedef b32 BOOL;
	typedef void* HMONITOR;
	struct SECURITY_ATTRIBUTES {
		DWORD nLength;
		LPVOID lpSecurityDescriptor;
		BOOL bInheritHandle;
	};
	#include <vulkan/vulkan_win32.h>
	void vk_create_surface() {
		VkWin32SurfaceCreateInfoKHR surface_create_info = {
			.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR,
			.hinstance = (HINSTANCE)os_get_handle_info(),
			.hwnd = (HWND)os_get_window_handle()
		};
		vk_check(vkCreateWin32SurfaceKHR(g_st->vk.instance, &surface_create_info, g_st->vk.allocator, &g_st->vk.surface));
		log_info("Vulkan win32 surface created");
	}
	#define VK_SURFACE_NAME VK_KHR_WIN32_SURFACE_EXTENSION_NAME

#elif OS_LINUX
	#if BUILD_X11
		typedef u32 xcb_window_t;
		typedef struct xcb_connection_t xcb_connection_t;
		typedef u32 xcb_visualid_t;
		#include <vulkan/vulkan_xcb.h>
		void vk_create_surface() {
			ProfFunc;
			var& g = st->gfx;
			struct {
				xcb_connection_t* connection;
				xcb_window_t window;
			} vk_surface;
			os_get_gfx_handlers(&vk_surface);
			VkXcbSurfaceCreateInfoKHR surfaceInfo = {
				.sType = VK_STRUCTURE_TYPE_XCB_SURFACE_CREATE_INFO_KHR,
				.connection = vk_surface.connection,
				.window = vk_surface.window,
			};
			PFN_vkCreateXcbSurfaceKHR vkCreateXcbSurfaceKHR = (PFN_vkCreateXcbSurfaceKHR)g.GetInstanceProcAddr(g.instance, "vkCreateXcbSurfaceKHR");
			vk_check(vkCreateXcbSurfaceKHR(g.instance, &surfaceInfo, g.allocator, &g.surface));
			log_info("Vulkan XCB surface created");
		}
		#define VK_SURFACE_NAME VK_KHR_XCB_SURFACE_EXTENSION_NAME

	#else
		#include <vulkan/vulkan_wayland.h>
		void vk_create_surface() {
			struct VK_Surface{
				struct wl_display* wl_display;
				struct wl_surface* wl_surface;
			} vk_surface;
			os_get_gfx_api_handlers(&vk_surface);
			VkWaylandSurfaceCreateInfoKHR surfaceInfo = {
				.sType = VK_STRUCTURE_TYPE_WAYLAND_SURFACE_CREATE_INFO_KHR,
				.display = vk_surface.wl_display,
				.surface = vk_surface.wl_surface,
			};
			PFN_vkCreateWaylandSurfaceKHR vkCreateWaylandSurfaceKHR = (PFN_vkCreateWaylandSurfaceKHR)g_st->vk.GetInstanceProcAddr(g_st->vk.instance, "vkCreateWaylandSurfaceKHR");
			vk_check(vkCreateWaylandSurfaceKHR (g_st->vk.instance, &surfaceInfo, g_st->vk.allocator, &g_st->vk.surface));
			log_info("Vulkan wayland surface created");
		}
		#define VK_SURFACE_NAME VK_KHR_WAYLAND_SURFACE_EXTENSION_NAME
	#endif
#endif

#define VulkanUseAllocator 0

#if VulkanUseAllocator
	VkAllocationCallbacks vk_allocator_create() {
		VkAllocationCallbacks callbacks = {
			.pUserData = nil,
			.pfnAllocation = [](void* user_data, size_t size, size_t alignment, VkSystemAllocationScope allocation_scope){
				void* result = mem_alloc(g_st->vk.alloc, size);
				return result;
			},
			.pfnReallocation = [](void* user_data, void* origin, size_t size, size_t alignment, VkSystemAllocationScope allocation_scope) {
				...
			},
			.pfnFree = [](void* user_data, void* memory){
				if(!memory) { // NOTE: it happens
						return;
				}
				mem_free(memory);
			},
			.pfnInternalAllocation = [](void* user_data, size_t size, VkInternalAllocationType allocation_type, VkSystemAllocationScope allocation_scope){},
			.pfnInternalFree = [](void* user_data, size_t size, VkInternalAllocationType allocation_type, VkSystemAllocationScope allocation_scope){},
		};
		return callbacks;
	}
#endif

String vk_result_str(VkResult result) {
	switch(result) {
		case VK_SUCCESS:                                            return "VK_SUCCESS";
		case VK_NOT_READY:                                          return "VK_NOT_READY";
		case VK_TIMEOUT:                                            return "VK_TIMEOUT";
		case VK_EVENT_SET:                                          return "VK_EVENT_SET";
		case VK_EVENT_RESET:                                        return "VK_EVENT_RESET";
		case VK_INCOMPLETE:                                         return "VK_INCOMPLETE";
		case VK_ERROR_OUT_OF_HOST_MEMORY:                           return "VK_ERROR_OUT_OF_HOST_MEMORY";
		case VK_ERROR_OUT_OF_DEVICE_MEMORY:                         return "VK_ERROR_OUT_OF_DEVICE_MEMORY";
		case VK_ERROR_INITIALIZATION_FAILED:                        return "VK_ERROR_INITIALIZATION_FAILED";
		case VK_ERROR_DEVICE_LOST:                                  return "VK_ERROR_DEVICE_LOST";
		case VK_ERROR_MEMORY_MAP_FAILED:                            return "VK_ERROR_MEMORY_MAP_FAILED";
		case VK_ERROR_LAYER_NOT_PRESENT:                            return "VK_ERROR_LAYER_NOT_PRESENT";
		case VK_ERROR_EXTENSION_NOT_PRESENT:                        return "VK_ERROR_EXTENSION_NOT_PRESENT";
		case VK_ERROR_FEATURE_NOT_PRESENT:                          return "VK_ERROR_FEATURE_NOT_PRESENT";
		case VK_ERROR_INCOMPATIBLE_DRIVER:                          return "VK_ERROR_INCOMPATIBLE_DRIVER";
		case VK_ERROR_TOO_MANY_OBJECTS:                             return "VK_ERROR_TOO_MANY_OBJECTS";
		case VK_ERROR_FORMAT_NOT_SUPPORTED:                         return "VK_ERROR_FORMAT_NOT_SUPPORTED";
		case VK_ERROR_FRAGMENTED_POOL:                              return "VK_ERROR_FRAGMENTED_POOL";
		case VK_ERROR_UNKNOWN:                                      return "VK_ERROR_UNKNOWN";
		case VK_ERROR_OUT_OF_POOL_MEMORY:                           return "VK_ERROR_OUT_OF_POOL_MEMORY";
		case VK_ERROR_INVALID_EXTERNAL_HANDLE:                      return "VK_ERROR_INVALID_EXTERNAL_HANDLE";
		case VK_ERROR_FRAGMENTATION:                                return "VK_ERROR_FRAGMENTATION";
		case VK_ERROR_INVALID_OPAQUE_CAPTURE_ADDRESS:               return "VK_ERROR_INVALID_OPAQUE_CAPTURE_ADDRESS";
		case VK_PIPELINE_COMPILE_REQUIRED:                          return "VK_PIPELINE_COMPILE_REQUIRED";
		case VK_ERROR_SURFACE_LOST_KHR:                             return "VK_ERROR_SURFACE_LOST_KHR";
		case VK_ERROR_NATIVE_WINDOW_IN_USE_KHR:                     return "VK_ERROR_NATIVE_WINDOW_IN_USE_KHR";
		case VK_SUBOPTIMAL_KHR:                                     return "VK_SUBOPTIMAL_KHR";
		case VK_ERROR_OUT_OF_DATE_KHR:                              return "VK_ERROR_OUT_OF_DATE_KHR";
		case VK_ERROR_INCOMPATIBLE_DISPLAY_KHR:                     return "VK_ERROR_INCOMPATIBLE_DISPLAY_KHR";
		case VK_ERROR_VALIDATION_FAILED_EXT:                        return "VK_ERROR_VALIDATION_FAILED_EXT";
		case VK_ERROR_INVALID_SHADER_NV:                            return "VK_ERROR_INVALID_SHADER_NV";
		case VK_ERROR_IMAGE_USAGE_NOT_SUPPORTED_KHR:                return "VK_ERROR_IMAGE_USAGE_NOT_SUPPORTED_KHR";
		case VK_ERROR_VIDEO_PICTURE_LAYOUT_NOT_SUPPORTED_KHR:       return "VK_ERROR_VIDEO_PICTURE_LAYOUT_NOT_SUPPORTED_KHR";
		case VK_ERROR_VIDEO_PROFILE_OPERATION_NOT_SUPPORTED_KHR:    return "VK_ERROR_VIDEO_PROFILE_OPERATION_NOT_SUPPORTED_KHR";
		case VK_ERROR_VIDEO_PROFILE_FORMAT_NOT_SUPPORTED_KHR:       return "VK_ERROR_VIDEO_PROFILE_FORMAT_NOT_SUPPORTED_KHR";
		case VK_ERROR_VIDEO_PROFILE_CODEC_NOT_SUPPORTED_KHR:        return "VK_ERROR_VIDEO_PROFILE_CODEC_NOT_SUPPORTED_KHR";
		case VK_ERROR_VIDEO_STD_VERSION_NOT_SUPPORTED_KHR:          return "VK_ERROR_VIDEO_STD_VERSION_NOT_SUPPORTED_KHR";
		case VK_ERROR_INVALID_DRM_FORMAT_MODIFIER_PLANE_LAYOUT_EXT: return "VK_ERROR_INVALID_DRM_FORMAT_MODIFIER_PLANE_LAYOUT_EXT";
		case VK_ERROR_PRESENT_TIMING_QUEUE_FULL_EXT:                return "VK_ERROR_PRESENT_TIMING_QUEUE_FULL_EXT";
		case VK_ERROR_NOT_PERMITTED_KHR:                            return "VK_ERROR_NOT_PERMITTED_KHR";
		case VK_ERROR_FULL_SCREEN_EXCLUSIVE_MODE_LOST_EXT:          return "VK_ERROR_FULL_SCREEN_EXCLUSIVE_MODE_LOST_EXT";
		case VK_THREAD_IDLE_KHR:                                    return "VK_THREAD_IDLE_KHR";
		case VK_THREAD_DONE_KHR:                                    return "VK_THREAD_DONE_KHR";
		case VK_OPERATION_DEFERRED_KHR:                             return "VK_OPERATION_DEFERRED_KHR";
		case VK_OPERATION_NOT_DEFERRED_KHR:                         return "VK_OPERATION_NOT_DEFERRED_KHR";
		case VK_ERROR_COMPRESSION_EXHAUSTED_EXT:                    return "VK_ERROR_COMPRESSION_EXHAUSTED_EXT";
		case VK_ERROR_INCOMPATIBLE_SHADER_BINARY_EXT:               return "VK_ERROR_INCOMPATIBLE_SHADER_BINARY_EXT";
		case VK_ERROR_INVALID_VIDEO_STD_PARAMETERS_KHR:             return "VK_ERROR_INVALID_VIDEO_STD_PARAMETERS_KHR";
		case VK_PIPELINE_BINARY_MISSING_KHR:                        return "VK_PIPELINE_BINARY_MISSING_KHR";
		case VK_ERROR_NOT_ENOUGH_SPACE_KHR:                         return "VK_ERROR_NOT_ENOUGH_SPACE_KHR";
		case VK_RESULT_MAX_ENUM:                                    return "VK_RESULT_MAX_ENUM";
	}
}

VkImageCreateFlags vk_image_create_flags(GFX_ImageType t) {
	switch(t) {
		InvalidDefaultCase;
		case GFX_ImageType_2D:    return 0;
		case GFX_ImageType_Cube:  return VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;
		case GFX_ImageType_3D:    return 0;
	}
}

VkImageType vk_image_type(GFX_ImageType t) {
	return t == GFX_ImageType_3D ? VK_IMAGE_TYPE_3D : VK_IMAGE_TYPE_2D;
}

VkImageUsageFlags vk_image_usage(GFX_Format fmt) {
	VkImageUsageFlags res = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
	if(fmt == GFX_Format_DepthStencil) res |= VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
	else res |= VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
	return res;
}

VkFormat vk_format(GFX_Format fmt) {
	switch(fmt) {
		InvalidDefaultCase;
		case GFX_Format_R8_UI:          return VK_FORMAT_R8_UINT;
		case GFX_Format_R8:             return VK_FORMAT_R8_UNORM;
		case GFX_Format_BGRA8:          return VK_FORMAT_B8G8R8A8_UNORM;
		case GFX_Format_BGRA8_SRGB:     return VK_FORMAT_B8G8R8A8_SRGB;
		case GFX_Format_RGBA8:          return VK_FORMAT_R8G8B8A8_UNORM;
		case GFX_Format_RGBA8_SRGB:     return VK_FORMAT_R8G8B8A8_SRGB;
		// case GFX_Format_Depth:          return VK_FORMAT_D32_SFLOAT;
		case GFX_Format_DepthStencil:   return VK_FORMAT_D32_SFLOAT_S8_UINT;
	}
}

VkImageAspectFlagBits vk_aspect(GFX_Format fmt) {
	switch(fmt) {
		default:                      return VK_IMAGE_ASPECT_COLOR_BIT;
		case GFX_Format_DepthStencil: return VkImageAspectFlagBits(VK_IMAGE_ASPECT_STENCIL_BIT | VK_IMAGE_ASPECT_DEPTH_BIT);
	};
}

VkPrimitiveTopology vk_primitive_topology(GFX_PrimitiveType t) {
	switch(t) {
		InvalidDefaultCase;
		case GFX_PrimitiveType_Point:         return VK_PRIMITIVE_TOPOLOGY_POINT_LIST;
		case GFX_PrimitiveType_Line:          return VK_PRIMITIVE_TOPOLOGY_LINE_LIST;
		case GFX_PrimitiveType_Triangle:      return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
		case GFX_PrimitiveType_TriangleStrip: return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;
	}
}

VkCullModeFlags vk_cullmode(GFX_CullMode cm) {
	switch(cm) {
		case GFX_CullMode_None:  return VK_CULL_MODE_NONE;
		case GFX_CullMode_Front: return VK_CULL_MODE_FRONT_BIT;
		case GFX_CullMode_Back:  return VK_CULL_MODE_BACK_BIT;
	}
}

VkFrontFace vk_frontface(GFX_FaceWinding fw) { return fw == GFX_FaceWinding_CCW ? VK_FRONT_FACE_COUNTER_CLOCKWISE : VK_FRONT_FACE_CLOCKWISE; }

VkCompareOp vk_compare_op(GFX_CompareOp op) {
	switch(op) {
		InvalidDefaultCase;
		case GFX_CompareOp_Never:         return VK_COMPARE_OP_NEVER;
		case GFX_CompareOp_Always:        return VK_COMPARE_OP_ALWAYS;
		case GFX_CompareOp_Less:          return VK_COMPARE_OP_LESS;
		case GFX_CompareOp_LessEqual:     return VK_COMPARE_OP_LESS_OR_EQUAL;
		case GFX_CompareOp_Greater:       return VK_COMPARE_OP_GREATER;
		case GFX_CompareOp_GreaterEqual:  return VK_COMPARE_OP_GREATER_OR_EQUAL;
		case GFX_CompareOp_Equal:         return VK_COMPARE_OP_EQUAL;
		case GFX_CompareOp_NotEqual:      return VK_COMPARE_OP_NOT_EQUAL;
	}
}

VkStencilOp vk_stencil_op(GFX_StencilOp op) {
	switch(op) {
		InvalidDefaultCase;
		case GFX_StencilOp_Keep:      return VK_STENCIL_OP_KEEP;
		case GFX_StencilOp_Zero:      return VK_STENCIL_OP_ZERO;
		case GFX_StencilOp_Replace:   return VK_STENCIL_OP_REPLACE;
		case GFX_StencilOp_IncrClamp: return VK_STENCIL_OP_INCREMENT_AND_CLAMP;
		case GFX_StencilOp_DecrClamp: return VK_STENCIL_OP_DECREMENT_AND_CLAMP;
		case GFX_StencilOp_Invert:    return VK_STENCIL_OP_INVERT;
		case GFX_StencilOp_IncrWrap:  return VK_STENCIL_OP_INCREMENT_AND_WRAP;
		case GFX_StencilOp_DecrWrap:  return VK_STENCIL_OP_DECREMENT_AND_WRAP;
	}
}

VkBlendOp vk_blend_op(GFX_BlendOp op) {
	switch(op) {
		InvalidDefaultCase;
		case GFX_BlendOp_Add:             return VK_BLEND_OP_ADD;
		case GFX_BlendOp_Subtract:        return VK_BLEND_OP_SUBTRACT;
		case GFX_BlendOp_ReverseSubtract: return VK_BLEND_OP_REVERSE_SUBTRACT;
		case GFX_BlendOp_Min:             return VK_BLEND_OP_MIN;
		case GFX_BlendOp_Max:             return VK_BLEND_OP_MAX;
	}
}

VkBlendFactor vk_blend_factor(GFX_BlendFactor f) {
	switch(f) {
		InvalidDefaultCase;
		case GFX_BlendFactor_Zero:               return VK_BLEND_FACTOR_ZERO;
		case GFX_BlendFactor_One:                return VK_BLEND_FACTOR_ONE;
		case GFX_BlendFactor_SrcColor:           return VK_BLEND_FACTOR_SRC_COLOR;
		case GFX_BlendFactor_OneMinusSrcColor:   return VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR;
		case GFX_BlendFactor_SrcAlpha:           return VK_BLEND_FACTOR_SRC_ALPHA;
		case GFX_BlendFactor_OneMinusSrcAlpha:   return VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
		case GFX_BlendFactor_DstAlpha:           return VK_BLEND_FACTOR_DST_ALPHA;
		case GFX_BlendFactor_OneMinusDstAlpha:   return VK_BLEND_FACTOR_ONE_MINUS_DST_ALPHA;
		case GFX_BlendFactor_SrcAlphaSaturated:  return VK_BLEND_FACTOR_SRC_ALPHA_SATURATE;
		case GFX_BlendFactor_BlendColor:         return VK_BLEND_FACTOR_CONSTANT_COLOR;
		case GFX_BlendFactor_OneMinusBlendColor: return VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_COLOR;
		case GFX_BlendFactor_BlendAlpha:         return VK_BLEND_FACTOR_CONSTANT_ALPHA;
		case GFX_BlendFactor_OneMinusBlendAlpha: return VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_ALPHA;
		case GFX_BlendFactor_Src1Color:          return VK_BLEND_FACTOR_SRC1_COLOR;
		case GFX_BlendFactor_OneMinusSrc1Color:  return VK_BLEND_FACTOR_ONE_MINUS_SRC1_COLOR;
		case GFX_BlendFactor_Src1Alpha:          return VK_BLEND_FACTOR_SRC1_ALPHA;
		case GFX_BlendFactor_OneMinusSrc1Alpha:  return VK_BLEND_FACTOR_ONE_MINUS_SRC1_ALPHA;
	}
}

VkColorComponentFlags vk_color_write_mask(GFX_ColorMask m) {
	u32 res = 0;
	if(m & GFX_ColorMask_R) res |= VK_COLOR_COMPONENT_R_BIT;
	if(m & GFX_ColorMask_G) res |= VK_COLOR_COMPONENT_G_BIT;
	if(m & GFX_ColorMask_B) res |= VK_COLOR_COMPONENT_B_BIT;
	if(m & GFX_ColorMask_A) res |= VK_COLOR_COMPONENT_A_BIT;
	return res;
}

VkAttachmentLoadOp vk_load_op(GFX_LoadOp a) {
	switch(a) {
		case GFX_LoadOp_DontCare: return VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		case GFX_LoadOp_Load:     return VK_ATTACHMENT_LOAD_OP_LOAD;
		case GFX_LoadOp_Clear:    return VK_ATTACHMENT_LOAD_OP_CLEAR;
	}
}

VkAttachmentStoreOp vk_store_op(GFX_StoreOp a) {
	switch(a) {
		InvalidDefaultCase;
		case GFX_StoreOp_DontCare: return VK_ATTACHMENT_STORE_OP_DONT_CARE;
		case GFX_StoreOp_Store:    return VK_ATTACHMENT_STORE_OP_STORE;
	}
}

VkImageViewType vk_image_view_type(GFX_ImageType t) {
	switch(t) {
		InvalidDefaultCase;
		case GFX_ImageType_2D:    return VK_IMAGE_VIEW_TYPE_2D;
		case GFX_ImageType_Cube:  return VK_IMAGE_VIEW_TYPE_CUBE;
		case GFX_ImageType_3D:    return VK_IMAGE_VIEW_TYPE_3D;
	}
}

VkImageViewType vk_image_view_type(GFX_ViewType t) {
	switch(t) {
		InvalidDefaultCase;
		case GFX_ViewType_2D:    return VK_IMAGE_VIEW_TYPE_2D;
		case GFX_ViewType_Cube:  return VK_IMAGE_VIEW_TYPE_CUBE;
		case GFX_ViewType_3D:    return VK_IMAGE_VIEW_TYPE_3D;
	}
}

VkFilter vk_sampler_minmag_filter(GFX_Filter f) {
	switch(f) {
		InvalidDefaultCase;
		case GFX_Filter_Nearest: return VK_FILTER_NEAREST;
		case GFX_Filter_Linear:  return VK_FILTER_LINEAR;
	}
}

VkSamplerMipmapMode vk_sampler_mipmap_mode(GFX_Filter f) {
	switch(f) {
		InvalidDefaultCase;
		case GFX_Filter_Nearest: return VK_SAMPLER_MIPMAP_MODE_NEAREST;
		case GFX_Filter_Linear:  return VK_SAMPLER_MIPMAP_MODE_LINEAR;
	}
}

VkSamplerAddressMode vk_sampler_address_mode(GFX_Wrap f) {
	switch(f) {
		InvalidDefaultCase;
		case GFX_Wrap_Repeat:         return VK_SAMPLER_ADDRESS_MODE_REPEAT;
		case GFX_Wrap_ClampToEdge:    return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
		case GFX_Wrap_ClampToBorder:  return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
		case GFX_Wrap_MirroredRepeat: return VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT;
	}
}

VkBorderColor vk_sampler_border_color(GFX_BorderColor c) {
	switch(c) {
		InvalidDefaultCase;
		case GFX_BorderColor_TransparentBlack: return VK_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK;
		case GFX_BorderColor_OpaqueBlack:      return VK_BORDER_COLOR_FLOAT_OPAQUE_BLACK;
		case GFX_BorderColor_OpaqueWhite:      return VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE;
	}
}

b32 vk_sync_needed(GFX_Sync prev, GFX_Sync next) { return prev != next || vk_sync_table[next].writes; }

VkImageMemoryBarrier2 vk_sync_make_image_barrier(VkImage image, VkImageSubresourceRange range, GFX_Sync prev, GFX_Sync next) {
	var p = vk_sync_table[prev];
	var n = vk_sync_table[next];
	Assert(next != GFX_Sync_None && "UNDEFINED is only a source state");
	Assert(n.layout != VK_IMAGE_LAYOUT_UNDEFINED && "this state is buffer-only");
	VkImageMemoryBarrier2 br = {
		.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
		.srcStageMask = p.stage,
		.srcAccessMask = p.writes ? p.access : 0,
		.dstStageMask = n.stage,
		.dstAccessMask = n.access,
		.oldLayout = p.layout,
		.newLayout = n.layout,
		.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
		.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
		.image = image,
		.subresourceRange = range,
	};
	return br;
}

VkCommandBuffer vk_cur_cmd() { return st->gfx.render_cmds[st->gfx.cur_frame]; }

u32 vk_find_memory_idx(u32 type_filter, u32 property_flags) {
	VkPhysicalDeviceMemoryProperties memory_properties = st->gfx.device.memory;
	u32 idx = -1;
	Loop(i, memory_properties.memoryTypeCount) {
		if(has_bit(type_filter, i) && has_flag(memory_properties.memoryTypes[i].propertyFlags, property_flags)) {
			idx = i;
			break;
		}
	}
	Assert(idx != -1);
	return idx;
}

GFX_Pipeline gfx_make_pipeline(GFX_PipelineDesc desc) {
	var& g = st->gfx;

	// Dynamic rendering
	VkFormat color_formats = vk_format(desc.color);
	VkPipelineRenderingCreateInfo rendering_info = {
		.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
		.colorAttachmentCount = desc.only_depth ? u32(0) : 1,
		.pColorAttachmentFormats = &color_formats,
		.depthAttachmentFormat = vk_format(desc.depth),
		.stencilAttachmentFormat = desc.depth == GFX_Format_DepthStencil ? vk_format(desc.depth) : VK_FORMAT_UNDEFINED,
	};

	VkPipelineVertexInputStateCreateInfo vertex_input_state = {
		.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
	};

	VkPipelineInputAssemblyStateCreateInfo input_assembly_state = {
		.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
		.primitiveRestartEnable = false,
	};

	// Viewport
	VkPipelineViewportStateCreateInfo viewport_state = {
		.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
		.viewportCount = 1,
		.scissorCount = 1,
	};

	// Rasterizer
	VkPipelineRasterizationStateCreateInfo rasterizer_state = {
		.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
		.depthClampEnable = false,
		.rasterizerDiscardEnable = false,
		.polygonMode = VK_POLYGON_MODE_FILL,
		.lineWidth = 1.0f,
	};

	VkPipelineColorBlendStateCreateInfo color_blend_state_info = {
		.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
	};

	// Dynamic state
	VkDynamicState dynamic_states[] = {
		VK_DYNAMIC_STATE_VIEWPORT,
		VK_DYNAMIC_STATE_SCISSOR,
		VK_DYNAMIC_STATE_PRIMITIVE_TOPOLOGY,
		VK_DYNAMIC_STATE_CULL_MODE,
		VK_DYNAMIC_STATE_FRONT_FACE,
		VK_DYNAMIC_STATE_DEPTH_TEST_ENABLE,
		VK_DYNAMIC_STATE_DEPTH_WRITE_ENABLE,
		VK_DYNAMIC_STATE_DEPTH_COMPARE_OP,
		VK_DYNAMIC_STATE_COLOR_BLEND_ENABLE_EXT,
		VK_DYNAMIC_STATE_COLOR_BLEND_EQUATION_EXT,
		VK_DYNAMIC_STATE_COLOR_WRITE_MASK_EXT,
		VK_DYNAMIC_STATE_RASTERIZATION_SAMPLES_EXT,
		VK_DYNAMIC_STATE_SAMPLE_MASK_EXT,
		VK_DYNAMIC_STATE_ALPHA_TO_COVERAGE_ENABLE_EXT
		// VK_DYNAMIC_STATE_BLEND_CONSTANTS,
	};
	VkPipelineDynamicStateCreateInfo dynamic_state_info = {
		.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
		.dynamicStateCount = ArrayCount(dynamic_states),
		.pDynamicStates = dynamic_states,
	};

	// Shader stages
	VkShaderModule module = desc.shader;
	u32 stages_count = 0;
	VkPipelineShaderStageCreateInfo stages[2] = {};
	stages[stages_count++] = {
		.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
		.stage = VK_SHADER_STAGE_VERTEX_BIT,
		.module = module,
		.pName = "vs_main",
	};
	if(!desc.only_vert) {
		stages[stages_count++] = {
			.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
			.stage = VK_SHADER_STAGE_FRAGMENT_BIT,
			.module = module,
			.pName = "fs_main",
		};
	}

	// Pipeline
	VkGraphicsPipelineCreateInfo pipeline_info = {
		.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
		.pNext = &rendering_info,
		.stageCount = stages_count,
		.pStages = stages,
		.pVertexInputState = &vertex_input_state,
		.pInputAssemblyState = &input_assembly_state,
		.pViewportState = &viewport_state,
		.pRasterizationState = &rasterizer_state,
		// .pMultisampleState = &multisampling_info,
		.pDepthStencilState = nil,
		.pColorBlendState = &color_blend_state_info,
		.pDynamicState = &dynamic_state_info,
		.layout = g.pipeline_layout,
	};
	VkPipeline res;
	vk_check(g.CreateGraphicsPipelines(vkdevice, nil, 1, &pipeline_info, g.allocator, &res));
	return res;
}

void vk_loader_load_core() {
	ProfFunc;
	var& g = st->gfx;
	g.lib = os_lib_open("libvulkan.so");
#define X(name) VK_GET_PROC(name)
	VK_GET_PROC_LIST
#undef X
}

void vk_loader_load_instance() {
	ProfFunc;
	var& g = st->gfx;
#define X(name) VK_INSTANCE_GET_PROC(name)
	VK_INSTANCE_GET_PROC_LIST
#undef X
}

void vk_loader_load_device() {
	ProfFunc;
	var& g = st->gfx;
#define X(name) VK_DEVICE_GET_PROC(name)
	VK_DEVICE_GET_PROC_LIST
#undef X
}

void vk_instance_init() {
	ProfFunc;
	Scratch scratch;
	var& g = st->gfx;
	VkApplicationInfo app_info = {
		.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
		.apiVersion = VK_API_VERSION_1_4
	};
	var required_validation_layer_names = array_make<const char*>(scratch);
	var required_extensions = array_make<const char*>(scratch);
	const char* VK1_SURFACE_NAME = "VK_KHR_xcb_surface";
	array_push(required_extensions, VK_KHR_SURFACE_EXTENSION_NAME);
	array_push(required_extensions, VK1_SURFACE_NAME);

#if BUILD_DEBUG
	// Validation layer
	array_push(required_validation_layer_names, "VK_LAYER_KHRONOS_validation");
	log_debug("Required layers:");
	Loop(i, required_validation_layer_names.count) {
		log_debug(required_validation_layer_names[i]);
	}
	u32 available_layer_count = 0;
	VkLayerProperties* available_layers;
	{ProfScope2("enum inst props");
	vk_check(g.EnumerateInstanceLayerProperties(&available_layer_count, nil));
	available_layers = push_array(scratch, VkLayerProperties, available_layer_count);
	vk_check(g.EnumerateInstanceLayerProperties(&available_layer_count, available_layers));
	}
	Loop(i, required_validation_layer_names.count) {
		b32 found = false;
		Loop(j, available_layer_count) {
			if(str_match(required_validation_layer_names[i], available_layers[j].layerName)) {
				found = true;
				log_info("Validation layer %s found", String(required_validation_layer_names[i]));
				break;
			}
		}
		AssertMsg(found, "Required validation layer is missing: %s", String(required_validation_layer_names[i]));
	}

	// Extensions
	array_push(required_extensions, VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
	log_debug("Required extensions:");
	Loop(i, required_extensions.count) {
		log_debug(required_extensions[i]);
	}
	u32 extension_count = 0;
	VkExtensionProperties* props;
	{ProfScope2("enum inst ext");
	g.EnumerateInstanceExtensionProperties(nil, &extension_count, nil);
	props = push_array(scratch, VkExtensionProperties, extension_count);
	g.EnumerateInstanceExtensionProperties(nil, &extension_count, props);
	}
	Loop(i, required_extensions.count) {
		b32 found = false;
		Loop(j, extension_count) {
			if(str_match(required_extensions[i], props[j].extensionName)) {
				found = true;
				log_info("extension %s found", String(required_extensions[i]));
				break;
			}
		}
		AssertMsg(found, "Required extension is missing: %s", String(required_extensions[i]));
	}
#endif

	VkInstanceCreateInfo instance_create_info = {
		.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
		.pApplicationInfo = &app_info,
		.enabledLayerCount = (u32)required_validation_layer_names.count,
		.ppEnabledLayerNames = required_validation_layer_names.data,
		.enabledExtensionCount = (u32)required_extensions.count,
		.ppEnabledExtensionNames = required_extensions.data,
	};
	{
		ProfScope2("init");
		vk_check(g.CreateInstance(&instance_create_info, g.allocator, &g.instance));
	}
	log_info("Vulkan insance created");

#if BUILD_DEBUG
	VkDebugUtilsMessengerCreateInfoEXT debug_create_info = {
		.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT,
		.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT |
																					VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
																					VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT,
		.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
																	VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT |
																	VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT,
		.pfnUserCallback = vk_debug_callback,
	};
	PFN_vkCreateDebugUtilsMessengerEXT func = 0;
	Assign(func, g.GetInstanceProcAddr(g.instance, "vkCreateDebugUtilsMessengerEXT"));
	AssertMsg(func, "Failed to create debug messenger");
	vk_check(func(g.instance, &debug_create_info, g.allocator, &g.debug_messenger));
	log_debug("Vulkan debugger created");
#endif
}

void vk_device_init() {
	ProfFunc;
	Scratch scratch;
	var& g = st->gfx;

	///////////////////////////////////
	// Physical device
	{
		u32 physical_device_count;
		vk_check(g.EnumeratePhysicalDevices(g.instance, &physical_device_count, nil));
		VK_Device* devices = push_array_zero(scratch, VK_Device, physical_device_count);
		VkPhysicalDevice* physical_devices = push_array(scratch, VkPhysicalDevice, physical_device_count);
		vk_check(g.EnumeratePhysicalDevices(g.instance, &physical_device_count, physical_devices));
		b32 discrete_available = false;
		u32 discrete_idx = 0;
		u32 integrated_idx = 0;
		Loop(i, physical_device_count) {
			VK_Device& device = devices[i];
			device.physical_device = physical_devices[i];
			devices[i].depth_format = VK_FORMAT_D32_SFLOAT;
			g.GetPhysicalDeviceProperties(physical_devices[i], &device.properties);
			g.GetPhysicalDeviceFeatures(physical_devices[i], &device.features);
			g.GetPhysicalDeviceMemoryProperties(physical_devices[i], &device.memory);

			///////////////////////////////////
			// Swapchain info
			{
				vk_check(g.GetPhysicalDeviceSurfaceCapabilitiesKHR(device.physical_device, g.surface, &device.surface_capabilities));
				vk_check(g.GetPhysicalDeviceSurfaceFormatsKHR(device.physical_device, g.surface, &device.surface_format_count, nil));
				vk_check(g.GetPhysicalDeviceSurfacePresentModesKHR(device.physical_device, g.surface, &device.present_mode_count, nil));
				device.surface_formats = push_array(g.arena, VkSurfaceFormatKHR, device.surface_format_count);
				device.present_modes = push_array(g.arena, VkPresentModeKHR, device.present_mode_count);
				vk_check(g.GetPhysicalDeviceSurfaceFormatsKHR(device.physical_device, g.surface, &device.surface_format_count, device.surface_formats));
				vk_check(g.GetPhysicalDeviceSurfacePresentModesKHR(device.physical_device, g.surface, &device.present_mode_count, device.present_modes));
			}

			///////////////////////////////////
			// Select queue families
			{
				u32 queue_family_count = 0;
				g.GetPhysicalDeviceQueueFamilyProperties(physical_devices[i], &queue_family_count, nil);
				VkQueueFamilyProperties* queue_families = push_array(scratch, VkQueueFamilyProperties, queue_family_count);
				g.GetPhysicalDeviceQueueFamilyProperties(physical_devices[i], &queue_family_count, queue_families);
				Loop(i, queue_family_count) {
					u32 flags = queue_families->queueFlags;
					if((flags & VK_QUEUE_GRAPHICS_BIT)) {
						device.graphics_queue_family_idx = i;
					}
					if((flags & VK_QUEUE_TRANSFER_BIT) && !(flags & VK_QUEUE_GRAPHICS_BIT)) {
						device.transfer_queue_family_idx = i;
					}
					if((flags & VK_QUEUE_COMPUTE_BIT) && !(flags & VK_QUEUE_GRAPHICS_BIT) && !(flags & VK_QUEUE_TRANSFER_BIT)) {
						device.compute_queue_family_idx = i;
					}
				}
				log_info("Queue Families: Graphics %i, Compute %i, Transfer %i", device.graphics_queue_family_idx, device.compute_queue_family_idx, device.transfer_queue_family_idx);
			}

			///////////////////////////////////
			// Gpu log_info
			log_info("Available device: '%s'", String(device.properties.deviceName));
			switch(device.properties.deviceType) {
				InvalidDefaultCase;
				case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU: {
					integrated_idx = i;
					log_info("GPU type is Integrated");
				}break;
				case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU: {
					discrete_available = true;
					discrete_idx = i;
					log_info("GPU type is Descrete");
				}break;
			}
			log_info("GPU Driver version: %i.%i.%i", VK_VERSION_MAJOR(device.properties.driverVersion), VK_VERSION_MINOR(device.properties.driverVersion), VK_VERSION_PATCH(device.properties.driverVersion));
			log_info("GPU API version: %i.%i.%i", VK_VERSION_MAJOR(device.properties.apiVersion), VK_VERSION_MINOR(device.properties.apiVersion), VK_VERSION_PATCH(device.properties.apiVersion));
			Loop(i, device.memory.memoryHeapCount) {
				f64 mem_size = f64(device.memory.memoryHeaps[i].size) / GB;
				if(device.memory.memoryHeaps[i].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT)
					log_info("Heap %i: GPU: %.2f GiB", i, mem_size);
				else
					log_info("Heap %i: System: %.2f GiB", i, mem_size);
			}

			///////////////////////////////////
			// Find cpu/gpu memory type index
			Loop(i, device.memory.memoryTypeCount) {
				VkMemoryType t = device.memory.memoryTypes[i];
				if(t.propertyFlags == VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) {
					device.gpu_type_idx = i;
					break;
				}
			}
			Loop(i, device.memory.memoryTypeCount) {
				VkMemoryType t = device.memory.memoryTypes[i];
				if(t.propertyFlags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) {
					device.cpu_type_idx = i;
					break;
				}
			}
		}
		if(discrete_available) {
			g.device = devices[discrete_idx];
			log_info("Discrete GPU was choosen");
		} else {
			g.device = devices[integrated_idx];
			log_info("Integrated GPU was choosen");
		}
		log_info("Physical device selected");
	}

	///////////////////////////////////
	// Logical device
	{
		// Find unique queues
		const u32 queue_count = 3;
		Array<u32, queue_count> indices = {};
		array_push(indices, g.device.graphics_queue_family_idx);
		b32 transfer_has = false;
		b32 compute_has = false;
		for(u32 x : indices) {
			if(x == g.device.transfer_queue_family_idx) transfer_has = true;
			if(x == g.device.compute_queue_family_idx) compute_has = true;
		}
		if(!transfer_has) array_push(indices, g.device.transfer_queue_family_idx);
		if(!compute_has) array_push(indices, g.device.compute_queue_family_idx);
		Array<VkDeviceQueueCreateInfo, queue_count> queue_create_infos = {};
		Loop(i, indices.count) {
			f32 queue_priority = 1.0f;
			VkDeviceQueueCreateInfo device_queue_create_info = {
				.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
				.pNext = nil,
				.flags = 0,
				.queueFamilyIndex = indices[i],
				.queueCount = 1,
				.pQueuePriorities = &queue_priority,
			};
			array_push(queue_create_infos, device_queue_create_info);
		}

		///////////////////////////////////
		// Features
		VkPhysicalDeviceExtendedDynamicState3FeaturesEXT eds3 = {
			.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_3_FEATURES_EXT,
			.extendedDynamicState3PolygonMode = true,
			.extendedDynamicState3ColorBlendEnable = true,
			.extendedDynamicState3ColorBlendEquation = true,
			.extendedDynamicState3ColorWriteMask = true,
			.extendedDynamicState3RasterizationSamples = true,
			.extendedDynamicState3SampleMask = true,
			.extendedDynamicState3AlphaToCoverageEnable = true,
		};
		VkPhysicalDeviceVulkan14Features vulkan14 = {
			.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_4_FEATURES,
			.pNext = &eds3,
		};
		VkPhysicalDeviceVulkan13Features vulkan13 = {
			.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
			.pNext = &vulkan14,
			.synchronization2 = true,
			.dynamicRendering = true,
		};
		VkPhysicalDeviceVulkan12Features vulkan12 = {
			.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
			.pNext = &vulkan13,
			.bufferDeviceAddress = true,
			.shaderSampledImageArrayNonUniformIndexing = true,     // allows runtime indexing
			.descriptorBindingSampledImageUpdateAfterBind = true,  // allows update image descriptors
			.descriptorBindingPartiallyBound = true,               // allows not updated descriptors
			.runtimeDescriptorArray = true,                        // allows not specified size of descriptor array in shader
			.timelineSemaphore = true,
			.shaderInt8 = true,
			.storageBuffer8BitAccess = true,
			.uniformAndStorageBuffer8BitAccess = true,
			.shaderFloat16 = true,
		};
		VkPhysicalDeviceVulkan11Features vulkan11 = {
			.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES,
			.pNext = &vulkan12,
			.shaderDrawParameters = true, // Indirect drawing
			.storageBuffer16BitAccess = true,
			.uniformAndStorageBuffer16BitAccess = true,
		};
		VkPhysicalDeviceFeatures2 features = {
			.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
			.pNext = &vulkan11,
			.features = {
				.multiDrawIndirect = true, // Request indirect drawing
				.fillModeNonSolid = true,  // Request anistrophy
				.samplerAnisotropy = true, // Request wireframe
				.shaderInt64 = true,       // Request 64bit integers
#if BUILD_DEV
				.pipelineStatisticsQuery = true,
#endif
				.shaderInt16 = true,
			}
		};
		const char* extension_names[] = {
			VK_KHR_SWAPCHAIN_EXTENSION_NAME,
			VK_EXT_EXTENDED_DYNAMIC_STATE_3_EXTENSION_NAME,
			VK_KHR_CALIBRATED_TIMESTAMPS_EXTENSION_NAME
		};
		VkDeviceCreateInfo device_create_info = {
			.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
			.pNext = &features,
			.queueCreateInfoCount = queue_create_infos.count,
			.pQueueCreateInfos = queue_create_infos.data,
			.enabledExtensionCount = ArrayCount(extension_names),
			.ppEnabledExtensionNames = extension_names,
		};
		vk_check(g.CreateDevice(g.device.physical_device, &device_create_info, g.allocator, &g.device.logical_device));
		log_info("Logical device created");
	}
}

void vk_recreate_swapchain() {
	var& g = st->gfx;
	if(g.swapchain.h_old) {
		g.swapchain.h_old = g.swapchain.h;
		ArrayCopy(g.swapchain.old_view, g.swapchain.views);
	}
	vk_check(g.GetPhysicalDeviceSurfaceCapabilitiesKHR(g.device.physical_device, g.surface, &g.device.surface_capabilities));
	V2u win_size = os_win_size();
	VkExtent2D swapchain_extent = {win_size.x, win_size.y};
	if(g.device.surface_capabilities.currentExtent.width != U32_MAX) {
		swapchain_extent = g.device.surface_capabilities.currentExtent;
	}
	VkExtent2D min = g.device.surface_capabilities.minImageExtent;
	VkExtent2D max = g.device.surface_capabilities.maxImageExtent;
	swapchain_extent.width = Clamp(swapchain_extent.width, min.width, max.width);
	swapchain_extent.height = Clamp(swapchain_extent.height, min.height, max.height);
	VkSwapchainCreateInfoKHR swapchain_create_info = {
		.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
		.surface = g.surface,
		.minImageCount = g.images_in_flight,
		.imageFormat = g.swapchain.surface_format.format,
		.imageColorSpace = g.swapchain.surface_format.colorSpace,
		.imageExtent = swapchain_extent,
		.imageArrayLayers = 1,
		.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
		.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE,
		.preTransform = g.device.surface_capabilities.currentTransform,
		.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
		.presentMode = g.swapchain.present_mode,
		.clipped = true,
		.oldSwapchain = g.swapchain.h_old ? g.swapchain.h : nil,
	};
	vk_check(g.CreateSwapchainKHR(vkdevice, &swapchain_create_info, g.allocator, &g.swapchain.h));
	u32 image_count = g.images_in_flight;
	vk_check(g.GetSwapchainImagesKHR(vkdevice, g.swapchain.h, &image_count, g.swapchain.images));
	Loop(i, image_count) {
		VkImageViewCreateInfo view_info = {
			.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
			.image = g.swapchain.images[i],
			.viewType = VK_IMAGE_VIEW_TYPE_2D,
			.format = g.swapchain.surface_format.format,
			.subresourceRange = {
				.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
				.baseMipLevel = 0,
				.levelCount = 1,
				.baseArrayLayer = 0,
				.layerCount = 1,
			},
		};
		vk_check(g.CreateImageView(vkdevice, &view_info, g.allocator, &g.swapchain.views[i]));
	}

	///////////////////////////////////
	// Destroy old one
	if(g.swapchain.h_old) {
		gfx_idle();
		Loop(i, g.images_in_flight) {
			g.DestroyImageView(vkdevice, g.swapchain.old_view[i], g.allocator);
		}
		g.DestroySwapchainKHR(vkdevice, g.swapchain.h_old, g.allocator);
	}
}

u64 gfx_choose_address(u64 off) { return off < GFX_GPU_ADDRESS_OFF ? off : off - GFX_GPU_ADDRESS_OFF; }
VkBuffer gfx_choose_buffer(u64 off) { return off < GFX_GPU_ADDRESS_OFF ? st->gfx.cpu_buf : st->gfx.gpu_buf; }

////////////////////////////////////////////////////////////////////////
// @Gfx
u32 gfx_format_bytesize(GFX_Format fmt) {
	switch(fmt) {
		InvalidDefaultCase;
		case GFX_Format_R8_UI:
		case GFX_Format_R8:
			return 1;
		case GFX_Format_BGRA8:
		case GFX_Format_BGRA8_SRGB:
		case GFX_Format_RGBA8:
		case GFX_Format_RGBA8_SRGB:
		// case GFX_Format_Depth:
		case GFX_Format_DepthStencil:
			return 4;
	}
}

GFX_Shader gfx_make_shader(Bytes code) {
	var& g = st->gfx;
	VkShaderModuleCreateInfo module_info = {
		.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
		.codeSize = code.count,
		.pCode = (u32*)code.data,
	};
	VkShaderModule module;
	vk_check(g.CreateShaderModule(vkdevice, &module_info, g.allocator, &module));
	GFX_Shader res = module;
	return res;
}

GFX_Image gfx_make_image(GFX_ImageDesc desc) {
	var& g = st->gfx;
	DefSet(desc.type, GFX_ImageType_2D);
	DefSet(desc.count, desc.type == GFX_ImageType_Cube ? 6 : 1);
	DefSet(desc.format, GFX_Format_RGBA8);
	DefSet(desc.samples, 1);
	u32 mip_count = 1;
	if(desc.mipmaps) {
		mip_count = Floor(Log2(Max(desc.width, desc.height))) + 1;
	}
	VkImageCreateInfo image_info = {
		.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
		.flags = vk_image_create_flags(desc.type),
		.imageType = vk_image_type(desc.type),
		.format = vk_format(desc.format),
		.extent = {desc.width, desc.height},
		.mipLevels = mip_count,
		.samples = VkSampleCountFlagBits(desc.samples),
		.tiling = VK_IMAGE_TILING_OPTIMAL,
		.usage = vk_image_usage(desc.format),
		.sharingMode = VK_SHARING_MODE_EXCLUSIVE,
		.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
	};
	if(desc.type == GFX_ImageType_3D) {
		image_info.extent.depth = desc.count;
		image_info.arrayLayers = 1;
	} else {
		image_info.extent.depth = 1;
		image_info.arrayLayers = desc.count;
	}
	VkImage img;
	vk_check(g.CreateImage(vkdevice, &image_info, g.allocator, &img));
	VkMemoryRequirements requirements;
	g.GetImageMemoryRequirements(vkdevice, img, &requirements);
	VkMemoryAllocateInfo alloc_info = {
		.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
		.allocationSize = requirements.size,
		.memoryTypeIndex = g.device.gpu_type_idx,
	};
	VkDeviceMemory mem;
	vk_check(g.AllocateMemory(vkdevice, &alloc_info, g.allocator, &mem));
	vk_check(g.BindImageMemory(vkdevice, img, mem, 0));
	return {img, mem};
}

GFX_View gfx_make_view(GFX_ViewDesc desc) {
	var& g = st->gfx;
	DefSet(desc.count, 1);
	Assert(desc.mip_count);
	if(desc.type == GFX_ViewType_Cube) desc.count = 6;
	u32 aspect = VK_IMAGE_ASPECT_COLOR_BIT;
	if(desc.format == GFX_Format_DepthStencil) aspect = VK_IMAGE_ASPECT_DEPTH_BIT;
	if(desc.stencil) aspect = VK_IMAGE_ASPECT_STENCIL_BIT;
	VkImageViewCreateInfo view_info = {
		.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
		.image = desc.img.h,
		.viewType = vk_image_view_type(desc.type),
		.format = vk_format(desc.format),
		.subresourceRange = {
			.aspectMask = aspect,
			.baseMipLevel = desc.base_mip,
			.levelCount = desc.mip_count,
			.baseArrayLayer = desc.base,
			.layerCount = desc.count,
		},
	};
	GFX_View view;
	vk_check(g.CreateImageView(vkdevice, &view_info, g.allocator, &view));
	return view;
}

GFX_Sampler gfx_make_sampler(GFX_SamplerDesc desc) {
	var& g = st->gfx;
	DefSet(desc.min_filter, GFX_Filter_Nearest);
	DefSet(desc.mag_filter, GFX_Filter_Nearest);
	DefSet(desc.mipmap_filter, GFX_Filter_Nearest);
	DefSet(desc.wrap_u, GFX_Wrap_Repeat);
	DefSet(desc.wrap_v, GFX_Wrap_Repeat);
	DefSet(desc.wrap_w, GFX_Wrap_Repeat);
	DefSet(desc.max_lod, VK_LOD_CLAMP_NONE);
	DefSet(desc.border_color, GFX_BorderColor_OpaqueBlack);
	DefSet(desc.compare, GFX_CompareOp_Never);
	DefSet(desc.max_anisotropy, 1);
	VkSamplerCreateInfo sampler_info = {
		.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
		.magFilter = vk_sampler_minmag_filter(desc.mag_filter),
		.minFilter = vk_sampler_minmag_filter(desc.min_filter),
		.mipmapMode = vk_sampler_mipmap_mode(desc.mipmap_filter),
		.addressModeU = vk_sampler_address_mode(desc.wrap_u),
		.addressModeV = vk_sampler_address_mode(desc.wrap_v),
		.addressModeW = vk_sampler_address_mode(desc.wrap_w),
		.mipLodBias = 0.0f,
		.anisotropyEnable = desc.max_anisotropy > 1 ? true : false,
		.maxAnisotropy = (f32)desc.max_anisotropy,
		.compareEnable = desc.compare != GFX_CompareOp_Never ? true : false,
		.compareOp = vk_compare_op(desc.compare),
		.minLod = desc.min_lod,
		.maxLod = desc.max_lod,
		.borderColor = vk_sampler_border_color(desc.border_color),
	};
	GFX_Sampler res;
	vk_check(g.CreateSampler(vkdevice, &sampler_info, g.allocator, &res));
	return res;
}

u64 gfx_make_buffer(u64 size, b32 gpu, u64 align) {
	var& g = st->gfx;
	u64 off = 0;
	if(gpu) {
		off = offset_push(g.gpu_pos, size, align) + GFX_GPU_ADDRESS_OFF;
		Assert(g.gpu_pos < g.gpu_cap);
	} else {
		off = offset_push(g.cpu_pos, size, align);
		Assert(g.cpu_pos < g.cpu_cap);
	}
	return off;
}

GFX_Cmd gfx_make_cmd() {
	var& g = st->gfx;
	VkCommandBufferAllocateInfo allocate_info = {
		.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
		.commandPool = g.device.cmd_pool,
		.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
		.commandBufferCount = 1,
	};
	VkCommandBuffer cmd;
	vk_check(g.AllocateCommandBuffers(vkdevice, &allocate_info, &cmd));
	return cmd;
}

GFX_Semaphore gfx_make_semaphore(u64 initial_counter) {
	var& g = st->gfx;
	VkSemaphoreTypeCreateInfo timelineInfo = {
		.sType = VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO,
		.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE,
		.initialValue = initial_counter
	};
	VkSemaphoreCreateInfo createInfo = {
		.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,
		.pNext = &timelineInfo
	};
	VkSemaphore res;
	vk_check(g.CreateSemaphore(vkdevice, &createInfo, g.allocator, &res));
	return res;
}

GFX_Fence gfx_make_fence() {
	VkFenceCreateInfo fence_create_info = {
		.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
		.flags = VK_FENCE_CREATE_SIGNALED_BIT,
	};
	VkFence fence;
	vk_check(st->gfx.CreateFence(vkdevice, &fence_create_info, st->gfx.allocator, &fence));
	return fence;
}

void gfx_destroy_image(GFX_Image img) { st->gfx.DestroyImage(vkdevice, img.h, st->gfx.allocator); st->gfx.FreeMemory(vkdevice, img.mem, st->gfx.allocator); }
void gfx_destroy_view(GFX_View view) { st->gfx.DestroyImageView(vkdevice, view, st->gfx.allocator); }

void gfx_destroy_pipeline(GFX_Pipeline pip) {
	var& g = st->gfx;
	g.DestroyPipeline(vkdevice, pip, g.allocator);
}

void gfx_make_bind(GFX_DescriptorDesc desc) {
	var& g = st->gfx;
	DefSet(desc.count, 1);
	DefSet(desc.type, GFX_BindType_Storage);
	var& writer = g.descriptor_writer;
	VkDescriptorBindingFlags flags = {};
	if(desc.type == GFX_BindType_Image) {
		flags = VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT | VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT;
	}
	writer.binding_flags[writer.binds_count] = flags;
	VkDescriptorType descriptor_type;
	switch(desc.type) {
		InvalidDefaultCase;
		case GFX_BindType_Storage: descriptor_type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; break;
		case GFX_BindType_Image: descriptor_type = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE; break;
		case GFX_BindType_Sampler: descriptor_type = VK_DESCRIPTOR_TYPE_SAMPLER; break;
	}
	writer.bindings[writer.binds_count] = {
		.binding = desc.binding,
		.descriptorType = descriptor_type,
		.descriptorCount = desc.count,
		.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
	};
	writer.binds_count++;
}

void gfx_bind_buffer(u64 buf, u64 size, u32 binding) {
	var& g = st->gfx;
	var& writer = g.descriptor_writer;
	writer.buffers[writer.writes_count] = {
		.buffer = gfx_choose_buffer(buf),
		.offset = gfx_choose_address(buf),
		.range = size,
	};
	writer.writes[writer.writes_count] = {
		.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
		.dstSet = g.descriptor_set,
		.dstBinding = binding,
		.dstArrayElement = 0,
		.descriptorCount = 1,
		.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
		.pBufferInfo = &writer.buffers[writer.writes_count],
	};
	writer.writes_count++;
}

void gfx_make_binding_buffers(Slice<GFX_BufferDesc> descs) {
	for(var desc : descs) {
		gfx_make_bind({.binding = desc.binding});
		u64 buf = gfx_make_buffer(desc.no_double ? desc.size : desc.size * GFX_FRAMES_IN_FLIGHT, desc.gpu);
		*desc.out_buf = buf;
		gfx_bind_buffer(buf, desc.size, desc.binding);
	}
}

void gfx_flush_descriptors() {
	var& g = st->gfx;

	///////////////////////////////////
	// Descriptors
	var& writer = g.descriptor_writer;
	VkDescriptorSetLayoutBindingFlagsCreateInfo binding_flags_info = {
		.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO,
		.pNext = nil,
		.bindingCount = writer.binds_count,
		.pBindingFlags = writer.binding_flags,
	};
	VkDescriptorSetLayoutCreateInfo layout_info = {
		.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
		.pNext = &binding_flags_info,
		.flags = VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT,
		.bindingCount = writer.binds_count,
		.pBindings = writer.bindings,
	};
	g.CreateDescriptorSetLayout(vkdevice, &layout_info, g.allocator, &g.descriptor_set_layout);
	VkDescriptorSetAllocateInfo alloc_info = {
		.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
		.descriptorPool = g.descriptor_pool,
		.descriptorSetCount = 1,
		.pSetLayouts = &g.descriptor_set_layout,
	};
	vk_check(g.AllocateDescriptorSets(vkdevice, &alloc_info, &g.descriptor_set));
	Loop(i, writer.writes_count) {
		writer.writes[i].dstSet = g.descriptor_set;
	}
	g.UpdateDescriptorSets(vkdevice, writer.writes_count, writer.writes, 0, nil);

	///////////////////////////////////
	// Pipeline layout
	VkPushConstantRange push_constant = {
		.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
		.offset = 0,
		.size = sizeof(GFX_DrawCtx),
	};
	VkPipelineLayoutCreateInfo pipeline_layout_info = {
		.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
		.setLayoutCount = 1,
		.pSetLayouts = &g.descriptor_set_layout,
		.pushConstantRangeCount = 1,
		.pPushConstantRanges = &push_constant,
	};
	vk_check(g.CreatePipelineLayout(vkdevice, &pipeline_layout_info, g.allocator, &g.pipeline_layout));
}

void gfx_bind_view(GFX_View view, u32 binding, u32 idx) {
	var& g = st->gfx;
	VkDescriptorImageInfo descriptor_image_info = {
		.imageView = view,
		.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
	};
	VkWriteDescriptorSet texture_descriptor = {
		.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
		.dstSet = g.descriptor_set,
		.dstBinding = binding,
		.dstArrayElement = idx,
		.descriptorCount = 1,
		.descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,
		.pImageInfo = &descriptor_image_info,
	};
	g.UpdateDescriptorSets(vkdevice, 1, &texture_descriptor, 0, nil);
}

void gfx_bind_sampler(GFX_Sampler sampler, u32 binding, u32 idx) {
	var& g = st->gfx;
	VkDescriptorImageInfo descriptor_image_info = {
		.sampler = sampler,
		.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
	};
	VkWriteDescriptorSet sampler_descriptor = {
		.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
		.dstSet = g.descriptor_set,
		.dstBinding = Binding_Samplers,
		.dstArrayElement = idx,
		.descriptorCount = 1,
		.descriptorType = VK_DESCRIPTOR_TYPE_SAMPLER,
		.pImageInfo = &descriptor_image_info,
	};
	g.UpdateDescriptorSets(vkdevice, 1, &sampler_descriptor, 0, nil);
}

void gfx_begin_cmd(VkCommandBuffer cmd) {
	VkCommandBufferBeginInfo begin_info = {
		.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
		.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
	};
	vk_check(st->gfx.BeginCommandBuffer(cmd, &begin_info));
}

void gfx_end_cmd(VkCommandBuffer cmd) { vk_check(st->gfx.EndCommandBuffer(cmd)); }

void gfx_cmd_viewport(GFX_Cmd cmd, Rng2 rect, b32 flip_y) {
	var& g = st->gfx;
	f32 y = rect.min.y;
	f32 height = rng2_height(rect);
	if(flip_y) {
		y = height - rect.min.y;
		height = -height;
	}
	VkViewport viewport = {
		.x = rect.min.x,
		.y = y,
		.width = rng2_width(rect),
		.height = height,
		.minDepth = 0.0f,
		.maxDepth = 1.0f,
	};
	g.CmdSetViewport(cmd, 0, 1, &viewport);
}

void gfx_cmd_scissor(GFX_Cmd cmd, Rng2 rect) {
	var& g = st->gfx;
	V2 dim = rng2_dim(rect);
	VkRect2D scissor = {
		.offset = {.x = (i32)rect.min.x, .y = (i32)rect.min.y},
		.extent = {
			.width = (u32)dim.x,
			.height = (u32)dim.y,
		},
	};
	g.CmdSetScissor(cmd, 0, 1, &scissor);
}

void gfx_cmd_primitive_type(GFX_Cmd cmd, GFX_PrimitiveType t)     { st->gfx.CmdSetPrimitiveTopology(cmd, vk_primitive_topology(t)); }
void gfx_cmd_cull_mode(GFX_Cmd cmd, GFX_CullMode cm)              { st->gfx.CmdSetCullMode(cmd, vk_cullmode(cm)); }
void gfx_cmd_face_winding(GFX_Cmd cmd, GFX_FaceWinding fw)        { st->gfx.CmdSetFrontFace(cmd, vk_frontface(fw)); }
void gfx_cmd_depth_test(GFX_Cmd cmd, b32 disable)                 { st->gfx.CmdSetDepthTestEnable(cmd, !disable); }
void gfx_cmd_depth_write(GFX_Cmd cmd, b32 enable)                 { st->gfx.CmdSetDepthWriteEnable(cmd, enable); }
void gfx_cmd_depth_compare(GFX_Cmd cmd, GFX_CompareOp op)         { st->gfx.CmdSetDepthCompareOp(cmd, vk_compare_op(op)); }
void gfx_cmd_color_blend_enable(GFX_Cmd cmd, b32 enable)          { VkBool32 enabled = enable; st->gfx.CmdSetColorBlendEnableEXT(cmd, 0, 1, &enabled); }
void gfx_cmd_color_blend_equation(GFX_Cmd cmd, GFX_BlendState bs) {
	VkColorBlendEquationEXT equation = {
		.srcColorBlendFactor = vk_blend_factor(bs.src_factor_rgb),
		.dstColorBlendFactor = vk_blend_factor(bs.dst_factor_rgb),
		.colorBlendOp = vk_blend_op(bs.op_rgb),
		.srcAlphaBlendFactor = vk_blend_factor(bs.src_factor_alpha),
		.dstAlphaBlendFactor = vk_blend_factor(bs.dst_factor_alpha),
		.alphaBlendOp = vk_blend_op(bs.op_alpha),
	};
	st->gfx.CmdSetColorBlendEquationEXT(cmd, 0, 1, &equation);
};
void gfx_cmd_color_blend_mask(GFX_Cmd cmd, GFX_BlendState bs) {
	VkColorComponentFlags write_mask = vk_color_write_mask(bs.write_mask);
	st->gfx.CmdSetColorWriteMaskEXT(cmd, 0, 1, &write_mask);
}
void gfx_cmd_sample(GFX_Cmd cmd, u32 sample_count) {
	VkSampleCountFlagBits s = VkSampleCountFlagBits(sample_count);
	st->gfx.CmdSetRasterizationSamplesEXT(cmd, s);
}
void gfx_cmd_sample_mask(GFX_Cmd cmd, u32 sample_count, u32 mask) {
	VkSampleCountFlagBits s = VkSampleCountFlagBits(sample_count);
	VkSampleMask m = ~VkSampleMask();
	st->gfx.CmdSetSampleMaskEXT(cmd, s, &m);
}
void gfx_cmd_alpha_to_coverage(GFX_Cmd cmd, b32 enable) { st->gfx.CmdSetAlphaToCoverageEnableEXT(cmd, false); }

void gfx_cmd_bind_pipeline(GFX_Cmd cmd, GFX_Pipeline pip) { st->gfx.CmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pip); }

void gfx_cmd_push_constants(GFX_Cmd cmd, GFX_DrawCtx constants) {
	st->gfx.CmdPushConstants(cmd, st->gfx.pipeline_layout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(GFX_DrawCtx), &constants);
}
void gfx_cmd_draw(GFX_Cmd cmd, u32 base_vert, u32 vert_count, u32 instance_count, u32 base_instance) {
	st->gfx.CmdDraw(cmd, vert_count, instance_count, base_vert, base_instance);
}
void gfx_cmd_draw_indirect(GFX_Cmd cmd, Rng1u rng, u64 buf, u32 offset, u32 stride) {
	var& g = st->gfx;
	g.CmdDrawIndirect(cmd, g.cpu_buf, buf + rng.min*stride, rng1u_dim(rng), stride);
}

void gfx_cmd_copy_buffer(GFX_Cmd cmd, u64 dst, u64 src, u64 size) {
	var& g = st->gfx;
	if(size == 0) return;
	VkBufferCopy2 copy_region = {
		.sType = VK_STRUCTURE_TYPE_BUFFER_COPY_2,
		.srcOffset = gfx_choose_address(src),
		.dstOffset = gfx_choose_address(dst),
		.size = size,
	};
	VkCopyBufferInfo2 info = {
		.sType = VK_STRUCTURE_TYPE_COPY_BUFFER_INFO_2,
		.srcBuffer = gfx_choose_buffer(src),
		.dstBuffer = gfx_choose_buffer(dst),
		.regionCount = 1,
		.pRegions = &copy_region,
	};
	g.CmdCopyBuffer2(cmd, &info);
}

void gfx_cmd_copy_buffer_to_image(GFX_Cmd cmd, GFX_Image img, u32 width, u32 height, u32 count, u64 src) {
	var& g = st->gfx;
	VkBufferImageCopy2 region = {
		.sType = VK_STRUCTURE_TYPE_BUFFER_IMAGE_COPY_2,
		.bufferOffset = gfx_choose_address(src),
		.imageSubresource = {
			.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
			.mipLevel = 0,
			.baseArrayLayer = 0,
			.layerCount = count,
		},
		.imageExtent = { width, height, 1 },
	};
	VkCopyBufferToImageInfo2 info = {
		.sType = VK_STRUCTURE_TYPE_COPY_BUFFER_TO_IMAGE_INFO_2,
		.srcBuffer = gfx_choose_buffer(src),
		.dstImage = img.h,
		.dstImageLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
		.regionCount = 1,
		.pRegions = &region,
	};
	g.CmdCopyBufferToImage2(cmd, &info);
}

void gfx_barrier_image(GFX_Barriers& b, GFX_Image img, GFX_Format format, u32 mip_count, GFX_Sync* from, GFX_Sync to, u32 count) {
	GFX_Sync from_value = GFX_Sync_None;
	if(from) from_value = *from;
	if(!vk_sync_needed(from_value, to)) return;
	VkImageSubresourceRange range = {
		.aspectMask = vk_aspect(format),
		.baseMipLevel = 0,
		.levelCount = mip_count,
		.baseArrayLayer = 0,
		.layerCount = count,
	};
	array_push(b.images, vk_sync_make_image_barrier(img.h, range, from_value, to));
	if(from) *from = to;
}
void gfx_cmd_flush_barriers(VkCommandBuffer cmd, GFX_Barriers& b) {
	var& g = st->gfx;
	if(b.images.count == 0 && b.buffers.count == 0) return;
	VkDependencyInfo dep = {
		.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
		.bufferMemoryBarrierCount = b.buffers.count,
		.pBufferMemoryBarriers = b.buffers.data,
		.imageMemoryBarrierCount = b.images.count,
		.pImageMemoryBarriers = b.images.data,
	};
	g.CmdPipelineBarrier2(cmd, &dep);
	array_clear(b.images);
	array_clear(b.buffers);
}
void gfx_cmd_barrier_everything(GFX_Cmd cmd) {
	var& g = st->gfx;
	VkMemoryBarrier2 mb = {
		.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2,
		.srcStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
		.srcAccessMask = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT,
		.dstStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
		.dstAccessMask = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT,
	};
	VkDependencyInfo dep = {
		.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
		.memoryBarrierCount = 1,
		.pMemoryBarriers = &mb,
	};
	g.CmdPipelineBarrier2(cmd, &dep);
}

void gfx_submit(GFX_Submit submit, VkFence fence) {
	var& g = st->gfx;
	var wait_info = alloca_slice(VkSemaphoreSubmitInfo, submit.wait.count);
	var command_info = alloca_slice(VkCommandBufferSubmitInfo, submit.cmds.count);
	var signal_info = alloca_slice(VkSemaphoreSubmitInfo, submit.signal.count);
	Loop(i, wait_info.count) {
		wait_info[i] = {
			.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
			.semaphore = submit.wait[i].semaphore,
			.value = submit.wait[i].value,
		};
	}
	Loop(i, command_info.count) {
		command_info[i] = {
			.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO,
			.commandBuffer = submit.cmds[i],
		};
	}
	Loop(i, signal_info.count) {
		signal_info[i] = {
			.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
			.semaphore = submit.signal[i].semaphore,
			.value = submit.signal[i].value,
		};
	}
	VkSubmitInfo2 info = {
		.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2,
  .waitSemaphoreInfoCount = u32(wait_info.count),
  .pWaitSemaphoreInfos = wait_info.data,
		.commandBufferInfoCount = u32(command_info.count),
		.pCommandBufferInfos = command_info.data,
		.signalSemaphoreInfoCount = u32(signal_info.count),
		.pSignalSemaphoreInfos = signal_info.data,
	};
	vk_check(g.QueueSubmit2(g.device.graphics_queue, 1, &info, fence));
}

void gfx_cmd_begin_pass(VkCommandBuffer cmd, GFX_Pass2 pass) {
	var& g = st->gfx;
	VkRenderingAttachmentInfo color_info = {};
	VkRenderingAttachmentInfo depth_info = {};
	VkRenderingAttachmentInfo stencil_info = {};
	VkRenderingInfo info = {
		.sType      = VK_STRUCTURE_TYPE_RENDERING_INFO,
		.layerCount = 1,
	};
	u32 width = 0, height = 0;
	var& a = pass.color;
	if(a.view) {
		if(width == 0) {width = a.width; height = a.height;}
		color_info = {
			.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
			.imageView = a.view,
			.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
			.loadOp = vk_load_op(a.load),
			.storeOp = vk_store_op(a.store),
			.clearValue.color.float32 = {a.clear.x, a.clear.y, a.clear.z, a.clear.w},
		};
		if(a.resolve) {
			color_info.resolveMode = VK_RESOLVE_MODE_AVERAGE_BIT;
			color_info.resolveImageView = a.resolve;
			color_info.resolveImageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
		}
		info.colorAttachmentCount = 1,
		info.pColorAttachments = &color_info;
	}
	var& z = pass.depth;
	if(z.view) {
		if(width == 0) {width = z.width; height = z.height;}
		depth_info = {
			.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
			.imageView = z.view,
			.imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
			.loadOp = vk_load_op(z.load),
			.storeOp = vk_store_op(z.store),
			.clearValue.depthStencil.depth = z.clear,
		};
		info.pDepthAttachment = &depth_info;
		stencil_info = depth_info;
		stencil_info.loadOp = vk_load_op(z.stencil_load);
		stencil_info.storeOp = vk_store_op(z.stencil_store);
		stencil_info.clearValue.depthStencil = {.stencil = z.stencil_clear};
		info.pStencilAttachment = &stencil_info;
	}
	Assert(width && height);
	info.renderArea = {.offset = {}, .extent = {width, height}};
	g.CmdBeginRendering(cmd, &info);
}
void gfx_cmd_end_pass(VkCommandBuffer cmd) { st->gfx.CmdEndRendering(cmd); }

u64 gfx_semaphore_counter(GFX_Semaphore sem) { u64 done; vk_check(st->gfx.GetSemaphoreCounterValue(vkdevice, sem, &done)); return done; }
void gfx_wait_semaphore(GFX_Semaphore sem, u64 ticket) {
	VkSemaphoreWaitInfo wi = {
		.sType = VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO,
		.semaphoreCount = 1,
		.pSemaphores = &sem,
		.pValues = &ticket,
	};
	vk_check(st->gfx.WaitSemaphores(vkdevice, &wi, UINT64_MAX));
}

void gfx_reset_fence(GFX_Fence fence) { vk_check(st->gfx.ResetFences(vkdevice, 1, &fence)); }
void gfx_wait_fence(GFX_Fence fence) { vk_check(st->gfx.WaitForFences(vkdevice, 1, &fence, true, U64_MAX)); }

void gfx_idle() { st->gfx.DeviceWaitIdle(vkdevice); }

void gfx_init() {
	ProfFunc;
	var& g = st->gfx;
	g.arena = arena_make(.name = "gfx arena");

#if VulkanUseAllocator
	g._allocator = vk_allocator_create();
	g.allocator = &g._allocator;
#endif

	ProfScope("vulkan loader") {
		vk_loader_load_core();
		vk_instance_init();
		vk_loader_load_instance();
		vk_create_surface();
		vk_device_init();
		vk_loader_load_device();
	}

	///////////////////////////////////
	// Device stuff
	{
		g.GetDeviceQueue(vkdevice, g.device.graphics_queue_family_idx, 0, &g.device.graphics_queue);
		g.GetDeviceQueue(vkdevice, g.device.transfer_queue_family_idx, 0, &g.device.transfer_queue);
		g.GetDeviceQueue(vkdevice, g.device.compute_queue_family_idx, 0, &g.device.compute_queue);
		VkCommandPoolCreateInfo graphics_pool_create_info = {
			.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
			.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
			.queueFamilyIndex = g.device.graphics_queue_family_idx,
		};
		vk_check(g.CreateCommandPool(vkdevice, &graphics_pool_create_info, g.allocator, &g.device.cmd_pool));
		g.images_in_flight = g.device.surface_capabilities.minImageCount;
		g.swapchain.surface_format = g.device.surface_formats[0];
		Loop(i, g.device.surface_format_count) {
			VkSurfaceFormatKHR format = g.device.surface_formats[i];
			if(format.format == VK_FORMAT_B8G8R8A8_UNORM &&
			// if(format.format == VK_FORMAT_B8G8R8A8_SRGB &&
							format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
			{
				if(format.format == VK_FORMAT_B8G8R8A8_UNORM) g.swapchain.format = GFX_Format_BGRA8;
				if(format.format == VK_FORMAT_B8G8R8A8_SRGB) g.swapchain.format = GFX_Format_BGRA8_SRGB;
				g.swapchain.surface_format = format;
				break;
			}
		}
		g.swapchain.present_mode = VK_PRESENT_MODE_IMMEDIATE_KHR;
		vk_recreate_swapchain();
		Loop(i, GFX_FRAMES_IN_FLIGHT) {
			g.render_cmds[i] = gfx_make_cmd();
		}
		// Query pool
		VkQueryPoolCreateInfo pool_info = {
			.sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO,
			.queryType = VK_QUERY_TYPE_TIMESTAMP,
			.queryCount = GFX_MAX_TIME_STAMPS,
		};
		Loop(i, GFX_FRAMES_IN_FLIGHT) {
			vk_check(g.CreateQueryPool(vkdevice, &pool_info, g.allocator, &g.query_pools[i]));
		}
		VkQueryPoolCreateInfo stats_pool_info = {
			.sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO,
			.queryType = VK_QUERY_TYPE_PIPELINE_STATISTICS,
			.queryCount = GFX_MAX_TIME_STAMPS,
			.pipelineStatistics =
				VK_QUERY_PIPELINE_STATISTIC_INPUT_ASSEMBLY_VERTICES_BIT |
				VK_QUERY_PIPELINE_STATISTIC_FRAGMENT_SHADER_INVOCATIONS_BIT,
		};
		Loop(i, GFX_FRAMES_IN_FLIGHT) {
			vk_check(g.CreateQueryPool(vkdevice, &stats_pool_info, g.allocator, &g.stats_query_pools[i]));
		}
		g.ns_per_tick = g.device.properties.limits.timestampPeriod;
	}

	// Sync
	{
		Loop(i, g.images_in_flight) {
			VkSemaphoreCreateInfo semaphore_create_info = {VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
			g.CreateSemaphore(vkdevice, &semaphore_create_info, g.allocator, &g.render_complete_semaphores[i]);
			g.CreateSemaphore(vkdevice, &semaphore_create_info, g.allocator, &g.image_available_semaphores[i]);
		}
		Loop(i, GFX_FRAMES_IN_FLIGHT) {
			VkFenceCreateInfo fence_create_info = {
				.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
				.flags = VK_FENCE_CREATE_SIGNALED_BIT,
			};
			vk_check(g.CreateFence(vkdevice, &fence_create_info, g.allocator, &g.in_flight_fences[i]));
			// g.frames_upload_semaphores[i] = vk_semaphore_make(1);
		}
	}
	
	VkCalibratedTimestampInfoKHR timestamp_info = {
		.sType = VK_STRUCTURE_TYPE_CALIBRATED_TIMESTAMP_INFO_KHR,
		.timeDomain = VK_TIME_DOMAIN_DEVICE_KHR,
	};
	u64 deviation;
	var& cal = g.inflight_cal[g.cur_frame];
	u64 tsc0 = cpu_now();
	g.GetCalibratedTimestampsKHR(vkdevice, 1, &timestamp_info, &cal.gpu_cal, &deviation);
	cal.tsc_cal = tsc0 + (cpu_now() - tsc0) / 2;

	{
		VkDescriptorPoolSize pool_sizes[] = {
			{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, GFX_MAX_STORAGE_BUFFERS},
			{VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, GFX_MAX_IMAGES},
			{VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, GFX_MAX_CUBE_VIEWS},
			{VK_DESCRIPTOR_TYPE_SAMPLER, GFX_MAX_SAMPLERS},
		};
		VkDescriptorPoolCreateInfo pool_info = {
			.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
			.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT | VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT_EXT,
			.maxSets = 1,
			.poolSizeCount = ArrayCount(pool_sizes),
			.pPoolSizes = pool_sizes,
		};
		g.CreateDescriptorPool(vkdevice, &pool_info, g.allocator, &g.descriptor_pool);
	}

	u32 type_idx[] = {g.device.cpu_type_idx, g.device.gpu_type_idx};
	VkDeviceMemory* mems[] = {&g.cpu_mem, &g.gpu_mem};
	u64 sizes[] = {GFX_CPU_MEM_SIZE, GFX_GPU_MEM_SIZE};
	VkBuffer* buffers[] = {&g.cpu_buf, &g.gpu_buf};
	g.cpu_cap = sizes[0];
	g.gpu_cap = sizes[1];
	Loop(i, 2) {
		VkMemoryAllocateFlagsInfoKHR flags_info = {
			.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO_KHR,
			.flags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT,
		};
		VkMemoryAllocateInfo alloc_info = {
			.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
			.pNext = &flags_info,
			.allocationSize = sizes[i],
			.memoryTypeIndex = type_idx[i],
		};
		vk_check(g.AllocateMemory(vkdevice, &alloc_info, g.allocator, mems[i]));
		
		VkBufferUsageFlags buf_usage_flags =
			VK_BUFFER_USAGE_VERTEX_BUFFER_BIT |
			VK_BUFFER_USAGE_INDEX_BUFFER_BIT |
			VK_BUFFER_USAGE_TRANSFER_DST_BIT |
			VK_BUFFER_USAGE_TRANSFER_SRC_BIT |
			VK_BUFFER_USAGE_STORAGE_BUFFER_BIT |
			VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT |
			VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT_KHR;
		VkBufferCreateInfo buffer_create_info = {
			.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
			.size = sizes[i],
			.usage = buf_usage_flags,
			.sharingMode = VK_SHARING_MODE_EXCLUSIVE,
		};
		vk_check(g.CreateBuffer(vkdevice, &buffer_create_info, g.allocator, buffers[i]));

		// VkMemoryRequirements requirements;
		// g.GetBufferMemoryRequirements(vkdevice, res.h, &requirements);
		// u32 mem_prop_flags = gpu ? VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT : VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT;
		// u32 mem_idx = vk_find_memory_idx(requirements.memoryTypeBits, mem_prop_flags);
		// VkMemoryAllocateInfo alloc_info = {
		//   .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
		//   .allocationSize = requirements.size,
		//   .memoryTypeIndex = mem_idx,
		// };
		// NoOp(alloc_info);

		vk_check(g.BindBufferMemory(vkdevice, *buffers[i], *mems[i], 0));
	}
	vk_check(g.MapMemory(vkdevice, g.cpu_mem, 0, GFX_CPU_MEM_SIZE, 0, (void**)&g.cpu_mapped));

	// VkBufferDeviceAddressInfoKHR gpu_address_info = {
	// 	.sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO_KHR,
	// 	.buffer = g.gpu_buf.h,
	// };
	// g.gpu_buf_address = g.GetBufferDeviceAddress(vkdevice, &gpu_address_info);
	// VkBufferDeviceAddressInfoKHR cpu_address_info = {
	// 	.sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO_KHR,
	// 	.buffer = g.cpu_buf.h,
	// };
	// g.cpu_buf_address = g.GetBufferDeviceAddress(vkdevice, &cpu_address_info);
}

void gfx_prof_begin_block(GFX_Cmd cmd, String name) {
	if(prof_st.paused) return;
	var& g = st->gfx;
	g.inflight_query_count[g.cur_frame]++;
	u32 idx = array_push(g.inflight_events[g.cur_frame], {
		.depth = g.stack_depth,
		.name = name,
	});
	g.stack_idx[g.stack_depth++] = idx;
	g.CmdWriteTimestamp(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, g.query_pools[g.cur_frame], idx*2);
	g.CmdBeginQuery(cmd, g.stats_query_pools[g.cur_frame], idx, 0);
}
void gfx_prof_end_block(GFX_Cmd cmd) {
	if(prof_st.paused) return;
	var& g = st->gfx;
	g.stack_depth--;
	u32 idx = g.stack_idx[g.stack_depth];
	g.CmdWriteTimestamp(cmd, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, g.query_pools[g.cur_frame], idx*2 + 1);
	g.CmdEndQuery(cmd, g.stats_query_pools[g.cur_frame], idx);
}

void gfx_prof_update(GFX_Cmd cmd) {
	var& g = st->gfx;
	Assert(g.stack_depth == 0);
	if(!prof_st.paused) {
		u32& query_count = g.inflight_query_count[g.cur_frame];
		if(query_count) {
			u64 timestamps[GFX_MAX_TIME_STAMPS] = {};
			vk_check(g.GetQueryPoolResults(vkdevice, g.query_pools[g.cur_frame], 0, query_count*2, sizeof(u64)*query_count*2,
				timestamps, sizeof(u64), VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT));
			GFX_PipelineStats stats[GFX_MAX_TIME_STAMPS] = {};
			vk_check(g.GetQueryPoolResults(vkdevice, g.stats_query_pools[g.cur_frame], 0, query_count, sizeof(GFX_PipelineStats)*query_count,
				stats, sizeof(GFX_PipelineStats), VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT));
			var& track = prof_st.tracks[Prof_TrackGpu];
			u32 cur_write = track.events_ranges[(prof_st.cur_frame - 1) % GFX_PROF_HISTORY_COUNT].max;
			Loop(i, query_count) {
				u64 start = timestamps[i*2 + 0];
				u64 end = timestamps[i*2 + 1];
				var cal = g.inflight_cal[g.cur_frame];
				f64 ticks_to_tsc = f64(g.ns_per_tick) * cpu_frequency / Billion;
				u64 start_tsc = cal.tsc_cal + (start - cal.gpu_cal) * ticks_to_tsc;
				u64 end_tsc = cal.tsc_cal + (end - cal.gpu_cal) * ticks_to_tsc;
				var& event = g.inflight_events[g.cur_frame][i];
				queue_push(track.events, {
					.depth = event.depth,
					.name = event.name,
					.start_tsc = start_tsc,
					.end_tsc = end_tsc,
				});
			}
			track.events_ranges[prof_st.cur_frame % GFX_PROF_HISTORY_COUNT] = {cur_write, track.events.write};
			queue_release(track.events, rng1u_dim(track.events_ranges[(prof_st.cur_frame - GFX_PROF_HISTORY_COUNT) % GFX_PROF_HISTORY_COUNT]));
			array_clear(g.inflight_events[g.cur_frame]);
		}
		g.CmdResetQueryPool(cmd, g.query_pools[g.cur_frame], 0, GFX_MAX_TIME_STAMPS);
		g.CmdResetQueryPool(cmd, g.stats_query_pools[g.cur_frame], 0, GFX_MAX_TIME_STAMPS);
		query_count = 0;
	}
	VkCalibratedTimestampInfoKHR timestamp_info = {
		.sType = VK_STRUCTURE_TYPE_CALIBRATED_TIMESTAMP_INFO_KHR,
		.timeDomain = VK_TIME_DOMAIN_DEVICE_KHR,
	};
	u64 deviation;
	var& cal = g.inflight_cal[g.cur_frame];
	u64 tsc0 = cpu_now();
	g.GetCalibratedTimestampsKHR(vkdevice, 1, &timestamp_info, &cal.gpu_cal, &deviation);
	cal.tsc_cal = tsc0 + (cpu_now() - tsc0) / 2;
}

void gfx_begin() {
	ProfFunc;
	Scratch scratch;
	var& g = st->gfx;
	ProfScope("rendering waiting") {
		vk_check(g.WaitForFences(vkdevice, 1, &g.in_flight_fences[g.cur_frame], true, U64_MAX));
		vk_check(g.ResetFences(vkdevice, 1, &g.in_flight_fences[g.cur_frame]));
	}
	VkCommandBuffer cmd = vk_cur_cmd();
	gfx_begin_cmd(cmd);

	gfx_prof_update(cmd);

	g.swapchain_resized = false;
	V2u win_size = os_win_size();
	if(win_size != g.size) {
		g.size = win_size;
		g.swapchain_resized = true;
		vk_recreate_swapchain();
		log_info("Swapchain recreated x: %i y: %i", win_size.x, win_size.y);
	}

	g.CmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, g.pipeline_layout, 0, 1, &g.descriptor_set, 0, nil);
	ProfScope("swapchain flip waiting") {
#if BUILD_X11 // NOTE: on x11 errors
		g.AcquireNextImageKHR(vkdevice, g.swapchain.h, U64_MAX, g.image_available_semaphores[g.cur_frame], nil, &g.cur_image);
#else
		vk_check(g_g.AcquireNextImageKHR(vkdevice, g_g.swapchain.handle, U64_MAX, image_available_semaphore, nil, &image_index));
#endif
	}
}

void gfx_end() {
	ProfFunc;
	var& g = st->gfx;
	VkCommandBuffer cmd = vk_cur_cmd();
	// VK_Image img = {
	// 	.h = g.swapchain.images[g.cur_image],
	// 	.count = 1,
	// 	.mip_count = 1,
	// 	.format = g.swapchain.format,
	// 	.sync = GFX_Sync_ColorAttachment,
	// };
	// vk_sync_image_now(cmd, img, GFX_Sync_Present);
	gfx_end_cmd(cmd);

	///////////////////////////////////
	// Render
	GFX_SemaphoreSubmit wait[] = {{g.image_available_semaphores[g.cur_frame]}};
	VkCommandBuffer cmds[] = {vk_cur_cmd()};
	GFX_SemaphoreSubmit signal[] = {{g.render_complete_semaphores[g.cur_image]}};
	gfx_submit({.wait = slice(wait), .cmds = slice(cmds), .signal = slice(signal)}, g.in_flight_fences[g.cur_frame]);

	///////////////////////////////////
	// Present
	VkSemaphore render_complete = g.render_complete_semaphores[g.cur_image];
	VkPresentInfoKHR present_info = {
		.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
		.waitSemaphoreCount = 1,
		.pWaitSemaphores = &render_complete,
		.swapchainCount = 1,
		.pSwapchains = &g.swapchain.h,
		.pImageIndices = &g.cur_image,
	};
#if BUILD_X11 // NOTE: on x11 errors
	VkResult res = g.QueuePresentKHR(g.device.graphics_queue, &present_info);
	NoOp(res);
	if(res != VK_SUCCESS) {
		// log_error("%s", vk_result_str(res));
	}
#else
	vk_check(g_g.QueuePresentKHR(g_g.device.graphics_queue, &present_info));
#endif
	g.cur_frame = (g.cur_frame + 1) % GFX_FRAMES_IN_FLIGHT;
}


