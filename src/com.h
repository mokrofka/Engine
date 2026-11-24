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
// remove allocator hierarchy
// make infinite grid
// imgui vk backend

#include "shader_header.h"

#define IMGUI_DISABLE_OBSOLETE_FUNCTIONS
#define IM_VEC2_CLASS_EXTRA                        \
	constexpr ImVec2(const V2& f) : x(f.x), y(f.y) {} \
	operator V2() const { return {x, y}; }
#include "../vendor/imgui/imgui.h"
#include "../vendor/imgui/imgui_impl_vulkan.h"

namespace ImGui {IMGUI_API const char*   GetKeyChordName(ImGuiKeyChord key_chord);}

#define ImGuiBegin(str, ...) 						 DeferLoop(ImGui::Begin(str, null, ##__VA_ARGS__), ImGui::End())
#define ImGuiBeginChild(str, ...) 		DeferLoop(ImGui::BeginChild(str, ##__VA_ARGS__), ImGui::EndChild())
#define ImGuiBeginGroup()											DeferLoop(ImGui::BeginGroup(), ImGui::EndGroup())
#define ImGuiBeginToolTip()									DeferLoopIf(ImGui::BeginTooltip(), ImGui::EndTooltip())
#define ImGuiBeginTabBar(str)							DeferLoopIf(ImGui::BeginTabBar(str), ImGui::EndTabBar())
#define ImGuiBeginTabItem(str, ...)	DeferLoopIf(ImGui::BeginTabItem(str, null, ##__VA_ARGS__), ImGui::EndTabItem())
#define ImGuiBeginMainMenuBar()					DeferLoopIf(ImGui::BeginMainMenuBar(), ImGui::EndMainMenuBar())
#define ImGuiBeginMenuBar(str)						DeferLoopIf(ImGui::BeginMenuBar(str), ImGui::EndMenuBar())
#define ImGuiBeginMenu(str)									DeferLoopIf(ImGui::BeginMenu(str), ImGui::EndMenu())
#define ImGuiBeginPopup(str, ...)			DeferLoopIf(ImGui::BeginPopup(str, ##__VA_ARGS__), ImGui::EndPopup())
#define ImGuiTreeNode(str)										DeferLoopIf(ImGui::TreeNode(str), ImGui::TreePop())
#define ImGuiPushID(id) 												DeferLoop(ImGui::PushID(id), ImGui::PopID())
#define ImGuiPushFont(font, size) 		DeferLoop(ImGui::PushFont(font, size), ImGui::PopFont())
#define ImGuiPushClipRect(rect)   		DeferLoop(ImGui::PushClipRect(rect.min, rect.max, true), ImGui::PopClipRect())
struct _ImGuiPushClipRect {
	_ImGuiPushClipRect(Rng2 rect) {ImGui::PushClipRect(rect.min,rect.max, true);}
	~_ImGuiPushClipRect() 								{ImGui::PopClipRect();}
};
#define ImGuiPushClipRect2(rect) _ImGuiPushClipRect Glue(_Clip, __LINE__)(rect)

MakeId(OpaqueId);
MakeId(ThingId);
MakeId(LightId);
struct TextureId {u32 idx;};
struct MeshId {u32 idx;};
struct MaterialId {u32 idx;};
struct FontId {u32 idx;};

const u32 MaxThings 				= KB(1);
const u32 MaxUIRects 			= KB(1);
const u32 MaxMaterials  = 256;
const u32 MaxMeshes     = 256;
const u32 MaxTextures   = 256;
const u32 MaxCubemaps   = 16;
const u32 MaxFonts      = 16;
const u32 MaxLights     = 256;
const u32 MaxDebugLines = KB(2);
const u32 MaxSkinMatrices = 16;
const u32 MaxBones 							= 16;
const u32 MaxRuntimeBones = 16;

#define ColorWhite        u32_from_rgba(255, 255, 255, 255)
#define ColorBlack        u32_from_rgba(  0,   0,   0, 255)
#define ColorGrey         u32_from_rgba(128, 128, 128, 255)
#define ColorGreyDark     u32_from_rgba( 64,  64,  64, 255)
#define ColorGreyLight    u32_from_rgba(191, 191, 191, 255)
#define ColorGrey0        u32_from_rgba( 38,  38,  38, 255)
#define ColorGrey1        u32_from_rgba( 89,  89,  89, 255)
#define ColorGrey2        u32_from_rgba(153, 153, 153, 255)
#define ColorGrey3        u32_from_rgba(217, 217, 217, 255)

#define ColorRed          u32_from_rgba(227,  84,  59, 255)
#define ColorOrange       u32_from_rgba(242, 166,  77, 255)
#define ColorYellow       u32_from_rgba(230, 209,  89, 255)
#define ColorGreen        u32_from_rgba( 36, 204,   3, 255)
#define ColorCyan         u32_from_rgba( 89, 199, 209, 255)
#define ColorBlue         u32_from_rgba( 97, 166, 242, 255)
#define ColorPurple       u32_from_rgba(184, 140, 235, 255)
#define ColorPink         u32_from_rgba(230, 115, 166, 255)

#define ColorRedUi        u32_from_rgba( 77,  38,  38, 255)
#define ColorRedUiBright  u32_from_rgba(105,  48,  54, 255)
#define ColorGreenUi      u32_from_rgba( 77, 102,  51, 255)
#define ColorBlueUi       u32_from_rgba( 38,  77, 128, 255)
#define ColorOrangeUi     u32_from_rgba(102,  71,  38, 255)
#define ColorYellowUi     u32_from_rgba(102, 110,  51, 255)
#define ColorCyanUi       u32_from_rgba( 38, 102,  92, 255)
#define ColorPurpleUi     u32_from_rgba( 82,  48, 105, 255)

#define ColorBounds       u32_from_rgba( 97, 166, 242, 255)
#define ColorSelection    u32_from_rgba(242, 166,  77, 255)
#define ColorCollision    u32_from_rgba(219,  84,  84, 255)

// Raylib col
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

struct Timer {
	f32 interval;
	f32 acc;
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
	Gfx_Format format;
	b32 is_cube;
};

struct Texture {
	Gfx_Image image;
	Gfx_View view;
	b32 is_ready;
	ImTextureID imgui_id;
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
	Gfx_PipelineState state;
	VArray<DrawCall> draws;
};

struct ShaderModuleWithPipelines {
	Gfx_Shader shd;
	Array<Gfx_Pipeline, 4> pipelines;
};

// typedef u32 AttachUsage;
// enum {
// 	AttachUsage_Color = 1<<0,
// 	AttachUsage_Depth = 1<<1,
// 	AttachUsage_Resolve = 1<<2,
// 	AttachUsage_Sampled = 1<<3,
// };

// struct AttachmentDesc {
// 	Gfx_Format fmt;
// 	u32 samples;
// 	// AttachUsage usage;
// };

struct Attachment {
	Gfx_Image image;
	Gfx_View view;
	Gfx_View sampled;
};

struct RenderTargetDesc {
	V2u size;
	b32 color;
	b32 coolor_sample;
	b32 depth;
	b32 depth_sample;
	u32 samples;
};

struct RenderTarget {
	RenderTargetDesc desc;
	Attachment color;
	Attachment resolve;
	Attachment depth;
};

struct RenderPassDesc {
	RenderTarget* target;
	Gfx_LoadOp color_load;
	Gfx_StoreOp color_store;
	V4 color_clear;
	Gfx_LoadOp depth_load;
	Gfx_StoreOp depth_store;
	f32 depth_clear;
	b32 only_depth;
};

enum PushToGpuType {
	PushToGpuType_Texture,
	PushToGpuType_Mesh,
};

struct FinishedGpuTask {
	PushToGpuType type;
	TextureId texture_id;
	MeshId mesh_id;
	Gfx_Mesh mesh;
	Texture texture;
	u64 counter;
};

struct TryStage {
	MeshDesc desc;
	u32 vert_buf_off;
	u32 index_buf_off;
	u32 vert_base;
	u32 index_base;
	MeshId id;
};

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
	ImGuiWindowFlags flags;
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

struct DebugWindow {
	V2 pos;
	V2 size;
	b32 toggle_fullscreen;
	b32 fullscreen;
	b32 open;
	ImGuiWindowFlags flags;
};

enum ProfTabActive {
	ProfileTabActive_Root,
	ProfileTabActive_Frames,
	ProfileTabActive_Time,
	ProfileTabActive_LaunchTime,
	ProfileTabActive_Memory,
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

struct ImGuiImage {
	ImTextureRef h;
	b32 loaded;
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

struct ThingList {
	ThingId first;
	ThingId last;
};

#define FIELD
#define UI_FIELD
#define PUSH_FIELD
Introspect struct Thing {
	ThingId parent;
	ThingId next;
	ThingId prev;
	ThingId first;
	ThingId last;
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

struct Shader {
	u32 pip;
	ShaderType type;
};

struct GlobalState {
	Arena arena;
	Arena frame_arena;
	Alloc gpa;
	b32 hotreload;
	M4x4 view;
	M4x4 proj;
	M4x4 view_proj;
	M4x4 inv_view;
	M4x4 inv_proj;
	M4x4 inv_view_proj;
	V4 ambient_color;
	u32 fps;
	
	Gfx_State gfx;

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

	Map<TextureId, MaxTextures> texture_id_from_str;
	Map<MeshId, MaxMeshes> mesh_id_from_str;
	Map<MaterialId, MaxMaterials> material_id_from_str;
	Array<String, MaxTextures> str_from_texture_id;
	Array<String, MaxMeshes> str_from_mesh_id;
	Array<String, MaxMaterials> str_from_material_id;

	struct ShaderCompile {
		OS_Handle pid;
		String name;
	};
	Slice<ShaderCompile> shaders_compile;

	Array<WatchFile, 8> watches;
	Array<WatchDirectory, 8> watch_directories;

	struct {
		DebugWindow win;
		Camera2 root_cam;
		Camera2 frames_cam;
		Camera2 launch_cam;
		Camera2 mem_cam;
		ProfTabActive active_tab;
		ProfColors colors;
	} prof_win;
	DebugWindow game_win;
	b32 imgui_demo_open;
	
	Array<WindowDef, 8> windows;
	b32 open_palette;
	b32 show_dear_demo;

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
	BitArray<256> prev_input;
	BitArray<256> cur_input;

	u32 things_count;
	PoolGen<Thing, MaxThings, ThingId> things;
	u32 lights_count;
	PoolGen<Light, MaxLights, LightId> lights;
	
	i32 add_lights_count;
	f32 ambient;
	
	Shader shader;
	Shader color_shader;
	LightId light;

	f32 scale;
	f32 old_scale;
	
	Map<ShaderModuleWithPipelines, Gfx_MaxShaders> shader_to_module;
	Array<Material, MaxMaterials> materials;
	Array<Gfx_PipelineState, 8> pip_states;
	Array<VArray<DrawCall>, 8> draws;
	Array<Bone, MaxBones> bones;
	Array<M4x4, MaxSkinMatrices> inv_matrices;
	Array<M4x4, MaxSkinMatrices> global_matrices;
	Array<M4x4, MaxSkinMatrices> skin_matrices;
	Array<Bone, MaxRuntimeBones> runtime_bones;
	Animation anim;
	Model model;

	Array<Gfx_Mesh, MaxMeshes> meshes;
	Array<Texture, MaxTextures> textures;
	Array<Font, MaxFonts> fonts;

	Gfx_Pipeline z_pass_pip;
	Gfx_Pipeline uber_pip;
	Gfx_Pipeline ui_rect_pip;
	Gfx_Pipeline cur_pip;
	Gfx_Pipeline prev_pip;
	Gfx_PipelineState prev_pip_state;
	Gfx_Sampler sampler;

	RenderTarget world_rt;

	Array<Vertex, MaxDebugLines> draw_lines;
	Array<V3, KB(1)> persistent_lines;
	Array<UI_Rect, MaxDebugLines> draw_rects;

	QueueSPSC<FinishedGpuTask, 256> finished_gpu_queue;
	Mutex finished_gpu_mutex;
	QueueSPSC<TryStage, 256> try_stage_queue;
	Mutex try_stage_mutex;
	Mutex texture_mutex;
	QueueSPSC<WaitingFont, 32> waiting_fonts;
	Mutex font_mutex;

	TextureId cur_cubemap;

	Gfx_Buffer cpu_drawcall_buf;
	Gfx_Buffer gpu_vert_buf;
	Gfx_Buffer gpu_index_buf;

	Vertex* cpu_vertices;
	GpuState* gpu_state;
	u32* gpu_entities_indices;
	GpuMaterial* gpu_materials;
	GpuDrawCall* gpu_drawcalls;
	u32* gpu_software_render;
	GpuUI_Rect* gpu_ui_rects;
	M4x4* gpu_skin_matrices;
	GpuLight* gpu_lights;
};

forward_var GlobalState* st;

Attachment make_attachment(V2u size, Gfx_Format fmt, u32 samples, b32 sampled);
void destroy_attachment(Attachment& attachment);
RenderTarget make_render_target(RenderTargetDesc desc);
void destroy_render_target(RenderTarget rt);
void resize_render_target(RenderTarget& rt);
void begin_render_pass(RenderPassDesc p);

TextureDesc load_texture(String name);
TextureDesc load_cubemap(String dir);
MeshDesc load_mesh(Allocator arena, String name);
TextureId make_texture(TextureDesc desc);
TextureId make_texture_idle(TextureDesc desc);
MeshId make_mesh(MeshDesc desc);
MeshId try_make_mesh(MeshDesc desc);
MeshId make_mesh_idle(MeshDesc desc);
MaterialId make_material(Material mat);
Gfx_Pipeline make_pipeline(String name, Gfx_PipelineDesc desc);
FontId make_font(FontDesc desc);
FontId make_font_idle(FontDesc desc);

u32 texture_descriptor_idx(TextureId id);
void set_cubemap(TextureId cubemap);

void update_mesh(MeshId mesh, MeshDesc desc);

void reload_shader(String name);
void shaders_compile(Allocator arena);
void shaders_compile_join();
void default_pip_state(Gfx_PipelineState* s);
void apply_pip_state_raw(Gfx_PipelineState s);
void apply_pip_state(Gfx_PipelineState s);

void r_init();
void r_shutdown();
void drawcall_set_mesh(GpuDrawCall& draw, Gfx_Mesh mesh);
void r_end();

void draw_mesh(MeshId mesh, MaterialId mat, V3 pos, u32 flags = 0);
void draw_mesh(MeshEnum mesh, MaterialEnum mat, V3 pos, u32 flags = 0);
void draw_mesh(MeshId mesh, Shader shader, u32 col, V3 pos);
void draw_mesh(MeshEnum mesh, Shader shader, u32 col, V3 pos);
void draw_mesh_trs(MeshId mesh, MaterialId mat, V3 pos, V4 rot, V3 scale, u32 flags = 0);
void draw_mesh_trs(MeshEnum mesh, MaterialEnum mat, V3 pos, V4 rot, V3 scale);
void draw_mesh_trs(MeshId mesh, Shader shader, u32 col, V3 pos, V4 rot, V3 scale, u32 flags = 0);
void draw_mesh_trs(MeshEnum mesh, Shader shader, u32 col, V3 pos, V4 rot, V3 scale);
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
void imgui_draw_line(ImDrawList* draw, V2 p0, V2 p1, u32 col, f32 thickness = 1);
void imgui_draw_text(ImDrawList* draw, V2 pos, u32 col, String fmt, ...);
void imgui_draw_text(ImDrawList* draw, f32 font_size, V2 pos, u32 col, String fmt, ...);
void imgui_text(String fmt, ...);
V2 imgui_calc_text_size(String str);
b32 imgui_color_edit(String label, u32* col, ImGuiColorEditFlags flags = 0);
u32 fuzzy_score(String q, String s);

void test();
f64 tsc_to_ms(u64 tsc);
u32 time_on_interval_steps(f64 time, f32 delta, f32 interval, f32 offset);
f64 time_next_interval(f64 time, f32 interval, f32 offset);
f64 time_prev_interval(f64 time, f32 interval, f32 offset);
b32 time_on_time(f64 time, f64 timestamp, f64 dt);
b32 time_on_between_interval(f64 time, f32 interval, f32 offset);
f32 time_percent(f64 time, f64 start, f64 duration);
f32 time_lerp_delta(f32 current, f32 target, f32 rate, f32 delta);
b32 time_on_frame_interval(u32 frame, u32 n, u32 offset);
f64 time_saw_wave(f64 time, f32 interval, f32 offset);
f32 time_sine_wave(f64 time, f32 period);
f32 time_smooth_wave(f64 time, f32 period);
f32 time_triangle_wave(f64 time, f32 period);
b32 time_pulse_wave(f64 time, f32 period, f32 duration, f32 offset);
u32 time_frame(f64 time, f32 frame_duration, u32 frame_count);
b32 time_elapsed(f64 time, f32 start, f32 duration);
b32 time_between(f64 time, f32 start, f32 end);
b32 time_on_interval(f32 interval, f32 offset = 0);
b32 time_on_between_interval(f32 interval, f32 offset = 0);
f64 time_since(f64 timestamp);
f64 time_until(f64 timestamp);

void debug_window_apply_state(DebugWindow& win);
void debug_window_track_state(DebugWindow& win);
void debug_window_toggle_fullscreen(DebugWindow& win);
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
void push_child_thing(ThingId parent, ThingId id);

String dumb_struct(Allocator arena, Slice<MemberDefinition> members, void* ptr, EntityFlags flags = {});
void dumb_struct_load(Slice<MemberDefinition> members, void* ptr, Parser* parser);

void init();
shared_function void com(HotReloadData* data);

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

