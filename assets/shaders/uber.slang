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

struct VSOutput {
	V4 pos: SV_Position;
	V3 pos_ws;
	V3 norm_ws;
	V3 norm;
	V2 uv;
	u32 color;
	u32 obj_idx;
};

struct UI_VSOutput {
	V4 pos: SV_Position;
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
VkBind(Binding_DrawCtx)        StructuredBuffer<DrawObj> objs;
VkBind(Binding_UI_RectBinding) StructuredBuffer<UI_Rect> ui_rects;
VkBind(Binding_Vertices)       StructuredBuffer<Vertex> vertices;
VkBind(Binding_CpuVertices)    StructuredBuffer<Vertex> cpu_vertices;
VkBind(Binding_Indices)        StructuredBuffer<u32> indices;
VkBind(Binding_SkinMatrices)   StructuredBuffer<M4x4> skin_matrices;
VkBind(Binding_DrawCallMesh)   StructuredBuffer<DrawCall> draws;
VkBind(Binding_Insts)          StructuredBuffer<u32> insts;

#define st state[0]

V4 operator*(M4x4 mat, V4 vec) { return mul(mat, vec); }
V3 operator*(M3x3 mat, V3 vec) { return mul(mat, vec); }
M4x4 operator*(M4x4 a, M4x4 b) { return mul(a, b); }

f32 square(f32 x)           { return x * x; }
f32 cube(f32 x)             { return x * x * x; }
bool flag_has(u64 x, u64 f) { return (x & f) == (f); }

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


// printf("hello %v4f", in.pos);

V2 make_screen_uv(u32 vert_id) { return V2(vert_id & 2, (vert_id << 1) & 2); } // (0,0) (0,2) (2,0)
V4 make_screen_pos(V2 uv) { return V4(uv * 2.0 - 1.0, 0, 1); }

V2 make_quad(u32 vert_id) { return V2(vert_id & 1, vert_id >> 1); } // srip (0,0) (1,0) (0,1) (1,1)

VS_Entry VSOutput vs_uber(u32 vert_id: SV_VertexID, u32 draw_id: SV_DrawIndex, u32 inst_id: SV_InstanceID) {
	DrawCall draw = draws[push.idx + draw_id];
	u32 obj_idx;
	DrawObj obj;
	if(draw.mesh.instance_count > 1) {
		obj_idx = insts[draw.obj_idx + inst_id];
	} else {
		obj_idx = draw.obj_idx;
	}
	obj = objs[obj_idx];
	Vertex in;
	if((obj.flags & DrawFlag_Indexed) != 0) {
		in = vertices[draw.mesh.vert_off + indices[draw.mesh.base + vert_id]];
	} else {
		if((obj.flags & DrawFlag_CpuVert) != 0) {
			in = cpu_vertices[vert_id];
		} else if((obj.flags & DrawFlag_UI) != 0) {
		} else {
			in = vertices[draw.mesh.base + vert_id];
		}
	}
	
	u32 f = obj.flags;
	V3 pos = in.pos;
	V3 norm = unpack_v3_snorm8(in.norm);
	
	if((f & DrawFlag_Skinned) != 0) {
		M4x4 skin =
			unpack_unorm8(in.weights.x) * skin_matrices[in.joints.x] +
			unpack_unorm8(in.weights.y) * skin_matrices[in.joints.y] +
			unpack_unorm8(in.weights.z) * skin_matrices[in.joints.z] +
			unpack_unorm8(in.weights.w) * skin_matrices[in.joints.w];
		pos = (skin * V4(pos, 1)).xyz;
		norm = (skin * V4(norm, 0)).xyz;
	}

	V4 world;
	V4 clip;
	V3 out_norm;
	V2 uv = in.uv;
	
	if((f & DrawFlag_Sky) != 0) {
		M4x4 view = st.view;
		view[0][3] = 0;
		view[1][3] = 0;
		view[2][3] = 0;
		clip = st.proj * (view * V4(pos, 1));
		clip.z = clip.w;
		world = V4(pos, 1);
		out_norm = pos;
	} else if((f & DrawFlag_Screen) != 0) {
		uv = make_screen_uv(vert_id);
		clip = make_screen_pos(uv);
		// world = obj.model * V4(pos, 1);
		// V2 ndc = V2(world.x / st.res.x * 2.0 - 1.0, 1.0 - world.y / st.res.y * 2.0);
		// clip = V4(ndc, world.z, 1.0);
		// out_norm = V3(0, 0, 1);
	}
	else if((f & DrawFlag_UI) != 0) {
		uv = make_quad(vert_id);
		V2 pos = lerp(obj.min, obj.max, uv);
		clip = V4(2 * pos / st.res - 1, 0, 1);
	} else if((f & DrawFlag_BillBoard) != 0) {
		V3 center = obj.model[3].xyz;
		V2 scale = V2(length(obj.model[0].xyz), length(obj.model[1].xyz));
		world = V4(center + st.cam_right * pos.x * scale.x + st.cam_up * pos.y * scale.y, 1);
		clip = st.view_proj * world;
		out_norm = normalize(st.cam_pos - center);
	} else {
		world = obj.model * V4(pos, 1);
		clip  = st.view_proj * world;
		out_norm = (obj.model * V4(norm, 0)).xyz;   
	}
	VSOutput o;
	o.pos = clip;
	o.pos_ws = world.xyz;
	o.norm_ws = out_norm;
	o.uv = uv;
	o.color = in.color;
	o.obj_idx = obj_idx;
	return o;
}

FS_Entry V4 fs_uber(VSOutput in) {
	DrawObj obj = objs[in.obj_idx];
	u32 f = obj.flags;
	V4 o = rgba_from_u32(obj.color);
	if((f & DrawFlag_VertColor) != 0) {
		o *= rgba_from_u32(in.color);
	}
	if((f & DrawFlag_CubeMap) != 0) {
		o *= sample_cube(st.cubemap, normalize(in.norm_ws));
	}
	if((f & DrawFlag_Texture) != 0) {
		o *= sample_texture(obj.tex, in.uv);
	}
	if((f & DrawFlag_Lit) != 0 && st.lit_on) {
		V3 n = normalize(in.norm_ws);
		o.rgb *= shade(in.pos_ws, n);
	}
	if ((f & DrawFlag_Fog) != 0) {
		f32 dist = length(in.pos_ws - st.cam_pos);
		f32 fog  = 1.0 - exp(-dist * st.fog_density);
		o.rgb = lerp(o.rgb, st.fog_color, fog);
	}
	return o;
}

V3 shade(V3 p, V3 n) {
	V3 l = st.ambient;
	l += st.sun_color * max(dot(n, -st.sun_dir), 0.0);
	Loop(i, st.light_count) {
		Light L = lights[i];
		V3  d    = L.pos - p;
		f32 dist = length(d);
		f32 att  = saturate(1.0 - dist / L.rad);
		l += L.color * max(dot(n, d / dist), 0.0) * att * att;
	}
	return l;
}

#if 0 
struct LightResult {
	V3 diffuse;
	V3 specular;
};

V3 do_diffuse(V3 col, V3 l, V3 n) {
	f32 dif = max(dot(n, l), 0);
	return col * dif;
}

V3 do_specular(V3 col, f32 specular_power, V3 v, V3 l, V3 n) {
	V3 r = reflect(-l, n);
	f32 dif = max(dot(r, v), 0);
	return col * pow(dif, specular_power);
}

f32 do_attenuation(f32 rad, f32 dist) {
	return max(1 - dist / rad, 0.0);
}

f32 do_spotcone(Light light, V3 l) {
	f32 theta = dot(light.dir, -l);
	f32 inner = cos(light.inner_angle);
	f32 outer = cos(light.outer_angle);
	return smoothstep(outer, inner, theta);
}

LightResult do_point_light(Light light, f32 specular_power, V3 v, V3 p, V3 n) {
	LightResult res;
	V3 l = light.pos - p;
	f32 dist = length(l);
	l = l / dist;
	f32 attenuation = do_attenuation(light.rad, dist);
	V3 col = rgb_from_u32(light.color);
	res.diffuse = do_diffuse(col, l, n) * attenuation * light.intensity;
	res.specular = do_specular(col, specular_power, v, l, n) * attenuation * light.intensity;
	return res;
}

LightResult do_dir_light(Light light, f32 specular_power, V3 v, V3 p, V3 n) {
	LightResult res;
	V3 l = normalize(-light.dir);
	V3 col = rgb_from_u32(light.color);
	res.diffuse = do_diffuse(col, l, n) * light.intensity;
	res.specular = do_specular(col, specular_power, v, l, n) * light.intensity;
	return res;
}

LightResult do_spot_light(Light light, f32 specular_power, V3 v, V3 p, V3 n) {
	LightResult res;
	V3 l = light.pos - p;
	f32 distance = length( l );
	l = l / distance;
	f32 attenuation = do_attenuation(light.rad, distance);
	f32 spot_intensity = do_spotcone(light, l);
	V3 col = rgb_from_u32(light.color);
	res.diffuse = do_diffuse(col, l, n) * attenuation * spot_intensity * light.intensity;
	res.specular = do_specular(col, specular_power, v, l, n ) * attenuation * spot_intensity * light.intensity;
	return res;
}

V3 do_light(f32 specular_power, V3 p, V3 n) {
	V3 v = normalize(st.cam_pos - p);
	LightResult total_res = {};
	Loop(i, st.light_count) {
		Light light = lights[i];
		LightResult res = {};
		if(light.type != LightType_Dir && length(light.pos - p) > light.rad) continue;
		switch(light.type) {
			case LightType_Point: {
				res = do_point_light(light, specular_power, v, p, n);
			}break;
			case LightType_Dir:{
				res = do_dir_light(light, specular_power, v, p, n);
			}break;
			case LightType_Spot: {
				res = do_spot_light(light, specular_power, v, p, n);
			}break;
		}
		total_res.diffuse += res.diffuse;
		total_res.specular += res.specular;
	}
	return total_res.diffuse + total_res.specular + st.ambient;
}

VS_Entry UI_VSOutput vs_ui(u32 vert_id : SV_VertexID, u32 inst_id : SV_InstanceID) {
	UI_Rect in = ui_rects[inst_id];
	V2 vertices[] = {
		{-1, -1},
		{-1, +1},
		{+1, -1},
		{+1, +1},
	};

	V2 dst_half_size = (in.dst_p1 - in.dst_p0) / 2;
	V2 dst_center = (in.dst_p1 + in.dst_p0) / 2;
	V2 dst_pos = vertices[vert_id] * dst_half_size + dst_center;

	V2 src_half_size = (in.src_p1 - in.src_p0) / 2;
	V2 src_center = (in.src_p1 + in.src_p0) / 2;
	V2 src_pos = vertices[vert_id] * src_half_size + src_center;

	// lerp(0.1,2,3);

	UI_VSOutput o;
	o.pos = V4(2 * dst_pos.x / st.res.x - 1, 2 * dst_pos.y / st.res.y - 1, 0, 1);
	o.uv = V2(src_pos.x / in.tex_size.x, src_pos.y / in.tex_size.y);
	o.color = rgba_from_u32(in.colors[vert_id]);

	o.dst_pos = dst_pos;
	o.dst_center = dst_center;
	o.dst_half_size = dst_half_size;
	o.corner_radius = in.corner_radius;
	o.edge_softness = in.edge_softness;
	o.border_thickness = in.border_thickness;

	o.flags = in.flags;
	o.texture = in.texture;
	return o;
}

f32 round_rect_sdf(V2 p, V2 half_size, f32 r) {
	V2 q = abs(p) - half_size + r;
	return length(max(q, V2(0))) + min(max(q.x, q.y), 0.0f) - r;
}

FS_Entry V4 fs_ui(UI_VSOutput in) {
	V4 sample = V4(1);
	// Font?
	if((in.flags & GpuUI_RectFlag_IsFont) != 0) {
		f32 r = sample_texture(in.texture, in.uv).r;
		sample = r;
	}
	// Texture?
	else if(in.texture > 0) {
		sample = sample_texture(in.texture, in.uv);
	}

	f32 softness = in.edge_softness;
	V2 softness_padding = V2(max(0, softness*2-1));
	f32 dist = round_rect_sdf(in.dst_pos - in.dst_center, in.dst_half_size-softness_padding, in.corner_radius);
	f32 sdf_factor = 1.0f - smoothstep(0, 2*softness, dist);

	f32 border_factor = 1;
	if(in.border_thickness != 0) {
		V2 interior_half_size = in.dst_half_size - V2(in.border_thickness);
		f32 interior_radius_reduce_f = min(interior_half_size.x/in.dst_half_size.x, interior_half_size.y/in.dst_half_size.y);
		f32 interior_corner_radius = in.corner_radius * square(interior_radius_reduce_f);
		f32 inside_d = round_rect_sdf(in.dst_pos - in.dst_center, interior_half_size-softness_padding, interior_corner_radius);
		f32 inside_f = smoothstep(0, 2*softness, inside_d);
		border_factor = inside_f;
	}

	V4 color = in.color * sample * sdf_factor * border_factor;
	return color;
}
#endif



