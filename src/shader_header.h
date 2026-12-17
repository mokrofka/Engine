
UnscopedEnum enum Bindings {
	Binding_State,
	Binding_Textures,
	Binding_Samplers,
	Binding_CubeTextures,
	// Binding_Materials,
	Binding_Lights,
	Binding_DrawCtx,
	Binding_SoftwareRender,
	Binding_UI_RectBinding,
	Binding_Vertices,
	Binding_CpuVertices,
	Binding_Indices,
	Binding_SkinMatrices,
};

UnscopedEnum enum ShaderType {
	Shader_None,
	Shader_Cube,
	Shader_Color,
	Shader_Texture,
	Shader_VertColor,
	Shader_Line,
	Shader_Screen,
	Shader_SoftwareRender,
	Shader_COUNT
};

struct GpuState {
	alignas(16) M4x4 projection_view;
	alignas(16) M4x4 projection;
	alignas(16) M4x4 view;
	alignas(16) M4x4 mat;
	alignas(16) V4 ambient_color;
	alignas(16) V3 cam_pos;
	alignas(8) V2 res;
	u64 p;
	f32 time;
	u32 lights_count;
	u32 cubemap;
	f32 ambient;
	b8 light_is_off;
};

struct Vertex {
	alignas(8) V3f16 pos;
	u32 color;
	alignas(4) V3i8 norm;
	alignas(4) V4u8 joints;
	alignas(4) V4u8 weights;
	alignas(4) V2f16 uv;
};

#define DrawCallFlag_Skeleton    (1<<0)
#define DrawCallFlag_Indexed     (1<<1)
#define DrawCallFlag_CpuVertices (1<<2)
#define LightType_Point 0
#define LightType_Dir   1
#define LightType_Spot  2

struct DrawCallMesh {
	u32 count;
	u32 instance_count;
	u32 base;
	u32 base_instance;
	i32 vert_off;
};

struct Glue(Gpu, DrawCall) {
	DrawCallMesh mesh;
	alignas(16) M4x4 model;
	ShaderType type;
	u32 tex;
	u32 mat;
	u32 cur_resolve_idx;
	u32 color;
	u32 flags;
};

// struct Glue(Gpu, Material) {
// 	alignas(16) V3 ambient;
// 	alignas(16) V3 diffuse;
// 	alignas(16) V3 specular;
// 	f32 shininess;
// 	u32 tex;
// };

struct Glue(Gpu, Light) {
	alignas(16) V3 pos;
	alignas(16) V3 dir;
	u32 type;
	u32 color;
	f32 intensity;
	f32 rad;
	f32 inner_angle;
	f32 outer_angle;
};

#define GpuUI_RectFlag_IsFont 1<<0

struct Glue(Gpu, UI_Rect) {
	alignas(8) V2 dst_p0;
	alignas(8) V2 dst_p1;
	alignas(8) V2 src_p0;
	alignas(8) V2 src_p1;
	alignas(8) V2 tex_size;
	u32 colors[4];
	u32 texture;
	u32 flags;
	f32 corner_radius;
	f32 edge_softness;
	f32 border_thickness;
};




