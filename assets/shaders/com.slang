#define KB (1 << 10)
#define MB (1 << 20)

#define Loop(it, c) for(i32 it = 0; it < c; ++it)

#define VS_Entry [shader("vertex")]
#define FS_Entry [shader("fragment")]
#define CS_Entry [shader("compute")]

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

typedef bool b8;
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
typedef uint4 					V4u;

typedef float3x3 M3x3;
typedef float4x4 M4x4;

#define UnscopedEnum [[UnscopedEnum]]
#define alignas(x)
#define Glue(a, b) b
#include "../../src/shader_header.h"

#define PI 3.14159265358f

#define U8_MAX  0xff
#define U16_MAX 0xffff
#define I8_MAX  0x7f
#define I16_MAX 0x7fff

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
	u32 id; // drawcall_idx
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

struct PushConstants { u32 idx; }
[[vk::push_constant]] PushConstants push;

#define VkBind(idx) [[vk::binding(idx, 0)]]
VkBind(Binding_Textures)       Texture2D textures[];
VkBind(Binding_Samplers)       SamplerState samplers[];
VkBind(Binding_CubeTextures)   TextureCube cube_texture[];
VkBind(Binding_State)          StructuredBuffer<GpuState> state;
// VkBind(Binding_Materials)      StructuredBuffer<Material> materials;
VkBind(Binding_Lights)    					StructuredBuffer<Light> lights;
VkBind(Binding_DrawCtx)        StructuredBuffer<DrawCall> drawcalls;
// VkBind(Bindings.SoftwareRender) StructuredBuffer<u32> software_render;
VkBind(Binding_UI_RectBinding) StructuredBuffer<UI_Rect> ui_rects;
VkBind(Binding_Vertices)       StructuredBuffer<Vertex> vertices;
VkBind(Binding_CpuVertices)    StructuredBuffer<Vertex> cpu_vertices;
VkBind(Binding_Indices)        StructuredBuffer<u32> indices;
VkBind(Binding_SkinMatrices)   StructuredBuffer<M4x4> skin_matrices;

#define st state[0]

V4 operator*(M4x4 mat, V4 vec) { return mul(mat, vec); }
V3 operator*(M3x3 mat, V3 vec) { return mul(mat, vec); }
M4x4 operator*(M4x4 a, M4x4 b) { return mul(a, b); }

f32 square(f32 x)           { return x * x; }
f32 cube(f32 x)             { return x * x * x; }
bool flag_has(u64 x, u64 f) { return (x & f) == (f); }
bool flag_any(u64 x, u64 f)	{ return bool(x & f); }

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

V4 sample_texture(u32 texture, V2 uv, u32 sampler = 1) { return textures[texture].Sample(samplers[sampler], uv); }
V4 sample_cube(u32 cube, V3 v, u32 sampler = 1) { return cube_texture[cube].Sample(samplers[sampler], v); }

f32 unpack_unorm8(u8 v) 						{ return f32(v) / U8_MAX; }
f32 unpack_snorm8(i8 v) 						{ return f32(v) / I8_MAX; }
f32 unpack_unorm16(u16 v) 				{ return f32(v) / U16_MAX; }
f32 unpack_snorm16(i16 v) 				{ return f32(v) / I16_MAX; }
V2 unpack_v2_unorm8(V2u8 v) 		{ return V2(unpack_unorm8(v.x), unpack_unorm8(v.y)); }
V2 unpack_v2_snorm8(V2i8 v) 		{ return V2(unpack_snorm8(v.x), unpack_snorm8(v.y)); }
V2 unpack_v2_unorm16(V2u16 v) { return V2(unpack_unorm16(v.x), unpack_unorm16(v.y)); }
V2 unpack_v2_snorm16(V2i16 v) { return V2(unpack_snorm16(v.x), unpack_snorm16(v.y)); }
V3 unpack_v3_unorm8(V3u8 v) 		{ return V3(unpack_unorm8(v.x), unpack_unorm8(v.y), unpack_unorm8(v.z)); }
V3 unpack_v3_snorm8(V3i8 v) 		{ return V3(unpack_snorm8(v.x), unpack_snorm8(v.y), unpack_snorm8(v.z)); }
V3 unpack_v3_unorm16(V3u16 v) { return V3(unpack_unorm16(v.x), unpack_unorm16(v.y), unpack_unorm16(v.z)); }
V3 unpack_v3_snorm16(V3i16 v) { return V3(unpack_snorm16(v.x), unpack_snorm16(v.y), unpack_snorm16(v.z)); }
