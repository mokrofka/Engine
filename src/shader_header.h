
enum Bindings {
	State,
	Textures,
	Samplers,
	CubeTextures,
	Materials,
	Lights,
	DrawCtx,
	SoftwareRender,
	UI_RectBinding,
	Vertices,
	CpuVertices,
	Indices,
	SkinMatrices,
};

enum class ShaderType {
	Cube = 1,
	E_Color,
	Texture,
	VertColor,
	Line,
	Screen,
	SoftwareRender,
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
};

struct Vertex {
	alignas(8) V3f16 pos;
	u32 color;
	alignas(4) V3i8 norm;
	alignas(4) V4u8 joints;
	alignas(4) V4u8 weights;
	alignas(4) V2f16 uv;
};

static const u32 DrawCallFlag_Skeleton = 1<<1;
static const u32 DrawCallFlag_Indexed = 1<<2;
static const u32 DrawCallFlag_CpuVertices = 1<<3;
static const u32 LightType_Point = 0;
static const u32 LightType_Dir = 1;
static const u32 LightType_Spot = 2;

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

struct Glue(Gpu, Material) {
	alignas(16) V3 ambient;
	alignas(16) V3 diffuse;
	alignas(16) V3 specular;
	f32 shininess;
	u32 tex;
};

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

static const u32 GpuUI_RectFlag_IsFont = 1<<0;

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




