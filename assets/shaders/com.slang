#define NO_IMPORT_LIB
#include "lib.slang"

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

typedef int8_t  i8;
typedef int16_t i16;
typedef int32_t	i32;
typedef int64_t i64;

typedef float16_t f16;
typedef float  f32;
typedef double f64;

typedef u8  b8;
typedef i32 b32;

typedef float2 V2;
typedef float3 V3;
typedef float4 V4;
typedef float16_t2 V2f16;
typedef float16_t3 V3f16;
typedef uint8_t2   V2u8;
typedef int8_t2 		 V2i8;
typedef uint16_t2  V2u16;
typedef int16_t2   V2i16;
typedef uint8_t3   V3u8;
typedef int8_t3    V3i8;
typedef uint16_t3  V3u16;
typedef int16_t3   V3i16;
typedef uint8_t4   V4u8;
typedef uint4 V4u;

typedef float3x3 M3x3;
typedef float4x4 M4x4;

#define VkBind(idx) [[vk::binding(idx, 0)]]
#define alignas(x)
#define Glue(a, b) b

V4 operator*(M4x4 mat, V4 vec) { return mul(mat, vec); }
V3 operator*(M3x3 mat, V3 vec) { return mul(mat, vec); }
M4x4 operator*(M4x4 a, M4x4 b) { return mul(a, b); }

CONST u32 MaxMaterials = KB(1);
CONST u32 MaxLights = KB(1);

CONST f32 PI = 3.14159265358f;

CONST u32 U8_MAX =  0xff;
CONST u32 U16_MAX = 0xffff;
CONST u32 U32_MAX = 0xffffffff;

#include "../../src/shader_header.h"

struct IndirectDrawCall {
	u32 indexCount;
	u32 instanceCount;
	u32 firstIndex;
	i32 vertexOffset;
	u32 firstInstance;
	u32 base;
};

struct VSOutput {
	V4 pos: SV_Position;
	V3 pos_ws;
	V3 norm_ws;
	V3 norm;
	V2 uv;
	V4 color;
	u32 id; // drawcalls_idx
};

struct UI_VSOutput {
	V4 vert: SV_Position;
	V2 uv;
	V4 color;
	V2 dst_pos;
	V2 dst_center;
	V2 dst_half_size;
	f32 corner_radius;
	f32 edge_softness;
	u32 texture;
	u32 flags;
	f32 border_thickness;
};

struct PushConstants {
	u32 idx;
}

[[vk::push_constant]]
PushConstants push;

VkBind(Bindings.Textures)       Texture2D textures[];
VkBind(Bindings.Samplers)       SamplerState samplers[];
VkBind(Bindings.CubeTextures)   TextureCube cube_texture[];
VkBind(Bindings.State)          StructuredBuffer<GpuState> state;
VkBind(Bindings.Materials)      StructuredBuffer<Material> materials;
VkBind(Bindings.Lights)    					StructuredBuffer<Light> lights;
VkBind(Bindings.DrawCtx)        StructuredBuffer<DrawCall> drawcalls;
// VkBind(Bindings.SoftwareRender) StructuredBuffer<u32> software_render;
VkBind(Bindings.UI_RectBinding) StructuredBuffer<UI_Rect> ui_rects;
VkBind(Bindings.Vertices)       StructuredBuffer<Vertex> vertices;
VkBind(Bindings.CpuVertices)    StructuredBuffer<Vertex> cpu_vertices;
VkBind(Bindings.Indices)        StructuredBuffer<u32> indices;
VkBind(Bindings.SkinMatrices)   StructuredBuffer<M4x4> skin_matrices;

f32 clamp01(f32 x)          { return clamp(x, 0, 1); }
f32 square(f32 x)           { return x * x; }
f32 cube(f32 x)             { return x * x * x; }
bool flag_has(u64 x, u64 f) { return (x & f) == (f); }
bool flag_any(u64 x, u64 f)	{ return bool(x & f); }

f32 deg2rad(f32 degrees) { return degrees * PI / 180; }
f32 rad2deg(f32 radians) { return radians * 180 / PI; }
f32 unlerp(f32 a, f32 b, f32 x)    { return (x - a) / (b - a); }

V4 v4_hadamard(V4 a, V4 b) { return V4(a.x*b.x, a.y*b.y, a.z*b.z, a.w*b.w); }
V4 v4_hadamard_div(V4 a, V4 b) { return V4(a.x/b.x, a.y/b.y, a.z/b.z, a.w/b.w); }

V4 rgba_from_u32(u32 hex) {
	V4 result = V4(((hex >>  0) & 0xff) / 255.0f,
																((hex >>  8) & 0xff) / 255.0f,
																((hex >> 16) & 0xff) / 255.0f,
																((hex >> 24) & 0xff) / 255.0f);
	return result;
}

V3 rgb_from_u32(u32 hex) {
	V3 result = V3(((hex >>  0) & 0xff) / 255.0f,
																((hex >>  8) & 0xff) / 255.0f,
																((hex >> 16) & 0xff) / 255.0f);
	return result;
}

u32 u32_from_rgba(V4 rgba) {
	u32 result = 0;
	result |= ((u32)((u8)(rgba.x*255))) <<  0;
	result |= ((u32)((u8)(rgba.y*255))) <<  8;
	result |= ((u32)((u8)(rgba.z*255))) << 16;
	result |= ((u32)((u8)(rgba.w*255))) << 24;
	return result;
}

M4x4 M4X4_IDENTITY() {
	M4x4 res = {
		1,0,0,0,
		0,1,0,0,
		0,0,1,0,
		0,0,0,1
	};
	return res;
}

V4 sample_texture(u32 texture, V2 uv, u32 sampler = 1) {
	return textures[texture].Sample(samplers[sampler], uv);
}

V4 sample_cube(u32 cube, V3 v, u32 sampler = 1) {
	return cube_texture[cube].Sample(samplers[sampler], v);
}
