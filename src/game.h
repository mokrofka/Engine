#pragma once
#include "base/base.h"
#include "gfx.h"
#include "meta.h"

#define STBI_NO_STDIO
#include "../vendor/stb_image.h"
#include "../vendor/stb_truetype.h"

// make wayland backend work
// obj mouse selection
// that scene, lighting, cvar, console, double buffering, profiler, serialization
// make infinite grid
// imgui vk backend, handle not loaded & dummy
// separate load/make cube/texture
// remove allocator hierarchy
// write custom blender exporter
// why I use swapchain format?
// separate declaring and updating descriptors
// use enums as index
// unity build(many entry points) for shaders!

#define UnscopedEnum
#include "shader_header.h"

#define IMGUI_DISABLE_OBSOLETE_FUNCTIONS
#define IM_VEC2_CLASS_EXTRA \
	no_debug ImVec2(V2 f) : x(f.x), y(f.y) {} \
	operator V2() const { return {x, y}; }

#define IM_STRV_CLASS_EXTRA \
	no_debug ImStrv(String s) : Begin((const char*)s.str), End((const char*)(s.str+s.size)) {}

#include "../vendor/imgui/imgui.h"
#include "../vendor/imgui/imgui_impl_vulkan.h"

namespace ImGui {IMGUI_API const char*   GetKeyChordName(ImGuiKeyChord key_chord);}
namespace im = ImGui;

#define ImBegin(str, ...) 						 DeferLoop(im::Begin(str, ##__VA_ARGS__), im::End())
#define ImBeginChild(str, ...) 		DeferLoop(im::BeginChild(str, ##__VA_ARGS__), im::EndChild())
#define ImBeginGroup()											DeferLoop(im::BeginGroup(), im::EndGroup())
#define ImBeginToolTip()									DeferLoopIf(im::BeginTooltip(), im::EndTooltip())
#define ImBeginTabBar(str)							DeferLoopIf(im::BeginTabBar(str), im::EndTabBar())
#define ImBeginTabItem(str, ...)	DeferLoopIf(im::BeginTabItem(str, nil, ##__VA_ARGS__), im::EndTabItem())
#define ImBeginMainMenuBar()					DeferLoopIf(im::BeginMainMenuBar(), im::EndMainMenuBar())
#define ImBeginMenuBar(str)						DeferLoopIf(im::BeginMenuBar(str), im::EndMenuBar())
#define ImBeginMenu(str)									DeferLoopIf(im::BeginMenu(str), im::EndMenu())
#define ImBeginPopup(str, ...)			DeferLoopIf(im::BeginPopup(str, ##__VA_ARGS__), im::EndPopup())
#define ImGuiTreeNode(str)							DeferLoopIf(im::TreeNode(str), im::TreePop())
#define ImPushID(id) 												DeferLoop(im::PushID(id), im::PopID())
#define ImPushFont(font, size) 		DeferLoop(im::PushFont(font, size), im::PopFont())
#define ImPushClipRect(rect)   		DeferLoop(im::PushClipRect(rect.min, rect.max, true), im::PopClipRect())

#if BUILD_DEV
 #define GfxProfBeginBlock(cmd, str) r_prof_begin_block(cmd, str)
 #define GfxProfEndBlock() r_prof_end_block()
	#define GfxProfScope(cmd, str) DeferLoop(r_prof_begin_block(cmd, str), r_prof_end_block(cmd))
#else
	#define GfxProfBeginBlock(name)
	#define GfxProfEndBlock()
#endif

#define MAX_THINGS 				(1*KB)
#define MAX_UI_RECTS 		(1*KB)
#define MAX_MATERIALS  256
#define MAX_MESHES     256
#define MAX_TEXTURES   256
#define MAX_CUBEMAPS   16
#define MAX_FONTS      16
#define MAX_LIGHTS     256
#define MAX_DEBUG_LINES   (2*KB)
#define MAX_SKIN_MATRICES 16
#define MAX_BONES 							 16
#define MAX_RUNTIME_BONES 16

#define LIGHTGRAY  u32_from_rgba(200, 200, 200, 255)   // Light Gray
#define GRAY       u32_from_rgba(130, 130, 130, 255)   // Gray
#define DARKGRAY   u32_from_rgba(80, 80, 80, 255)      // Dark Gray
#define YELLOW     u32_from_rgba(253, 249, 0, 255)     // Yellow
#define GOLD       u32_from_rgba(255, 203, 0, 255)     // Gold
#define ORANGE     u32_from_rgba(255, 161, 0, 255)     // Orange
#define PINK       u32_from_rgba(255, 109, 194, 255)   // Pink
#define RED        u32_from_rgba(230, 41, 55, 255)     // Red
#define MAROON     u32_from_rgba(190, 33, 55, 255)     // Maroon
#define GREEN      u32_from_rgba(0, 228, 48, 255)      // Green
#define LIME       u32_from_rgba(0, 158, 47, 255)      // Lime
#define DARKGREEN  u32_from_rgba(0, 117, 44, 255)      // Dark Green
#define SKYBLUE    u32_from_rgba(102, 191, 255, 255)   // Sky Blue
#define BLUE       u32_from_rgba(0, 121, 241, 255)     // Blue
#define DARKBLUE   u32_from_rgba(0, 82, 172, 255)      // Dark Blue
#define PURPLE     u32_from_rgba(200, 122, 255, 255)   // Purple
#define VIOLET     u32_from_rgba(135, 60, 190, 255)    // Violet
#define DARKPURPLE u32_from_rgba(112, 31, 126, 255)    // Dark Purple
#define BEIGE      u32_from_rgba(211, 176, 131, 255)   // Beige
#define BROWN      u32_from_rgba(127, 106, 79, 255)    // Brown
#define DARKBROWN  u32_from_rgba(76, 63, 47, 255)      // Dark Brown

#define WHITE      u32_from_rgba(255, 255, 255, 255)   // White
#define BLACK      u32_from_rgba(0, 0, 0, 255)         // Black
#define BLANK      u32_from_rgba(0, 0, 0, 0)           // Blank (Transparent)
#define MAGENTA    u32_from_rgba(255, 0, 255, 255)     // Magenta
#define RAYWHITE   u32_from_rgba(245, 245, 245, 255)   // My own White (raylib logo)

MakeId(OpaqueId);
MakeId(ThingId);
MakeId(LightId);
struct TextureId {u32 idx;};
struct MeshId {u32 idx;};
struct MaterialId {u32 idx;};
struct FontId {u32 idx;};

struct Mesh {
	u32 base_vert;
	u32 vert_count;
	u32 base_index;
	u32 index_count;
	Rng3 aabb;
};

struct Pipeline {
	GFX_Pipeline pip;
	GFX_PipelineDesc desc;
};

struct R_Buffer {
	u64 buf;
	u64 size;
	u64 pos;
};

struct Light {
	V3 pos;
	u32 color;
	f32 intensity;
	f32 rad;
	b32 active;
};

enum AnimPath {
	AnimPath_Pos,
	AnimPath_Rot,
	AnimPath_Scale,
};

struct Sampler {
	f32* times;
	void* values;
	u32 count;
	u32 interpolation_type;
};

struct Channel {
	u32 bone;
	u32 sampler;
	AnimPath path;
};

struct Animation {
	Slice<Sampler> samplers;
	Slice<Channel> channels;
	f32 duration;
};

struct Bone {
	u32 parent;
	Transform local;
};

struct UI_Rect {
	V2 dst_p0;
	V2 dst_p1;
	V2 src_p0;
	V2 src_p1;
	V2 tex_size;
	u32 colors[4];
	u32 texture;
	u32 flags;
	f32 corner_radius;
	f32 edge_softness;
	f32 border_thickness;
};

struct TextureDesc {
	String name;
	u32 width;
	u32 height;
	union {
		u8* data;
		u8* cube[6];
	};
	GFX_Format format;
	b32 is_cube;
	b32 mipmaps;
};

struct Texture {
	GFX_Image image;
	GFX_View view;
	b32 is_ready;
	ImTextureID imgui_id;
	u32 width;
	u32 height;
	u32 mip_count;
	u32 count;
	GFX_Format format;
	u32 descriptor_idx;
};

struct TexUpload {
	GFX_Image image;
	GFX_View view;
	u64 ticket;
};

struct R_UploadOp {
	u64 dst;
	Texture texture;
	GFX_Image img;
	u32 mip_count;
	u32 img_count;
	GFX_Format format;
	u32 width;
	u32 height;
	Slice<Bytes> src;
	u64 stage_off;
	u64 size;
};

struct R_ProfEvent {
	String name;
	u32 depth : 8;
	u32 col : 24;
};

struct MeshDesc {
	String name;
	Slice<Vertex> vertices;
	Slice<u32> indices;
	Rng3 aabb;
	f32 bounds_rad;
};

struct MaterialProps {
	V3 ambient;
	V3 diffuse;
	V3 specular;
	f32 shininess;
};

struct Material {
	ShaderType type;
	u32 pip_state;
	MaterialProps props;
	TextureId base_color;
	u32 idx;
};

struct Glyph {
	Rng2u rect;
	f32 xoff, yoff, xadvance;
};

struct FontDesc {
	String name;
	u32 font_height;
	u8* data;
};

struct Font {
	u32 font_height;
	TextureId texture;
	Glyph glyphs[96];
};

struct DrawCall {
	V3 pos;
	V4 rot;
	V3 scale;
	u32 color;
	MeshId mesh;
	MaterialId mat;
	ShaderType type;
	u32 flags;
};

struct DrawBatch {
	GFX_PipelineState state;
	VArray<DrawCall> draws;
};

struct ShaderModuleWithPipelines {
	GFX_Shader shd;
	Array<u32, 4> pipelines;
};

enum PendingType {
	PendingType_Texture,
	PendingType_Mesh,
};

// struct FinishedGpuTask {
// 	PendingType type;
// 	TextureId texture_id;
// 	MeshId mesh_id;
// 	GFX_Mesh mesh;
// 	Texture texture;
// 	u64 counter;
// };

struct Pending {
	PendingType type;
	u64 ticket;
	MeshId mesh_id;
	TextureId texture_id;
	Texture texture;
	Mesh mesh;
};

// struct TryStage {
// 	MeshDesc desc;
// 	u32 vert_buf;
// 	u32 index_buf;
// 	u32 vert_base;
// 	u32 index_base;
// 	MeshId id;
// };

struct WaitingFont {
	FontId id;
	Font font;
};

#define MESH_LIST     \
	X(Dummy)             \
	X(Cube)              \
	X(MonkeyGlb)         \
	X(Triangle)          \
	X(Axis)              \
	X(Sphere)            \
	X(CubeGlft)          \
	X(CubeTest)\
	X(GreeMan)           \
	X(Barrack)           \
	X(Bubble)            \
	X(T)                 \

#define TEXTURE_LIST  \
	X(Dummy)             \
	X(DummyCubeMap)      \
	X(Orange)            \
	X(Container)         \
	X(Barrack)           \
	X(Bricks)            \

#define MATERIAL_LIST \
	X(Dummy)             \
	X(Orange)            \
	X(Container)         \
	X(Axis)              \
	X(Line)              \
	X(Barrack)           \

enum MeshEnum {
#define X(name) Glue(Mesh_, name),
	MESH_LIST
#undef X
	Mesh_COUNT,
};

enum TextureEnum {
#define X(name) Glue(Texture_, name),
	TEXTURE_LIST
#undef X
	Texture_COUNT,
};

enum MaterialEnum {
#define X(name) Glue(Material_, name),
	MATERIAL_LIST
#undef X
	Material_COUNT,
};

enum FontEnum {
	Font_Dummy,
	Font_COUNT,
};

enum WindowOp {
	WindowOp_Game,
	WindowOp_Profiler,
	WindowOp_Memory,
};

struct WindowDef {
	String name;
	ImGuiKeyChord chord;
	String chord_name;
	WindowOp op;
	b32 open;
	b32 focused;
	b32 focus_next;
	V2 pos;
	V2 size;
	b32 toggle_fullscreen;
	b32 fullscreen;
};

struct MemberDefinition {
	u32 type;
	String name;
	u64 offset;
};

struct Camera2 {
	V2 pos;
	f32 zoom;
	V2 zoom2;
};

struct ProfColors {
	u32 work;
	u32 sleep;
	u32 job;
	u32 async;
	u32 selected;
	u32 hovered;
	u32 border;
	u32 text;
	u32 text_dim;
	u32 current_frame;
	u32 frame_ok;     // < 16ms
	u32 frame_warn;   // 16-20ms
	u32 frame_bad;    // > 20ms
	u32 mem_used;
	u32 mem_committed;
	u32 mem_cap;
};

enum JsType {
	JsType_Null,
	JsType_Bool,
	JsType_Number,
	JsType_Str,
	JsType_Array,
	JsType_Obj,
};

struct JsObj {
	Slice<struct JsField> fields;
};

struct JsVal {
	JsType type;
	union {
		b32 boolean;
		f64 number;
		String str;
		Slice<JsVal> array;
		JsObj obj;
	};
};

struct JsField {
	String key;
	JsVal val;
};

struct JsParser {
	Allocator arena;
	String str;
	u32 cursor;
};

enum WatchOp {
	WatchOp_NotifyHotreload = 1,
	WatchOp_RecompileShader,
	WatchOp_ReloadShader,
	WatchOp_ReloadUberShader,
};

struct WatchFile {
	String path;
	u64 modified;
	WatchOp op;
};

struct WatchDirectory {
	String path;
	OS_Watch watch;
	WatchOp op;
};

typedef u32 EntityFlags;
enum {
	EntityFlag_Referenced = 1,
	EntityFlag_NotRender,
};

struct EntityThing {
	String name;
	EntityFlags flags;
};

struct ThingDesc {
	V3 pos;
	V4 rot;
	V3 scale;
	V3 vel;
	u32 color;
	Rng3 aabb;
	MeshId mesh_id;
	MaterialId mat_id;
};

typedef u32 ThingFlags;
enum {
	ThingFlag_1 = 1,
	ThingFlag_2,
	ThingFlag_3,
};

#define FIELD
#define UI_FIELD
#define PUSH_FIELD
Introspect struct Thing {
	u32 parent;
	u32 next;
	u32 prev;
	u32 first;
	u32 last;
	String name;
	EntityFlags flags;
	ThingFlags tflags;
	V3 pos;
	V4 rot;
	V3 scale;
	Rng3 aabb;
	V3 vel;
	MeshId mesh;
	MaterialId mat;
	u32 color;
	f32 elapsed;
	f32 angle;
	u32 serialized_idx;
	b32 active;
};

typedef u32 ThingState;
enum {
	ThingState_OnFire = 1<<0,
	ThingState_Flying = 1<<1,
	ThingState_Poisoned = 1<<2,
};

#define THING_LIST \
	X(Thing_Cube0) \
	X(Thing_Cube1) \
	X(Thing_Monkey) \

enum ThingEnum {
	Thing_Null,
#define X(x) x,
	THING_LIST
#undef X
	ThingEnum_COUNT,
};

struct GltfInfo {
	Slice<MeshDesc> meshes;
	Slice<TextureDesc> textures;
	Slice<Bone> bones;
	Slice<M4x4> inv_matrices;
	Animation anim;
};

struct GltfAttributes {
	Rng3 aabb;
	Slice<V3> pos;
	Slice<V3> norm;
	Slice<V2> texcoord;
	u32 indices_type;
	u32 indices_count;
	u32* indices32;
	u16* indices16;
	Slice<V4u8> joints;
	Slice<V4> weights;
	String texture;
};

struct GltfInfo2 {
	Slice<GltfAttributes> attributes;
	Animation anim;
	Slice<Bone> bones;
	Slice<M4x4> inv_matrices;
};

struct ThingIter {
	Thing* data;
	u32 count;
	u32* dense;
	u8* gens;
	u32 idx;
	ThingId id;
};

struct Model {
	Slice<MeshId> meshes;
	Slice<MaterialId> materials;
};

struct Shader2 {
	u32 pip;
	ShaderType type;
};

struct RenderTarget2 {
	GFX_Image img;
	GFX_View view;
	u32 width;
	u32 height;
	GFX_Sync sync;
};

struct GlobalState {
	Arena arena;
	Arena frame_arena;
	b32 hotreload;
	M4x4 view;
	M4x4 proj;
	M4x4 view_proj;
	M4x4 inv_view;
	M4x4 inv_proj;
	M4x4 inv_view_proj;
	V4 ambient_color;
	u32 fps;
	
	GFX_State gfx;

	String asset_dir;
	String shader_dir;
	String shader_compiled_dir;
	String models_dir;
	String textures_dir;
	String fonts_dir;
	
	MeshId meshes_ids[Mesh_COUNT];
	TextureId textures_ids[Texture_COUNT];
	MaterialId materials_ids[Material_COUNT];
	FontId fonts_ids[Font_COUNT];

	Map<TextureId, MAX_TEXTURES> texture_id_from_str;
	Map<MeshId, MAX_MESHES> mesh_id_from_str;
	Map<MaterialId, MAX_MATERIALS> material_id_from_str;
	Array<String, MAX_TEXTURES> str_from_texture_id;
	Array<String, MAX_MESHES> str_from_mesh_id;
	Array<String, MAX_MATERIALS> str_from_material_id;

	struct ShaderCompile {
		OS_Handle pid;
		String name;
	};
	Slice<ShaderCompile> shaders_compile;

	Array<WatchFile, 8> watches;
	Array<WatchDirectory, 8> watch_directories;

	Array<WindowDef, 8> windows;
	b32 open_palette;
	b32 show_dear_demo;
	b32 show_main_bar;

	struct {
		V3 pos;
		V3 dir;
		f32 yaw;
		f32 pitch;
		f32 fov;
		f32 accel;
		V3 vel;
		f32 vel_friction;
		b32 fps;
	} cam;
	b32 game_input;
	u64 prev_input[(256+63)/64];
	u64 cur_input[(256+63)/64];

	u32 things_count;
	PoolGen<Thing, MAX_THINGS, ThingId> things;
	u32 lights_count;
	PoolGen<Light, MAX_LIGHTS, LightId> lights;
	
	i32 add_lights_count;
	f32 ambient;
	
	Shader2 shader;
	Shader2 color_shader;
	LightId light;

	f32 scale;
	f32 old_scale;
	
	GFX_Cmd transition_cmd;
	Map<ShaderModuleWithPipelines, GFX_MAX_SHADERS> shader_to_module;
	Array<Pipeline, GFX_MAX_PIPELINES> pipelines;

	Array<Material, MAX_MATERIALS> materials;
	Array<GFX_PipelineState, 8> pip_states;
	Array<VArray<DrawCall>, 8> draws;
	Array<Bone, MAX_BONES> bones;
	Array<M4x4, MAX_SKIN_MATRICES> inv_matrices;
	Array<M4x4, MAX_SKIN_MATRICES> global_matrices;
	Array<M4x4, MAX_SKIN_MATRICES> skin_matrices;
	Array<Bone, MAX_RUNTIME_BONES> runtime_bones;
	Animation anim;
	Model model;

	Array<Mesh, MAX_MESHES> meshes;
	Array<Texture, MAX_TEXTURES> textures;
	Array<Font, MAX_FONTS> fonts;
	u32 texture_count;
	u32 cubemap_count;

	////////////////////////////////////////////////////////////////////////
	// Render
	V2u old_size;
	u32 cur_image;
	u32 cur_frame;

	GFX_Semaphore image_available_semaphores[GFX_MAX_IMAGES_IN_FLIGHT];
	GFX_Semaphore render_complete_semaphores[GFX_MAX_IMAGES_IN_FLIGHT];
	GFX_Fence in_flight_fences[GFX_FRAMES_IN_FLIGHT];

	GFX_Cmd render_cmds[GFX_FRAMES_IN_FLIGHT];
	GFX_Cmd upload_cmds[GFX_FRAMES_IN_FLIGHT];

	u32 z_pass_pip;
	u32 uber_pip;
	u32 ui_rect_pip;
	u32 cur_pip;
	u32 prev_pip;
	GFX_PipelineState prev_pip_state;
	GFX_Sampler sampler;

	RenderTarget2 color_target;
	RenderTarget2 resolve_target;
	RenderTarget2 depth_target;
	GFX_Sync swapchain_sync;

	Array<Vertex, MAX_DEBUG_LINES> draw_lines;
	Array<V3, KB> persistent_lines;
	Array<UI_Rect, MAX_DEBUG_LINES> draw_rects;
	
	TextureId cur_cubemap;
	
	///////////////////////////////////
	// Profiler
	GFX_Query query_pools[GFX_FRAMES_IN_FLIGHT];
	GFX_Query stats_query_pools[GFX_FRAMES_IN_FLIGHT];
	u32 stack_depth;
	u32 stack_idx[32];
	u32 inflight_query_count[GFX_FRAMES_IN_FLIGHT];
	Array<R_ProfEvent, 32> inflight_events[GFX_FRAMES_IN_FLIGHT];
	GFX_Callibration inflight_cal[GFX_FRAMES_IN_FLIGHT];

	///////////////////////////////////
	// Pending
	// QueueSPSC<FinishedGpuTask, 256> finished_gpu_queue;
	Array<Pending, 256> pending;
	Mutex pending_mutex;
	// QueueSPSC<TryStage, 256> try_stage_queue;
	// Mutex try_stage_mutex;
	Mutex texture_mutex;
	QueueSPSC<WaitingFont, 32> waiting_fonts;
	Mutex font_mutex;

	///////////////////////////////////
	// Staging
	u64 stage_buffer;
	RingBuffer stage_ring;
	GFX_Semaphore stage_semaphore;
	u64 stage_next_value;
	Mutex stage_mutex;
	Queue<R_UploadOp, 256> stage_ops;
	Futex stage_epoch;
	struct StageBatch {
		GFX_Cmd cmd;
		u64 val;
		u64 ring_end;
	};
	Queue<StageBatch, GFX_FRAMES_IN_FLIGHT> in_flight;

	///////////////////////////////////
	// Buffers
	Mutex gpu_buf_mutex;
	R_Buffer gpu_vertices;
	R_Buffer gpu_indices;

	Vertex* cpu_vertices;
	GpuState* cpu_state;
	GpuMaterial* cpu_materials;
	GpuDrawCall* cpu_drawcalls;
	GpuUI_Rect* cpu_ui_rects;
	M4x4* cpu_skin_matrices;
	GpuLight* cpu_lights;
};

forward_var GlobalState* st;

GFX_Cmd r_cur_cmd();
u64 r_push_buffer(R_Buffer& buf, u64 size);
void r_stage_wait(u64 ticket);

void load_texture(TextureDesc* desc);
void load_mesh(Allocator arena, MeshDesc* desc);
TextureId make_texture_idle(TextureDesc desc);
MaterialId make_material(Material mat);
u32 make_pipeline(String name, GFX_PipelineDesc desc);
FontId make_font(FontDesc desc);
FontId make_font_idle(FontDesc desc);

void set_cubemap(TextureId cubemap);

void reload_shader(String name);
void shaders_compile(Allocator arena);
void shaders_compile_join();
void default_pip_state(GFX_PipelineState* s);
void apply_pip_state_raw(GFX_PipelineState s);
void apply_pip_state(GFX_PipelineState s);

void r_init();
void drawcall_set_mesh(GpuDrawCall& draw, Mesh mesh);
void r_end();

void draw_mesh(Mesh mesh);
void draw_mesh(MeshId mesh, MaterialId mat, V3 pos, u32 flags = 0);
void draw_mesh(MeshEnum mesh, MaterialEnum mat, V3 pos, u32 flags = 0);
void draw_mesh(MeshId mesh, Shader2 shader, u32 col, V3 pos);
void draw_mesh(MeshEnum mesh, Shader2 shader, u32 col, V3 pos);
void draw_mesh_trs(MeshId mesh, MaterialId mat, V3 pos, V4 rot, V3 scale, u32 flags = 0);
void draw_mesh_trs(MeshEnum mesh, MaterialEnum mat, V3 pos, V4 rot, V3 scale);
void draw_mesh_trs(MeshId mesh, Shader2 shader, u32 col, V3 pos, V4 rot, V3 scale, u32 flags = 0);
void draw_mesh_trs(MeshEnum mesh, Shader2 shader, u32 col, V3 pos, V4 rot, V3 scale);
void draw_thing(ThingId id);

void draw_line(V3 a, V3 b, u32 col);
void draw_grid(V3 center, u32 slices, f32 spacing, u32 col);
void draw_cuboid(Rng3 rng, u32 col);
void draw_rect(Rng2 rect, u32 col, f32 corner_radius = 0, f32 border_thickness = 0, f32 edge_softness = 0);
void draw_texture(Rng2 dst, Rng2 src, TextureId tex, u32 col, f32 corner_radius = 0, f32 border_thickness = 0, f32 edge_softness = 0);
void draw_texture(Rng2 rect, TextureId tex);
void draw_text(FontId font, V2 pos, String str, u32 col, u32 font_height);

void imgui_init();
void imgui_image(TextureId id, V2 pos);
void imgui_draw_rect(ImDrawList* draw, Rng2 rect, u32 col, f32 rounding = 0, ImDrawFlags flags = 0, f32 thickness = 1);
void imgui_draw_rect_filled(ImDrawList* draw, Rng2 rect, u32 col, f32 rounding = 0, ImDrawFlags flags = 0);
void imgui_draw_rect_filled_multi_color(ImDrawList* draw, Rng2 rect, u32 col_upr_left, u32 col_upr_right, u32 col_bot_right, u32 col_bot_left);
b32 imgui_color_edit(String label, u32* col, ImGuiColorEditFlags flags = 0);
u32 fuzzy_score(String q, String s);

void test();
void dev_init();
void dev_update();

MeshDesc load_obj(Allocator arena, String name);
GltfInfo2 load_gltf2(Allocator arena, String name, b32 is_glb);
Slice<MeshDesc> gltf_mesh_descs(Allocator arena, GltfInfo2 gltf);
V3 sample_v3(Sampler s, f32 time);
V4 sample_quat(Sampler s, f32 time);
void update_animation(Animation anim, Slice<Bone> bones, f32 time);
f32 animation_duration(Animation anim);

JsParser js_parse_make(Allocator arena, String str);
b32 js_is_end(JsParser& p);
u8 js_peek(JsParser& p);
void js_skip_ws(JsParser& p);
String js_parse_str(JsParser& p);
f64 js_parse_number(JsParser& p);
JsVal js_parse(JsParser& p);

b32 js_val(JsVal val, String key, JsVal* out);
b32 js_bool(JsObj obj, String key, b32* out);
b32 js_f64(JsObj obj, String key, f64* out);
b32 js_f32(JsObj obj, String key, f32* out);
b32 js_u64(JsObj obj, String key, u64* out);
b32 js_u32(JsObj obj, String key, u32* out);
b32 js_str(JsObj obj, String key, String* out);
b32 js_array(JsObj obj, String key, Slice<JsVal>* out);
b32 js_obj(JsObj obj, String key, JsObj* out);
b32 js_v3(JsObj obj, String key, V3* out);
b32 js_v4(JsObj obj, String key, V4* out);

Slice<Token> tokens_from_str(Allocator arena, String string);
Parser parser_make(Slice<Token> tokens);
Token tok_peek(Parser& p);
Token tok_prev(Parser& p);
Token tok_advance(Parser& p);
b32 tok_match(Parser& p, TokenType type);
b32 tok_match_name(Parser& p, String name);
Token tok_expect(Parser& p, TokenType type);
Token tok_expect_name(Parser& p, String name);
f32 parse_f32(Parser& p);
f32 parse_u32(Parser& p);
f32 parse_i32(Parser& p);
V3 parse_v3(Parser& p);
V4 parse_v4(Parser& p);
String write_v3(Allocator alloc, V3 v);
String write_v4(Allocator alloc, V4 v);

V2 world_to_screen(Camera2 c, V2 p, V2 screen_center);
Rng2 world_to_screen(Camera2 c, Rng2 rect, V2 screen_center);
V2 world_to_screen2(Camera2 c, V2 p, V2 screen_center);
V2 screen_to_world(Camera2 c, V2 p, V2 screen_center);
V2 screen_to_world2(Camera2 c, V2 p, V2 screen_center);
void camera_zoom_at(Camera2& camera, V2 mouse, V2 screen_center, f32 factor);
void camera_zoom_at2(Camera2& c, V2 mouse, V2 screen_center, f32 factor);
void camera_zoom_at_pow_clamp(Camera2& c, V2 mouse, V2 screen_center, f32 factor);
void camera_pan(Camera2& camera, V2 screen_delta);
void camera_pan2(Camera2& camera, V2 screen_delta);
void camera_zoom_and_pan(Camera2& c, V2 screen_center, b32 linear = false);

void watch_add(String watch_name, WatchOp op);
void watch_directory_add(String watch_name, WatchOp op, OS_WatchFlags flags = OS_WatchFlag_Modify);
void watch_update();

ThingDesc default_thing_desc();
MaterialProps default_material_props();
Thing& get_thing(ThingId id);
void push_child_thing(ThingId parent, ThingId child);
void remove_child_thing(ThingId id);

String dumb_struct(Allocator arena, Slice<MemberDefinition> members, void* ptr, EntityFlags flags = {});
void dumb_struct_load(Slice<MemberDefinition> members, void* ptr, Parser* parser);

void init();
extern "C" void update(HotReloadData* data);

b32 input_key_down(Key key);
b32 input_key_up(Key key);
b32 input_key_was_down(Key key);
b32 input_key_was_up(Key key);
b32 input_key_pressed(Key key);
b32 input_key_released(Key key);

ThingId make_thing(ThingDesc desc);
void destroy_thing(ThingId id);
void select_obj();
void save_game_state();
void load_game_state();
void make_lights(u32 count, V2 rng);
void init_game();
void update_game();

