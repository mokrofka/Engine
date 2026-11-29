#include "com.h"

#include "gfx.cpp"
#include "meta.cpp"

#include "generated.h"

global_var GlobalState* st;

u64 r_push_buffer(R_Buffer& buf, u64 size) {
	u64 res = offset_push(buf.pos, size) + buf.buf;
	Assert(buf.pos < buf.size);
	return res;
}

Attachment make_attachment(V2u size, Gfx_Format fmt, u32 samples, b32 sampled) {
	Attachment res = {};
	res.image = gfx_make_image({
		.format  = fmt,
		.samples = samples,
		.width   = size.x,
		.height  = size.y,
	});
	res.view = gfx_make_view({res.image});
	if(sampled) {
		res.sampled = gfx_make_view({res.image});
	}
	return res;
}
void destroy_attachment(Attachment& a) {
	gfx_destroy_view(a.view);
	gfx_destroy_image(a.image);
	if(a.sampled.idx) {
		gfx_destroy_view(a.sampled);
	}
}
RenderTarget make_render_target(RenderTargetDesc desc) {
	_DefSet(desc.samples, Gfx_DefaultSampleCount);
	RenderTarget res = {.desc = desc};
	if(desc.color) {
		res.color = make_attachment(res.desc.size, st->gfx.swapchain.format, desc.samples, false);
	}
	if(desc.samples > 1) {
		res.resolve = make_attachment(res.desc.size, st->gfx.swapchain.format, 1, false);
	}
	if(desc.depth) {
		res.depth = make_attachment(res.desc.size, Gfx_Format_DepthStencil, desc.samples, false);
	}
	return res;
}
void destroy_render_target(RenderTarget rt) {
	if(rt.color.image.idx) {
		destroy_attachment(rt.color);
	}
	if(rt.resolve.image.idx) {
		destroy_attachment(rt.resolve);
	}
	if(rt.depth.image.idx) {
		destroy_attachment(rt.depth);
	}
}
void resize_render_target(RenderTarget& rt) {
	destroy_render_target(rt);
	rt = make_render_target(rt.desc);
}
void begin_render_pass(RenderPassDesc p) {
	Gfx_Pass pass = {
		.depth_stencil = p.target->depth.view,
		.color_load = p.color_load,
		.color_store = p.color_store,
		.depth_load = p.depth_load,
		.depth_store = p.depth_store,
		.color_clear = p.color_clear,
		.depth_clear = p.depth_clear,
	};
	if(!p.only_depth) {
		pass.color = {p.target->color.view};
		pass.resolve = {p.target->resolve.view};
	}
	gfx_begin_pass(pass);
}

TextureDesc load_texture(String name) {
	Scratch scratch;
	u32 required_channel_count = 4;
	u32 channel_count;
	String path = strf(scratch, "%s/%s", st->textures_dir, name);
	Slice buf = os_file_path_read_all(scratch, path);
	TextureDesc res = {};
	res.data = stbi_load_from_memory(buf.data, buf.count, (i32*)&res.width, (i32*)&res.height, (i32*)&channel_count, required_channel_count);
	Assert(res.data);
	return res;
}

TextureDesc load_cubemap(String dir) {
	Scratch scratch;
	String sides[] = {
		"right", "left",
		"top", "bottom",
		"front", "back",
	};
	TextureDesc cube = {};
	LoopArray (i, sides) {
		String name = strf(scratch, "%s/%s%s", dir, sides[i], S(".png"));
		TextureDesc tex = load_texture(name);
		cube.cube[i] = tex.data;
		cube.width = tex.width;
		cube.height = tex.height;
	}
	return cube;
}

MeshDesc load_mesh(Allocator arena, String name) {
	Scratch scratch(arena);
	String format = str_skip_last_dot(name);
	MeshDesc res = {};
	if(str_match(format, "glb")) {
		res = gltf_mesh_descs(arena, load_gltf2(arena, name, true))[0];
	} else if(str_match(format, "gltf")) {
		res = gltf_mesh_descs(arena, load_gltf2(arena, name, false))[0];
	} else if(str_match(format, "obj")) {
		res = load_obj(arena, name);
	} else {
		InvalidPath;
	}
	return res;
}

TextureId make_texture(TextureDesc desc) {
	ProfFunc;
	Scratch scratch;
	var& g = *st;
	_DefSet(desc.format, Gfx_Format_RGBA8);
	Texture dum = desc.is_cube ? g.textures[g.textures_ids[Texture_DummyCubeMap].idx] : g.textures[g.textures_ids[Texture_Dummy].idx];
	TextureId res = {array_push(g.textures, dum)};
	struct Ctx {
		TextureId id;
		TextureDesc desc;
	};
	var f = [](void* c) {
		Scratch scratch;
		var& g = *st;
		var& ctx = *(Ctx*)c;
		var desc = ctx.desc;
		var res = ctx.id;
		if(desc.name.size) {
			TextureDesc loaded = desc.is_cube ? load_cubemap(desc.name) : load_texture(desc.name);
			desc.width = loaded.width;
			desc.height = loaded.height;
			ArrayCopy(desc.cube, loaded.cube);
		}
		u32 count = desc.is_cube ? 6 : 1;
		var data = push_slice(scratch, Slice<u8>, count);
		Loop(i, count) data[i] = {desc.cube[i], desc.width * desc.height * gfx_format_bytesize(desc.format)};
		os_mutex_lock(g.texture_mutex);
		Gfx_Image image = gfx_make_image({
			.type = desc.is_cube ? Gfx_ImageType_Cube : Gfx_ImageType_2D,
			.width = desc.width,
			.height = desc.height,
			.format = desc.format,
			.mipmaps = true,
		});
		Gfx_View view = gfx_make_view({image});
		os_mutex_unlock(g.texture_mutex);
		Gfx_UploadOp ops[] = {{.img = image, data}};
		u64 ticket = gfx_upload(slice(ops));
		LockScope(g.pending_mutex);
		array_push(g.pending, {
			.type = PendingType_Texture,
			.ticket = ticket,
			.texture_id = res,
			.texture = {image, view},
		});
	};
	// var& ctx = thread_push_ctx(Ctx);
	Ctx ctx = {};
	ctx = {res, desc};
	if(desc.name.size) {
		// thread_push({&ctx, f, TaskPriority_Low});
		thread_push(0, TaskPriority_Low, [=]() mutable { f(&ctx);});
	} else if(desc.data) {
		f(&ctx);
	}
	return res;
}

TextureId make_texture_idle(TextureDesc desc) {
	Scratch scratch;
	var& g = *st;
	_DefSet(desc.format, Gfx_Format_RGBA8);
	Gfx_ImageDesc img_desc = {
		.type = desc.is_cube ? Gfx_ImageType_Cube : Gfx_ImageType_2D,
		.width = desc.width,
		.height = desc.height,
		.format = desc.format,
		.mipmaps = true,
	};
	Texture tex = {
		.image = gfx_make_image(img_desc),
		.view = gfx_make_view({tex.image}),
	};
	u32 count = desc.is_cube ? 6 : 1;
	var data = push_slice(scratch, Slice<u8>, count);
	Loop(i, count) data[i] = {desc.cube[i], desc.width * desc.height * gfx_format_bytesize(desc.format)};
	Gfx_UploadOp ops[] = {{.img = tex.image, data}};
	gfx_wait(gfx_upload(slice(ops)));
	TextureId res = {array_push(g.textures, tex)};
	return res;
}

MeshId make_mesh(MeshDesc desc) {
	ProfFunc;
	Scratch scratch;
	var& g = *st;
	if(desc.name.size) {
		desc = load_mesh(scratch, desc.name);
	}
	u32 vert_dst = r_push_buffer(g.gpu_vertices, slice_size(desc.vertices));
	u32 base_vert = (vert_dst - g.gpu_vertices.buf) / sizeof(Vertex);
	u32 index_dst	= 0;
	u32 base_index = 0;
	if(desc.indices.count) {
		index_dst = r_push_buffer(g.gpu_indices, slice_size(desc.indices));
		base_index = (index_dst - g.gpu_indices.buf) / sizeof(u32);
	}
	Slice<u8> vert[] = {slice_to_bytes(desc.vertices)};
	Slice<u8> index[] = {slice_to_bytes(desc.indices)};
	Gfx_UploadOp ops[] = {
		{.dst = vert_dst, .src = slice(vert)},
		{.dst = index_dst, .src = slice(index)}
	};
	u64 ticket = gfx_upload(slice(ops));
	LockScope(g.pending_mutex);
	MeshId res = {};
	if(desc.dummy) {
		Gfx_Mesh mesh = {
			.base_vert = base_vert,
			.vert_count = u32(desc.vertices.count),
			.base_index = base_index,
			.index_count = u32(desc.indices.count),
		};
		res = {array_push(g.meshes, mesh)};
		gfx_wait(ticket);
	} else {
		res = {array_push(g.meshes, g.meshes[g.meshes_ids[Mesh_Dummy].idx])};
		array_push(g.pending, {
			.type = PendingType_Mesh,
			.ticket = ticket,
			.mesh_id = res,
			.mesh = {
				.base_vert = base_vert,
				.vert_count = u32(desc.vertices.count),
				.base_index = base_index,
				.index_count = u32(desc.indices.count),
				.aabb = desc.aabb,
			}
		});
	}
	return res;
}

MaterialId make_material(Material mat) {
	var& g = *st;
	if(!mat.base_color.idx) {
		mat.base_color = g.textures_ids[Texture_Dummy];
	}
	MaterialId res = MaterialId(array_push(g.materials, mat));
	return res;
}

Gfx_Pipeline make_pipeline(String name, Gfx_PipelineDesc desc) {
	ProfFunc;
	Scratch scratch;
	var& g = *st;
	ShaderModuleWithPipelines* module = map_get_ptr(g.shader_to_module, hash(name));
	Gfx_Shader shd = {};
	if(!module) {
		Slice code = os_file_path_read_all(scratch, strf(scratch, "%s/%s.spv", st->shader_compiled_dir, name));
		ProfBlock("make shader");
		shd = gfx_make_shader(code);
		module = map_set(g.shader_to_module, hash(name), {.shd = shd});
	} else shd = module->shd;
	desc.shader = shd;
	Gfx_Pipeline pip = gfx_make_pipeline(desc);
	array_push(module->pipelines, pip);
	return pip;
}

FontId make_font(FontDesc desc) {
	Scratch scratch;
	var& g = *st;
	FontId res = {array_push(g.fonts, g.fonts[g.fonts_ids[Font_Dummy].idx])};
	struct Ctx {
		FontDesc desc;
		FontId font_id;
	};
	// var& ctx = thread_push_ctx(Ctx);
	Ctx ctx = {};
	ctx = {
		.desc = desc,
		.font_id = res,
	};
	thread_push({}, {}, [=]() {
	// thread_push(&ctx, [](void* in) {
		Scratch scratch;
		// Ctx& ctx = *(Ctx*)in;
		var& g = *st;
		String path = strf(scratch, "%s/%s", st->fonts_dir, ctx.desc.name);
		Slice data = os_file_path_read_all(scratch, path);
		stbtt_bakedchar characters_info[96];
		u32 font_height = ctx.desc.font_height;
		u32 pixels_size = 96 * Square(font_height);
		u32 dim = Sqrt(pixels_size);
		u32 width = round_up(dim, font_height);
		u32 height = round_up(dim, font_height);
		u8* pixels = push_buffer(scratch, width*height);
		stbtt_BakeFontBitmap(data.data, 0, font_height, pixels, width, height, 32, 96, characters_info);
		TextureId texture_id = make_texture({.width = width, .height = height, .data = pixels, .format = Gfx_Format_R8});
		Font font = {.font_height = font_height, .texture = texture_id};
		LoopArray(i, font.glyphs) {
			stbtt_bakedchar bakedchar = characters_info[i];
			font.glyphs[i] = {
				.rect.x0 = bakedchar.x0,
				.rect.y0 = bakedchar.y0,
				.rect.x1 = bakedchar.x1,
				.rect.y1 = bakedchar.y1,
				.xoff = bakedchar.xoff,
				.yoff = bakedchar.yoff,
				.xadvance = bakedchar.xadvance,
			};
		}
		LockScope(g.font_mutex);
		queue_push(g.waiting_fonts, {
			.id = ctx.font_id,
			.font = font,
		});
	});
	return res;
}

FontId make_font_idle(FontDesc desc) {
	Scratch scratch;
	var& g = *st;
	String path = strf(scratch, "%s/%s", st->fonts_dir, desc.name);
	Slice data = os_file_path_read_all(scratch, path);
	stbtt_bakedchar characters_info[96];
	u32 font_height = desc.font_height;
	u32 pixels_size = 96 * Square(font_height);
	u32 dim = Sqrt(pixels_size);
	u32 width = round_up(dim, font_height);
	u32 height = round_up(dim, font_height);
	u8* pixels = push_buffer(g.arena, width*height);
	stbtt_BakeFontBitmap(data.data, 0, font_height, pixels, width, height, 32, 96, characters_info);
	TextureId texture_id = make_texture_idle({.width = width, .height = height, .data = pixels, .format = Gfx_Format_R8});
	Font font = {.font_height = font_height, .texture = texture_id};
	LoopArray (i, font.glyphs) {
		stbtt_bakedchar bakedchar = characters_info[i];
		font.glyphs[i] = {
			.rect.x0 = bakedchar.x0,
			.rect.y0 = bakedchar.y0,
			.rect.x1 = bakedchar.x1,
			.rect.y1 = bakedchar.y1,
			.xoff = bakedchar.xoff,
			.yoff = bakedchar.yoff,
			.xadvance = bakedchar.xadvance,
		};
	}
	FontId res = {array_push(g.fonts, font)};
	return res;
}

u32 texture_descriptor_idx(TextureId id) {
	var& g = *st;
	u32 res = g.textures[id.idx].view.idx;
	return res;
}

void set_cubemap(TextureId cubemap) {
	var& g = *st;
	g.cur_cubemap = cubemap;
}

void update_mesh(MeshId mesh, MeshDesc desc) {
}

void reload_shader(String name) {
	Scratch scratch;
	var& g = *st;
	Info("reload '%s' shader", name);
	ShaderModuleWithPipelines module; AssertOk(map_get(g.shader_to_module, hash(name), &module));
	Slice code = os_file_path_read_all(scratch, strf(scratch, "%s/%s.spv", st->shader_compiled_dir, name));
	gfx_update_shader(module.shd, code);
	Loop(i, module.pipelines.count) {
		Gfx_Pipeline pip = module.pipelines[i];
		gfx_update_pipeline(pip, gfx_query_pipeline_desc(pip));
	}
}

void shaders_compile(Allocator arena) {
	Scratch scratch(arena);
	String cur_dir = os_cur_directory();
	String shader_dir = st->shader_dir;
	String compiled_shader_dir = st->shader_compiled_dir;
	String saved_time_stamps = strf(scratch, "%s/%s", cur_dir, S("saved_time_stamps_for_shad"));
	if(!os_directory_path_exist(shader_dir)) {
		os_directory_make(shader_dir);
	}
	if(!os_directory_path_exist(compiled_shader_dir)) {
		os_directory_make(compiled_shader_dir);
	}
	String com_path = strf(scratch, "%s/%s", shader_dir, S("com.slang"));
	String lib_path = strf(scratch, "%s/%s", shader_dir, S("lib.slang"));
	String header_path = strf(scratch, "%s/../src/shader_header.h", os_cur_directory());
	u64 com_modified = os_file_path_mtime(com_path);
	u64 lib_modified = os_file_path_mtime(lib_path);
	u64 header_modified = os_file_path_mtime(header_path);
	FileProperties time_stamp_file_props = os_file_path_properties(saved_time_stamps);

	///////////////////////////////////
	// Recompile?
	struct FileData {
		u64 com_modified;
		u64 lib_modified;
		u64 header_modified;
	};
	b32 recompile = false;
	if(time_stamp_file_props.size == 0) {
		recompile = true;
	} else {
		Slice buf = os_file_path_read_all(scratch, saved_time_stamps);
		FileData* data = (FileData*)buf.data;
		if(com_modified != data->com_modified || lib_modified != data->lib_modified || header_modified != data->header_modified) {
			recompile = true;
		}
	}
	if(recompile) {
		FileData data = {
			.com_modified = com_modified,
			.lib_modified = lib_modified,
			.header_modified = header_modified,
		};
		os_file_path_write_all(saved_time_stamps, slice_struct_to_bytes(&data));
	}

	///////////////////////////////////
	// Which files recompile?
	struct File {
		String file_path;
		String compiled_file_path;
		String shader_name;
	};
	var files = array_make<File>(scratch);
	Slice infos = os_file_iter_directory(scratch, shader_dir, OS_FileIterFlag_SkipFolders);
	Loop(i, infos.count) {
		String name = infos[i].name;
		String file_path = strf(scratch, "%s/%s", shader_dir, name);
		String shader_name = str_chop_last_dot(name);
		String compiled_file_path = strf(scratch, "%s/%s.spv", compiled_shader_dir, shader_name);
		if(str_match(name, "com.slang") || str_match(name, "lib.slang")) {
			continue;
		}
		FileProperties compiled_props = os_file_path_properties(compiled_file_path);
		if(infos[i].props.modified != compiled_props.modified || recompile) {
			File f = {
				.file_path = file_path,
				.compiled_file_path = compiled_file_path,
				.shader_name = shader_name,
			};
			array_push(files, f);
		}
	}

	///////////////////////////////////
	// Compilation
	var& g = *st;
	g.shaders_compile = push_slice(arena, GlobalState::ShaderCompile, files.count);
	Loop(i, files.count) {
		var& f = files[i];
		String args[] = {S("slangc"), f.file_path, S("-target"), S("spirv"), S("-O0"), S("-g3"), S("-o"), f.compiled_file_path};
		// String args[] = {S("slangc"), f.file_path, S("-target"), S("spirv"), S("-o"), f.compiled_file_path};
		g.shaders_compile[i] = {
			.pid = os_process_make(slice(args)),
			.name = f.shader_name,
		};
		Debug("%s", f.file_path);
	}
}

void shaders_compile_join() {
	Scratch scratch;
	var& g = *st;
	Loop(i, g.shaders_compile.count) {
		var s = g.shaders_compile[i];
		os_process_join(s.pid);
		String shader_file_path = strf(scratch, "%s/%s.slang", st->shader_dir, s.name);
		String compiled_file_path = strf(scratch, "%s/%s.spv", st->shader_compiled_dir, s.name);
		os_file_path_copy_mtime(shader_file_path, compiled_file_path);
	}
}

void bind_pipeline(Gfx_Pipeline pip) {
	var& g = *st;
	g.cur_pip = pip;
	gfx_bind_pipeline(pip);
}

void default_pip_state(Gfx_PipelineState* s) {
	_DefSet(s->primitive_type, Gfx_PrimitiveType_Triangle);
	_DefSet(s->cull_mode, Gfx_CullMode_None);
	_DefSet(s->face_winding, Gfx_FaceWinding_CCW);
	_DefSet(s->depth.compare, Gfx_CompareOp_Always);
	_DefSet(s->blend.write_mask, Gfx_ColorMask_RGBA);
	_DefSet(s->blend.op_rgb, Gfx_BlendOp_Add);
	_DefSet(s->blend.op_alpha, Gfx_BlendOp_Add);
	_DefSet(s->sample_count, Gfx_DefaultSampleCount);
}

void apply_pip_state_raw(Gfx_PipelineState s) {
	gfx_apply_primitive_type(s.primitive_type);
	gfx_apply_cull_mode(s.cull_mode);
	gfx_apply_face_winding(s.face_winding);
	gfx_apply_depth_test(s.depth.test_disable);
	gfx_apply_depth_write(s.depth.write_enabled);
	gfx_apply_depth_compare(s.depth.compare);
	gfx_apply_color_blend_enable(s.blend.enabled);
	if(s.blend.enabled) {
		gfx_apply_color_blend_equation(s.blend);
	}
	gfx_apply_color_blend_mask(s.blend);
	gfx_apply_sample(s.sample_count);
	gfx_apply_sample_mask(s.sample_count, U32_MAX);
	gfx_apply_alpha_to_coverage(false);
}

void apply_pip_state(Gfx_PipelineState s) {
	var& g = *st;
	default_pip_state(&s);
	if(g.cur_pip.idx != g.prev_pip.idx) {
		g.prev_pip = g.cur_pip;
		apply_pip_state_raw(s);
	} else {
		var& prev = g.prev_pip_state;
		if(s.primitive_type != prev.primitive_type) {
			gfx_apply_primitive_type(s.primitive_type);
		}
		if(s.cull_mode != prev.cull_mode) {
			gfx_apply_cull_mode(s.cull_mode);
		}
		if(s.face_winding != prev.face_winding) {
			gfx_apply_face_winding(s.face_winding);
		}
		if(s.depth.test_disable != prev.depth.test_disable) {
			gfx_apply_depth_test(s.depth.test_disable);
		}
		if(s.depth.write_enabled != prev.depth.write_enabled) {
			gfx_apply_depth_write(s.depth.write_enabled);
		}
		if(s.depth.compare != prev.depth.compare) {
			gfx_apply_depth_compare(s.depth.compare);
		}
		if(s.blend.enabled != prev.blend.enabled) {
			gfx_apply_color_blend_enable(s.blend.enabled);
		}
		if(s.blend.enabled) {
			Gfx_BlendState b = s.blend;
			Gfx_BlendState pb = prev.blend;
			if(b.src_factor_rgb != pb.src_factor_rgb || b.dst_factor_rgb != pb.dst_factor_rgb || b.op_rgb != pb.op_rgb ||
						b.src_factor_alpha != pb.src_factor_alpha || b.dst_factor_alpha != pb.dst_factor_alpha || b.op_alpha != pb.op_alpha)
			{
				gfx_apply_color_blend_equation(s.blend);
			}
		}
		if(s.blend.write_mask != prev.blend.write_mask) {
			gfx_apply_color_blend_mask(s.blend);
		}
		if(s.sample_count != prev.sample_count) {
			gfx_apply_sample(s.sample_count);
		}
	}
	g.prev_pip_state = s;
}

void r_init() {
	ProfFunc;
	Scratch scratch;
	var& g = *st;
	g.scale = 1;
	gfx_init();
	
	///////////////////////////////////
	// Descriptors
	{
		ProfBlock("descriptors");
		gfx_make_bind({.type = Gfx_BindType_Image, .binding = Bindings::Textures, .count = Gfx_MaxImages});
		gfx_make_bind({.type = Gfx_BindType_Sampler, .binding = Bindings::Samplers, .count = Gfx_MaxSamplers});
		gfx_make_bind({.type = Gfx_BindType_Image, .binding = Bindings::CubeTextures, .count = Gfx_MaxCubeViews});
		g.gpu_vertices.size = MB(128);
		g.gpu_indices.size = MB(64);
		Gfx_BufferDesc buffers[] = {
			{
				.binding = Bindings::Vertices,
				.size = g.gpu_vertices.size,
				.gpu = true,
				.out_buf = &g.gpu_vertices.buf,
				.no_double = true,
			},
			{
				.binding = Bindings::Indices,
				.size = g.gpu_indices.size,
				.gpu = true,
				.out_buf = &g.gpu_indices.buf,
				.no_double = true,
			},
			{
				.binding = Bindings::CpuVertices,
				.size = MB(1),
				.out_buf = &g.cpu_vertices,
			},
			{
				.binding = Bindings::State,
				.size = sizeof(GpuState),
				.out_buf = &g.cpu_state,
			},
			{
				.binding = Bindings::Materials,
				.size = sizeof(GpuMaterial) * MaxMaterials,
				.out_buf = &g.cpu_materials,
			},
			{
				.binding = Bindings::DrawCtx,
				.size = sizeof(GpuDrawCall) * MaxThings,
				.out_buf = &g.cpu_drawcalls,
			},
			// {
			// 	.binding = Bindings::SoftwareRender,
			// 	.size = os_screen_size().x * os_screen_size().y * sizeof(u32),
			// 	.out_cpu_ptr = (void**)&g.gpu_software_render,
			// },
			{
				.binding = Bindings::UI_RectBinding,
				.size = sizeof(UI_Rect) * MaxUIRects,
				.out_buf = &g.cpu_ui_rects,
			},
			{
				.binding = Bindings::SkinMatrices,
				.size = sizeof(M4x4) * MaxSkinMatrices,
				.out_buf = &g.cpu_skin_matrices,
			},
			{
				.binding = Bindings::Lights,
				.size = sizeof(GpuLight) * MaxLights,
				.out_buf = &g.cpu_lights,
			},
		};
		gfx_make_binding_buffers(slice(buffers));
		gfx_flush_descriptors();
		// g.gpu_state->p = st->gfx.cpu_buf_address;
	}

	{
		ProfBlock("render targers");
		g.world_rt = make_render_target({.color = true, .depth = true, .size = os_win_size()});
	}
	g.sampler = gfx_make_sampler({});

	// Dummy
	{
		ProfBlock("making dummy");
		TextureDesc dum = load_texture("dummy.png");
		g.textures_ids[Texture_Dummy] = make_texture_idle(dum);
		TextureDesc cube = {
			.width = dum.width,
			.height = dum.width,
			.is_cube = true,
		};
		Loop(i, 6) cube.cube[i] = dum.data;
		g.textures_ids[Texture_DummyCubeMap] = make_texture_idle(cube);
		var cpu_state = (GpuState*)(st->gfx.cpu_mapped + g.cpu_state);
		cpu_state->cubemap = texture_descriptor_idx(g.textures_ids[Texture_DummyCubeMap]);
		g.meshes_ids[Mesh_Dummy] = make_mesh({.name = "dummy.glb", .dummy = true});
		g.fonts_ids[Font_Dummy] = make_font_idle({"Roboto-Bold.ttf", 32});
	}
	
	array_push(g.materials, {});

	// Shaders
	{
		ProfBlock("Waiting for compiling shaders");
		shaders_compile_join();
	}
	{
		ProfBlock("load shaders");
		g.uber_pip = make_pipeline("uber", {});
		g.z_pass_pip = make_pipeline("uber", {.only_vert = true, .only_depth = true});
		g.ui_rect_pip = make_pipeline("ui_rect", {});
	}
	Info("Renderer initialized");
}

void r_shutdown() {
	gfx_shutdown();
}

void drawcall_set_mesh(GpuDrawCall& draw, Gfx_Mesh mesh) {
	if(mesh.index_count) {
		draw.mesh = {
			.count = mesh.index_count,
			.instance_count = 1,
			.base = mesh.base_index,
			.base_instance = 0,
			.vert_off = (i32)mesh.base_vert,
		};
		draw.flags |= DrawCallFlag_Indexed;
	} else {
		draw.mesh = {
			.count = mesh.vert_count,
			.instance_count = 1,
			.base = mesh.base_vert,
			.base_instance = 0,
		};
	}
}

void r_end() {
	ProfFunc;
	Scratch scratch;
	var& g = *st;
	gfx_begin();
	
	var& cpu_state = *(GpuState*)(g.cpu_state + st->gfx.cpu_mapped);
	var cpu_materials = (GpuMaterial*)(g.cpu_materials + st->gfx.cpu_mapped);
	var cpu_skin_matrices = (M4x4*)(g.cpu_skin_matrices + st->gfx.cpu_mapped);
	var cpu_lights = (GpuLight*)(g.cpu_lights + st->gfx.cpu_mapped);
	var cpu_drawcalls = (GpuDrawCall*)(g.cpu_drawcalls + st->gfx.cpu_mapped);
	var cpu_vertices = (Vertex*)(g.cpu_vertices + st->gfx.cpu_mapped);
	var cpu_ui_rects = (GpuUI_Rect*)(g.cpu_ui_rects + st->gfx.cpu_mapped);

	cpu_state.res.x = os_win_size().x;
	cpu_state.res.y = os_win_size().y;
	g.prev_pip = {};

	// Resize?
	if(st->gfx.swapchain_resized || g.old_scale != g.scale) {
		g.old_scale = g.scale;
		gfx_idle();
		V2u win_size = os_win_size();
		win_size.x *= g.scale;
		win_size.y *= g.scale;
		g.world_rt.desc.size = win_size;
		resize_render_target(g.world_rt);
	}
	
	// Try to stage buffer
	// {
	// 	TryStage stage;
	// 	while(queue_try_front(g.try_stage_queue, &stage)) {
	// 		u64 counter;
	// 		if(gfx_update_vert_index(stage.vert_buf, stage.index_buf, slice_to_bytes(stage.desc.vertices), slice_to_bytes(stage.desc.indices), &counter)) {
	// 			queue_push(g.finished_gpu_queue, {
	// 				.type = PushToGpuType_Mesh,
	// 				.mesh_id = stage.id,
	// 				.mesh = {
	// 					.vert_count = u32(stage.desc.vertices.count),
	// 					.base_vert = stage.vert_base,
	// 					.index_count = u32(stage.desc.indices.count),
	// 					.base_index = stage.index_base,
	// 					.aabb = stage.desc.aabb,
	// 				},
	// 				.counter = counter,
	// 			});
	// 			queue_pop(g.try_stage_queue);
	// 		} else break;
	// 	}
	// }

	// Update dummies?
	{
		// FinishedGpuTask slot;
		// while(queue_try_front(g.finished_gpu_queue, &slot)) {
		// 	if(gfx_ready(slot.counter)) {
		// 		queue_pop(g.finished_gpu_queue);
		// 		switch(slot.type) {
		// 			InvalidDefaultCase;
		// 			case PushToGpuType_Texture: {
		// 				var& t = g.textures[slot.texture_id.idx];
		// 				t = slot.texture;
		// 				t.is_ready = true;
		// 			}break;
		// 			case PushToGpuType_Mesh: {
		// 				var& t = g.meshes[slot.mesh_id.idx];
		// 				t = slot.mesh;
		// 			}break;
		// 		}
		// 	} else break;
		// }
		
		os_mutex_lock(g.pending_mutex);
		u64 done = gfx_completed();
		Loop(i, g.pending.count) {
			if(g.pending[i].ticket <= done) {
				var pend = g.pending[i];
				switch(pend.type) {
					case PendingType_Texture: {
						var& t = g.textures[pend.texture_id.idx];
						t = pend.texture;
						t.is_ready = true;
					}break;
					case PendingType_Mesh: {
						g.meshes[pend.mesh_id.idx] = pend.mesh;
					}break;
				}
			} else i++;
		}
		os_mutex_unlock(g.pending_mutex);

		// Update font?
		WaitingFont f;
		while(queue_try_front(g.waiting_fonts, &f)) {
			if(g.textures[f.font.texture.idx].is_ready) {
				queue_pop(g.waiting_fonts);
				g.fonts[f.id.idx] = f.font;
			} else break;
		}
	}

	// Update skeleton
	{
		g.global_matrices[0] = m4x4_transform(g.runtime_bones[0].local);
		g.skin_matrices[0] = g.global_matrices[0] * g.inv_matrices[0];
		LoopOff(i, 1, g.runtime_bones.count) {
			g.global_matrices[i] = g.global_matrices[g.runtime_bones[i].parent] * m4x4_transform(g.runtime_bones[i].local);
			g.skin_matrices[i] = g.global_matrices[i] * g.inv_matrices[i];
		}
	}

	// Write to shaders
	{
		cpu_state.projection_view = g.view_proj;
		cpu_state.projection = g.proj;
		cpu_state.view = g.view;
		cpu_state.ambient_color = g.ambient_color;
		u32 idx = 1;
		LoopOff(i, 1, g.materials.count) {
			var& mat = g.materials[i];
			mat.idx = idx;
			MaterialProps props = mat.props;
			cpu_materials[idx++] = {
				.ambient = props.ambient,
				.diffuse = props.diffuse,
				.specular = props.specular,
				.shininess = props.shininess,
				.tex = texture_descriptor_idx(mat.base_color),
			};
		}
		cpu_state.cubemap = texture_descriptor_idx(g.cur_cubemap);
		MemCopyArray(cpu_skin_matrices, g.skin_matrices.data, g.bones.count);
		u32 it = 0;
		Loop(i, MaxLights) {
			var light = g.lights.pool.data[i];
			if(!light.active) continue;
			cpu_lights[it++] = {
				.color = light.color,
				.pos = light.pos,
				.intensity = light.intensity,
				.rad = light.rad,
			};
		}
		cpu_state.lights_count = it;
		cpu_state.cam_pos = g.cam.pos;
		cpu_state.ambient = g.ambient;
	}
	
	struct {
		Array<Region, 10> regions;
		Array<Gfx_PipelineState, 10> states;
	} pass_story = {};
	
	var frustum = frustum_from_viewproj(g.view_proj);

	///////////////////////////////////
	// World
	u32 drawcall_count = 0;
	{
		GfxBeginBlock("world");
		begin_render_pass({&g.world_rt, .depth_store = Gfx_StoreOp_Store, .only_depth = true});
		// begin_render_pass({&g.world_rt});
		{
			gfx_apply_viewport(rng2_make(V2(), os_win_sizef() * g.scale), true);
			gfx_apply_scissor(rng2_make(V2(), os_win_sizef()));
			bind_pipeline(g.z_pass_pip);
			// bind_pipeline(g.uber_pip);
			Loop(i, g.pip_states.count) {
				var pip_state = g.pip_states[i];
				var& draws = g.draws[i];
				apply_pip_state(pip_state);
				u32 base = drawcall_count;
				for(var draw : draws) {
					Gfx_Mesh mesh = g.meshes[draw.mesh.idx];
					if(!frustum_intersects_aabb(frustum, rng3_shift(mesh.aabb, draw.pos))) continue;
					M4x4 model = m4x4_transform(draw.pos, draw.scale, draw.rot);
					var& drawcall = cpu_drawcalls[drawcall_count++];
					drawcall = {
						.model = model,
						.color = draw.color,
						.mat = g.materials[draw.mat.idx].idx,
						.type = draw.type,
						.flags = draw.flags,
					};
					drawcall_set_mesh(drawcall, mesh);
				}
				u32 count = drawcall_count - base;
				if(count) {
					gfx_push_ctx({base});
					gfx_draw_indirect({base, count}, g.cpu_drawcalls, OffsetOf(GpuDrawCall, mesh), sizeof(GpuDrawCall));
					array_push(pass_story.regions, {base,count});
					array_push(pass_story.states, pip_state);
				}
				array_clear(draws);
			}
			gfx_end_pass();

			begin_render_pass({&g.world_rt, .depth_load = Gfx_LoadOp_Load});
			bind_pipeline(g.uber_pip);
			Loop(i, pass_story.regions.count) {
				var s = pass_story.states[i];
				s.depth.compare = Gfx_CompareOp_Equal;
				s.depth.write_enabled = false;
				apply_pip_state(s);
				gfx_push_ctx({u32(pass_story.regions[i].base)});
				gfx_draw_indirect(pass_story.regions[i], g.cpu_drawcalls, OffsetOf(GpuDrawCall, mesh), sizeof(GpuDrawCall));
			}

			// Debug drawing
			if(g.draw_lines.count) {
				MemCopyArray(cpu_vertices, g.draw_lines.data, g.draw_lines.count);
				apply_pip_state({
					.primitive_type = Gfx_PrimitiveType_Line,
					.depth = {
						.compare = Gfx_CompareOp_LessEqual,
						.write_enabled = true,
					},
					.blend = {
						.enabled = true,
						.src_factor_rgb = Gfx_BlendFactor_SrcAlpha,
						.dst_factor_rgb = Gfx_BlendFactor_OneMinusSrcAlpha,
						.src_factor_alpha = Gfx_BlendFactor_SrcAlpha,
						.dst_factor_alpha = Gfx_BlendFactor_OneMinusSrcAlpha,
					}
				});
				cpu_drawcalls[drawcall_count] = {
					.type = ShaderType::Line,
					.flags =	DrawCallFlag_CpuVertices,
				};
				gfx_push_ctx({drawcall_count++});
				gfx_draw(0, g.draw_lines.count);
				array_clear(g.draw_lines);
			}
			// if(g.draw_lines_persistent.count) {
			//   gfx_bind_pipeline(g.uber_pip_debug_line);
			//   gfx_draw(g.draw_base_persistent_lines, g.draw_lines_persistent.count);
			// }

			// Cube map
			apply_pip_state({.depth = {.compare = Gfx_CompareOp_LessEqual}});
			cpu_drawcalls[drawcall_count] = {
				.type = ShaderType::Cube,
			};
			var mesh = g.meshes[g.meshes_ids[Mesh_Cube].idx];
			drawcall_set_mesh(cpu_drawcalls[drawcall_count], mesh);
			gfx_push_ctx({drawcall_count++});
			gfx_draw_mesh(mesh);

			// UI drawing
			gfx_apply_viewport(rng2_make(V2(), os_win_sizef() * g.scale));
			if(g.draw_rects.count) {
				Loop(i, g.draw_rects.count) {
					var rect = g.draw_rects[i];
					cpu_ui_rects[i] = {
						.dst_p0 = rect.dst_p0,
						.dst_p1 = rect.dst_p1,
						.src_p0 = rect.src_p0,
						.src_p1 = rect.src_p1,
						.tex_size = rect.tex_size,
						.corner_radius = rect.corner_radius,
						.edge_softness = rect.edge_softness,
						.texture = rect.texture,
						.flags = rect.flags,
						.border_thickness = rect.border_thickness,
					};
					ArrayCopy(cpu_ui_rects[i].colors, rect.colors);
				}
				bind_pipeline(g.ui_rect_pip);
				apply_pip_state({
					.primitive_type = Gfx_PrimitiveType_TriangleStrip,
					.blend = {
						.enabled = true,
						.src_factor_rgb = Gfx_BlendFactor_SrcAlpha,
						.dst_factor_rgb = Gfx_BlendFactor_OneMinusSrcAlpha,
						.src_factor_alpha = Gfx_BlendFactor_SrcAlpha,
						.dst_factor_alpha = Gfx_BlendFactor_OneMinusSrcAlpha,
					}
				});
				gfx_draw(0, 4, g.draw_rects.count);
				array_clear(g.draw_rects);
			}
		}
		gfx_end_pass();
		GfxEndBlock();
	}
	
	///////////////////////////////////
	// Swapchain
	GfxBeginBlock("swapchain");
	gfx_begin_pass({});
	{
		gfx_apply_viewport(rng2_make(V2(), os_win_sizef()));
		bind_pipeline(g.uber_pip);
		apply_pip_state({.sample_count = 1});
		cpu_drawcalls[drawcall_count] = {
			.type = ShaderType::Screen,
			.cur_resolve_idx = Gfx_DefaultSampleCount > 1 ?	g.world_rt.resolve.view.idx : g.world_rt.color.view.idx,
		};
		gfx_push_ctx({drawcall_count++});
		gfx_draw(0, 3);
		// g.gpu_drawcalls[drawcall_count] = {
		// 	.type = ShaderType::SoftwareRender,
		// 	.cur_resolve_idx = g.world_rt.resolve.views[st->gfx.current_image_idx].idx,
		// };
		// vk_push_constants({drawcall_count++});
		// gfx_draw(0, 3);
		ImGui::Render();
		ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), st->gfx.render_cmds[st->gfx.cur_frame]);
		ImGui::UpdatePlatformWindows();
		ImGui::RenderPlatformWindowsDefault();
	}
	gfx_end_pass();
	GfxEndBlock();
	gfx_end();
}

void draw_mesh(MeshId mesh, MaterialId mat, V3 pos, u32 flags) {
	var& g = *st;
	var material = g.materials[mat.idx];
	u32 batch_idx = material.pip_state;
	DrawCall cmd = {
		.pos = pos,
		.scale = v3(1),
		.rot = quat_identity,
		.mesh = mesh,
		.mat = mat,
		.type = material.type,
		.flags = flags,
	};
	array_push(g.draws[batch_idx], cmd);
}
void draw_mesh(MeshEnum mesh, MaterialEnum mat, V3 pos, u32 flags) { draw_mesh(st->meshes_ids[mesh], st->materials_ids[mat], pos, flags); }

void draw_mesh(MeshId mesh, Shader shader, u32 col, V3 pos) {
	var& g = *st;
	DrawCall cmd = {
		.pos = pos,
		.scale = v3(1),
		.rot = quat_identity,
		.mesh = mesh,
		.type = shader.type,
		.color = col,
	};
	array_push(g.draws[shader.pip], cmd);
}
void draw_mesh(MeshEnum mesh, Shader shader, u32 col, V3 pos) { draw_mesh(st->meshes_ids[mesh], shader, col, pos); }

void draw_mesh_trs(MeshId mesh, MaterialId mat, V3 pos, V4 rot, V3 scale, u32 flags) {
	var& g = *st;
	var material = g.materials[mat.idx];
	DrawCall cmd = {
		.pos = pos,
		.scale = scale,
		.rot = rot,
		.mesh = mesh,
		.mat = mat,
		.type = material.type,
		.flags = flags,
	};
	array_push(g.draws[material.pip_state], cmd);
}
void draw_mesh_trs(MeshEnum mesh, MaterialEnum mat, V3 pos, V4 rot, V3 scale) { draw_mesh_trs(st->meshes_ids[mesh], st->materials_ids[mat], pos, rot, scale); }

void draw_mesh_trs(MeshId mesh, Shader shader, u32 col, V3 pos, V4 rot, V3 scale, u32 flags) {
	var& g = *st;
	DrawCall cmd = {
		.pos = pos,
		.scale = scale,
		.rot = rot,
		.mesh = mesh,
		.type = shader.type,
		.flags = flags,
		.color = col,
	};
	array_push(g.draws[shader.pip], cmd);
}
void draw_mesh_trs(MeshEnum mesh, Shader shader, u32 col, V3 pos, V4 rot, V3 scale) { draw_mesh_trs(st->meshes_ids[mesh], shader, col, pos, rot, scale); }

void draw_thing(ThingId id) {
	var& g = *st;
	Thing& e = get_thing(id);
	var material = g.materials[e.mat.idx];
	u32 batch_idx = material.pip_state;
	DrawCall cmd = {
		.pos = e.pos,
		.scale = e.scale,
		.rot = e.rot,
		.color = e.color,
		.mesh = e.mesh,
		.mat = e.mat,
		.type = material.type,
	};
	array_push(g.draws[batch_idx], cmd);
}

void draw_line(V3 a, V3 b, u32 color) {
	Vertex vert[] = {
		{.pos = v3f16(a), .color = color},
		{.pos = v3f16(b), .color = color},
	};
	array_push_elems(st->draw_lines, slice(vert));
}

void draw_grid(V3 center, u32 slices, f32 spacing, u32 color) {
	var& g = *st;
	f32 half = slices * spacing * 0.5f;
	Loop(i, slices+1) {
		f32 t = i * spacing - half;
		// Horizontal line
		array_push(g.draw_lines, {.pos = v3f16(center + V3{-half, 0, t}), .color = color});
		array_push(g.draw_lines, {.pos = v3f16(center + V3{+half, 0, t}), .color = color});
		// Vertical line
		array_push(g.draw_lines, {.pos = v3f16(center + V3{t, 0, -half}), .color = color});
		array_push(g.draw_lines, {.pos = v3f16(center + V3{t, 0, +half}), .color = color});
	}
}

void draw_cuboid(Rng3 rng, u32 color) {
	V3 p000 = {rng.min.x, rng.min.y, rng.min.z};
	V3 p001 = {rng.min.x, rng.min.y, rng.max.z};
	V3 p010 = {rng.min.x, rng.max.y, rng.min.z};
	V3 p011 = {rng.min.x, rng.max.y, rng.max.z};

	V3 p100 = {rng.max.x, rng.min.y, rng.min.z};
	V3 p101 = {rng.max.x, rng.min.y, rng.max.z};
	V3 p110 = {rng.max.x, rng.max.y, rng.min.z};
	V3 p111 = {rng.max.x, rng.max.y, rng.max.z};

	draw_line(p000, p001, color);
	draw_line(p000, p010, color);
	draw_line(p000, p100, color);

	draw_line(p111, p110, color);
	draw_line(p111, p101, color);
	draw_line(p111, p011, color);

	draw_line(p001, p011, color);
	draw_line(p001, p101, color);

	draw_line(p010, p011, color);
	draw_line(p010, p110, color);

	draw_line(p100, p101, color);
	draw_line(p100, p110, color);
}

void draw_rect(Rng2 rect, u32 color, f32 corner_radius, f32 border_thickness, f32 edge_softness) {
	var& g = *st;
	UI_Rect vert = {
		.dst_p0 = rect.min,
		.dst_p1 = rect.max,
		.corner_radius = corner_radius,
		.border_thickness = border_thickness,
		.edge_softness = edge_softness,
	};
	for(var& x : vert.colors) x = color;
	array_push(g.draw_rects, vert);
}

void draw_texture(Rng2 dst, Rng2 src, TextureId tex, u32 color, f32 corner_radius, f32 border_thickness, f32 edge_softness) {
	var& g = *st;
	var t = g.textures[tex.idx];
	var desc = gfx_query_image_desc(t.image);
	V2 tex_size = {f32(desc.width), f32(desc.height)};
	UI_Rect vert = {
		.dst_p0 = dst.min,
		.dst_p1 = dst.max,
		.src_p0 = src.min,
		.src_p1 = src.max,
		.corner_radius = corner_radius,
		.border_thickness = border_thickness,
		.edge_softness = edge_softness,
		.tex_size = tex_size,
		.texture = texture_descriptor_idx(tex),
	};
	for(var& x : vert.colors) x = ColorWhite;
	array_push(g.draw_rects, vert);
}

void draw_texture(Rng2 rect, TextureId tex) {
	var& g = *st;
	var t = g.textures[tex.idx];
	var desc = gfx_query_image_desc(t.image);
	V2 tex_size = {f32(desc.width), f32(desc.height)};
	UI_Rect vert = {
		.dst_p0 = rect.min,
		.dst_p1 = rect.max,
		.src_p0 = V2(),
		.src_p1 = tex_size,
		.tex_size = tex_size,
		.texture = texture_descriptor_idx(tex),
	};
	for(var& x : vert.colors) x = ColorWhite;
	array_push(g.draw_rects, vert);
}

void draw_text(FontId font, V2 pos, String str, u32 color, u32 font_height) {
	var& g = *st;
	var fo = g.fonts[font.idx];
	var desc = gfx_query_image_desc(g.textures[fo.texture.idx].image);
	V2 tex_size = {f32(desc.width), f32(desc.height)};
	V2 cursor = pos;
	f32 scale = (f32)font_height / fo.font_height;
	Loop(i, str.size) {
		u8 c = str.str[i];
		var glyph = fo.glyphs[c - 32];
		f32 y0 = cursor.y + glyph.yoff * scale;
		f32 x0 = cursor.x + glyph.xoff * scale;
		f32 x1 = x0 + rng2u_width(glyph.rect) * scale;
		f32 y1 = y0 + rng2u_height(glyph.rect) * scale;
		cursor.x += glyph.xadvance * scale;
		UI_Rect rect = {
			.dst_p0 = {x0,y0},
			.dst_p1 = {x1,y1},
			.src_p0 = v2(glyph.rect.min),
			.src_p1 = v2(glyph.rect.max),
			.tex_size = tex_size,
			.texture = texture_descriptor_idx(fo.texture),
			.flags = GpuUI_RectFlag_IsFont,
		};
		for(var& x : rect.colors) x = color;
		array_push(g.draw_rects, rect);
	}
}

ImGuiKey imgui_keycode_translate(Key key) {
	switch(key) {
		default: return ImGuiKey_None;
		case Key_Tab:         return ImGuiKey_Tab;
		case Key_Left:        return ImGuiKey_LeftArrow;
		case Key_Right:       return ImGuiKey_RightArrow;
		case Key_Up:          return ImGuiKey_UpArrow;
		case Key_Down:        return ImGuiKey_DownArrow;

		case Key_Pageup:      return ImGuiKey_PageUp;
		case Key_Pagedown:    return ImGuiKey_PageDown;
		case Key_Home:        return ImGuiKey_Home;
		case Key_End:         return ImGuiKey_End;
		case Key_Delete:      return ImGuiKey_Delete;

		case Key_Backspace:   return ImGuiKey_Backspace;
		case Key_Space:       return ImGuiKey_Space;
		case Key_Enter:       return ImGuiKey_Enter;
		case Key_Escape:      return ImGuiKey_Escape;

		case Key_Capslock:    return ImGuiKey_CapsLock;
		case Key_Numlock:     return ImGuiKey_NumLock;
		case Key_Printscreen: return ImGuiKey_PrintScreen;
		case Key_Pause:       return ImGuiKey_Pause;

		case Key_LShift:      return ImGuiKey_LeftShift;
		case Key_RShift:      return ImGuiKey_RightShift;
		case Key_LCtrl:    return ImGuiKey_LeftCtrl;
		case Key_RControl:    return ImGuiKey_RightCtrl;
		case Key_LAlt:        return ImGuiKey_LeftAlt;
		case Key_RAlt:        return ImGuiKey_RightAlt;
		case Key_Lsuper:      return ImGuiKey_LeftSuper;
		case Key_Rsuper:      return ImGuiKey_RightSuper;

		// Digits
		case Key_0: return ImGuiKey_0;
		case Key_1: return ImGuiKey_1;
		case Key_2: return ImGuiKey_2;
		case Key_3: return ImGuiKey_3;
		case Key_4: return ImGuiKey_4;
		case Key_5: return ImGuiKey_5;
		case Key_6: return ImGuiKey_6;
		case Key_7: return ImGuiKey_7;
		case Key_8: return ImGuiKey_8;
		case Key_9: return ImGuiKey_9;

		// Letters
		case Key_A: return ImGuiKey_A;
		case Key_B: return ImGuiKey_B;
		case Key_C: return ImGuiKey_C;
		case Key_D: return ImGuiKey_D;
		case Key_E: return ImGuiKey_E;
		case Key_F: return ImGuiKey_F;
		case Key_G: return ImGuiKey_G;
		case Key_H: return ImGuiKey_H;
		case Key_I: return ImGuiKey_I;
		case Key_J: return ImGuiKey_J;
		case Key_K: return ImGuiKey_K;
		case Key_L: return ImGuiKey_L;
		case Key_M: return ImGuiKey_M;
		case Key_N: return ImGuiKey_N;
		case Key_O: return ImGuiKey_O;
		case Key_P: return ImGuiKey_P;
		case Key_Q: return ImGuiKey_Q;
		case Key_R: return ImGuiKey_R;
		case Key_S: return ImGuiKey_S;
		case Key_T: return ImGuiKey_T;
		case Key_U: return ImGuiKey_U;
		case Key_V: return ImGuiKey_V;
		case Key_W: return ImGuiKey_W;
		case Key_X: return ImGuiKey_X;
		case Key_Y: return ImGuiKey_Y;
		case Key_Z: return ImGuiKey_Z;

		// Function keys
		case Key_F1:  return ImGuiKey_F1;
		case Key_F2:  return ImGuiKey_F2;
		case Key_F3:  return ImGuiKey_F3;
		case Key_F4:  return ImGuiKey_F4;
		case Key_F5:  return ImGuiKey_F5;
		case Key_F6:  return ImGuiKey_F6;
		case Key_F7:  return ImGuiKey_F7;
		case Key_F8:  return ImGuiKey_F8;
		case Key_F9:  return ImGuiKey_F9;
		case Key_F10: return ImGuiKey_F10;
		case Key_F11: return ImGuiKey_F11;
		case Key_F12: return ImGuiKey_F12;

		// Symbols
		case Key_Semicolon:   return ImGuiKey_Semicolon;
		case Key_Equal:       return ImGuiKey_Equal;
		case Key_Comma:       return ImGuiKey_Comma;
		case Key_Minus:       return ImGuiKey_Minus;
		case Key_Dot:         return ImGuiKey_Period;
		case Key_Slash:       return ImGuiKey_Slash;
		case Key_Grave:       return ImGuiKey_GraveAccent;
		case Key_LBracket:    return ImGuiKey_LeftBracket;
		case Key_Backslash:   return ImGuiKey_Backslash;
		case Key_RBracket:    return ImGuiKey_RightBracket;
		case Key_Apostrophe:  return ImGuiKey_Apostrophe;
	}
}

u32 imgui_mouse_button_translate(MouseButton button) {
	switch(button) {
		InvalidDefaultCase;
		case MouseButton_Left:   return ImGuiMouseButton_Left;
		case MouseButton_Right:  return ImGuiMouseButton_Right;
		case MouseButton_Middle: return ImGuiMouseButton_Middle;
	}
}

void imgui_impl_new_frame() {
	var& io = ImGui::GetIO();
	io.DeltaTime = time_dt;
	io.DisplaySize = os_win_sizef();
	var events = os_get_input_events();
	for(var event : events) switch(event.type) {
		case OS_EventType_Text: {
			io.AddInputCharacter(event.codepoint);
		}break;
		case OS_EventType_Key: {
			ImGuiKey key = imgui_keycode_translate(event.key);
			io.AddKeyEvent(key, event.is_pressed);
		}break;
		case OS_EventType_MouseButton: {
			io.AddMouseButtonEvent(imgui_mouse_button_translate(event.mouse_button), event.is_pressed);
		}break;
		case OS_EventType_MouseMove: {
			io.AddMousePosEvent(event.x, event.y);
		}break;
		case OS_EventType_Wheel: {
			io.AddMouseWheelEvent(event.x, event.y);
		}break;
		case OS_EventType_Modifier: {
			io.AddKeyEvent(ImGuiMod_Shift, flag_has(event.modifier, OS_Modifier_Shift));
			io.AddKeyEvent(ImGuiMod_Alt, flag_has(event.modifier, OS_Modifier_Alt));
			io.AddKeyEvent(ImGuiMod_Ctrl, flag_has(event.modifier, OS_Modifier_Ctrl));
		}break;
	}
	ImGui::NewFrame();
}

void imgui_init() {
	ProfFunc;
	ImGui::CreateContext();
	var& io = ImGui::GetIO();
	io.ConfigFlags = ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_DockingEnable;
	io.KeyRepeatDelay = os_key_repeat_delay();
	io.KeyRepeatRate = os_key_repeat_interval();
	var& style = ImGui::GetStyle();
	style.FontScaleDpi = 1.3;
	var& platform_io = ImGui::GetPlatformIO();
	platform_io.Platform_GetClipboardTextFn = imgui_platform_get_clipboard_text;
	platform_io.Platform_SetClipboardTextFn = imgui_platform_set_clipboard_text;
	VkDescriptorPoolSize pool_sizes[] = {
		{VK_DESCRIPTOR_TYPE_SAMPLER, 100},
		{VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 100},
	};
	VkDescriptorPoolCreateInfo pool_info = {
		.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
		.poolSizeCount = ArrayCount(pool_sizes),
		.pPoolSizes = pool_sizes,
		.maxSets = 1000,
		.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT,
	};
	VkDescriptorPool descriptor_pool;
	VK_CHECK(st->gfx.CreateDescriptorPool(vkdevice, &pool_info, null, &descriptor_pool));
	VkFormat format = VK_FORMAT_B8G8R8A8_UNORM;
	ImGui_ImplVulkan_InitInfo init_info = {
		.Instance = st->gfx.instance,
		.PhysicalDevice = st->gfx.device.physical_device,
		.Device = st->gfx.device.logical_device,
		.QueueFamily = st->gfx.device.graphics_queue_family_idx,
		.Queue = st->gfx.device.graphics_queue,
		.DescriptorPool = descriptor_pool,
		.MinImageCount = Gfx_FramesInFlight,
		.ImageCount = st->gfx.images_in_flight,
		.PipelineInfoMain = {
			.MSAASamples = VK_SAMPLE_COUNT_1_BIT,
			.PipelineRenderingCreateInfo = {
				.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO_KHR,
				.colorAttachmentCount = 1,
				.pColorAttachmentFormats = &format,
			},
		},
		.UseDynamicRendering = true,
	};
	ImGui_ImplVulkan_LoadFunctions(VK_API_VERSION_1_4, [](const char* function_name, void* user_data) {
		return (PFN_vkVoidFunction)os_lib_get_proc(st->gfx.lib, function_name);
	}, null);
	ImGui_ImplVulkan_Init(&init_info);
}

void imgui_image(TextureId id, V2 pos) {
	var& g = *st;
	var& texture = g.textures[id.idx];
	if(texture.imgui_id == 0) {
		var vkview = pool_get(g.gfx.views, g.textures[id.idx].view);
		texture.imgui_id = (ImTextureID)ImGui_ImplVulkan_AddTexture(vkview.h, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
	}
	ImGui::Image(texture.imgui_id, pos);
}

void imgui_draw_rect(ImDrawList* draw, Rng2 rect, u32 col, f32 rounding, ImDrawFlags flags, f32 thickness) {
	draw->AddRect(rect.min, rect.max, col, rounding, thickness, flags);
}
void imgui_draw_rect_filled(ImDrawList* draw, Rng2 rect, u32 col, f32 rounding, ImDrawFlags flags) {
	draw->AddRectFilled(rect.min, rect.max, col);
}
void imgui_draw_rect_filled_multi_color(ImDrawList* draw, Rng2 rect, u32 col_upr_left, u32 col_upr_right, u32 col_bot_right, u32 col_bot_left) {
	draw->AddRectFilledMultiColor(rect.min, rect.max, col_upr_left, col_upr_right, col_bot_right, col_bot_left);
}
void imgui_draw_line(ImDrawList* draw, V2 p0, V2 p1, u32 col, f32 thickness) {
	draw->AddLine(p0, p1, col);
}
void imgui_draw_text(ImDrawList* draw, V2 pos, u32 col, String fmt, ...) {
	Scratch scratch;
	VaList args;
	va_start(args, fmt);
	String formateted = strfv(scratch, fmt, args);
	va_end(args);
	draw->AddText(pos, col, (char*)formateted.str, (char*)(formateted.str + formateted.size));
}
void imgui_draw_text(ImDrawList* draw, f32 font_size, V2 pos, u32 col, String fmt, ...) {
	Scratch scratch;
	VaList args;
	va_start(args, fmt);
	String formateted = strfv(scratch, fmt, args);
	va_end(args);
	draw->AddText(null, font_size, pos, col, (char*)formateted.str, (char*)(formateted.str + formateted.size));
}
void imgui_text(String fmt, ...) {
	Scratch scratch;
	VaList args;
	va_start(args, fmt);
	String formateted = strfv(scratch, fmt, args);
	va_end(args);
	ImGui::TextUnformatted((char*)formateted.str, (char*)(formateted.str + formateted.size));
}
V2 imgui_calc_text_size(String str) {
	return ImGui::CalcTextSize((char*)str.str, (char*)str.str+str.size);
}
b32 imgui_color_edit(String label, u32* col, ImGuiColorEditFlags flags) {
	V4 rgba = rgba_from_u32(*col);
	b32 res = ImGui::ColorEdit4((const char*)label.str, rgba.v, flags);
	*col = u32_from_rgba(rgba);
	return res;
}

u32 fuzzy_score(String q, String s) {
	u32 score = 0;
	u32 run = 0;
	u32 qi = 0;
	for(u32 i = 0; i < s.size && qi < q.size; i++) {
		if(char_to_lower(q.str[i]) == char_to_lower(s.str[qi])) {
			b32 word_start = i == 0 || s.str[i-1] == ' ' || s.str[i-1] == '_';
			score += 1 + run * 2 + (word_start ? 5 : 0);
			run++;
			qi++;
		} else run = 0;
	}
	return score;
}

// Vertex cube_vertices[] = {
// 	// Front face (0, 0, 1)
// 	{.pos = V3(-1, -1,  1), /*0.0f, 0.0f, 1.0f,*/ .uv = V2(0, 0)},
// 	{.pos = V3( 1, -1,  1), /*0.0f, 0.0f, 1.0f,*/ .uv = V2(1, 0)},
// 	{.pos = V3( 1,  1,  1), /*0.0f, 0.0f, 1.0f,*/ .uv = V2(1, 1)},
// 	{.pos = V3( 1,  1,  1), /*0.0f, 0.0f, 1.0f,*/ .uv = V2(1, 1)},
// 	{.pos = V3(-1,  1,  1), /*0.0f, 0.0f, 1.0f,*/ .uv = V2(0, 1)},
// 	{.pos = V3(-1, -1,  1), /*0.0f, 0.0f, 1.0f,*/ .uv = V2(0, 0)},

// 	// Back face (0, 0, -1)
// 	{.pos = V3( 1, -1, -1), /*0.0f, 0.0f, -1.0f,*/ .uv = V2(0, 0)},
// 	{.pos = V3(-1, -1, -1), /*0.0f, 0.0f, -1.0f,*/ .uv = V2(1, 0)},
// 	{.pos = V3(-1,  1, -1), /*0.0f, 0.0f, -1.0f,*/ .uv = V2(1, 1)},
// 	{.pos = V3(-1,  1, -1), /*0.0f, 0.0f, -1.0f,*/ .uv = V2(1, 1)},
// 	{.pos = V3( 1,  1, -1), /*0.0f, 0.0f, -1.0f,*/ .uv = V2(0, 1)},
// 	{.pos = V3( 1, -1, -1), /*0.0f, 0.0f, -1.0f,*/ .uv = V2(0, 0)},

// 	// Left face (-1, 0, 0)
// 	{.pos = V3(-1, -1, -1),  /*-1.0f, 0.0f, 0.0f,*/ .uv = V2(0, 0)},
// 	{.pos = V3(-1, -1,  1),  /*-1.0f, 0.0f, 0.0f,*/ .uv = V2(1, 0)},
// 	{.pos = V3(-1,  1,  1),  /*-1.0f, 0.0f, 0.0f,*/ .uv = V2(1, 1)},
// 	{.pos = V3(-1,  1,  1),  /*-1.0f, 0.0f, 0.0f,*/ .uv = V2(1, 1)},
// 	{.pos = V3(-1,  1, -1),  /*-1.0f, 0.0f, 0.0f,*/ .uv = V2(0, 1)},
// 	{.pos = V3(-1, -1, -1),  /*-1.0f, 0.0f, 0.0f,*/ .uv = V2(0, 0)},

// 	// Right face (1, 0, 0)
// 	{.pos = V3(1, -1,  1),  /*1.0f, 0.0f, 0.0f,*/ .uv = V2(0, 0)},
// 	{.pos = V3(1, -1, -1),  /*1.0f, 0.0f, 0.0f,*/ .uv = V2(1, 0)},
// 	{.pos = V3(1,  1, -1),  /*1.0f, 0.0f, 0.0f,*/ .uv = V2(1, 1)},
// 	{.pos = V3(1,  1, -1),  /*1.0f, 0.0f, 0.0f,*/ .uv = V2(1, 1)},
// 	{.pos = V3(1,  1,  1),  /*1.0f, 0.0f, 0.0f,*/ .uv = V2(0, 1)},
// 	{.pos = V3(1, -1,  1),  /*1.0f, 0.0f, 0.0f,*/ .uv = V2(0, 0)},

// 	// Bottom face (0, -1, 0)
// 	{.pos = V3(-1, -1, -1),  /*0.0f, -1.0f, 0.0f,*/ .uv = V2(0, 1)},
// 	{.pos = V3( 1, -1, -1),  /*0.0f, -1.0f, 0.0f,*/ .uv = V2(1, 1)},
// 	{.pos = V3( 1, -1,  1),  /*0.0f, -1.0f, 0.0f,*/ .uv = V2(1, 0)},
// 	{.pos = V3( 1, -1,  1),  /*0.0f, -1.0f, 0.0f,*/ .uv = V2(1, 0)},
// 	{.pos = V3(-1, -1,  1),  /*0.0f, -1.0f, 0.0f,*/ .uv = V2(0, 0)},
// 	{.pos = V3(-1, -1, -1),  /*0.0f, -1.0f, 0.0f,*/ .uv = V2(0, 1)},

// 	// Top face (0, 1, 0)
// 	{.pos = V3(-1,  1,  1), /*0.0f, 1.0f, 0.0f,*/ .uv = V2(0, 0)},
// 	{.pos = V3( 1,  1,  1), /*0.0f, 1.0f, 0.0f,*/ .uv = V2(1, 0)},
// 	{.pos = V3( 1,  1, -1), /*0.0f, 1.0f, 0.0f,*/ .uv = V2(1, 1)},
// 	{.pos = V3( 1,  1, -1), /*0.0f, 1.0f, 0.0f,*/ .uv = V2(1, 1)},
// 	{.pos = V3(-1,  1, -1), /*0.0f, 1.0f, 0.0f,*/ .uv = V2(0, 1)},
// 	{.pos = V3(-1,  1,  1), /*0.0f, 1.0f, 0.0f,*/ .uv = V2(0, 0)},
// };

Vertex triangle_vertices[] = {
	// {.pos = V3( 0.0f,   0.5f, 0), .uv = V2(0.5f, 0), .color = u32_from_rgba(V4(1,0,0,1))},
	// {.pos = V3(-0.5f,  -0.5f, 0), .uv = V2(0.0f, 1), .color = u32_from_rgba(V4(0,1,0,1))},
	// {.pos = V3( 0.5f,  -0.5f, 0), .uv = V2(1.0f, 1), .color = u32_from_rgba(V4(0,0,1,1))},
	{.pos = { 0.0f,   0.5f, 0}, .color = u32_from_rgba({1,0,0,1})},
	{.pos = {-0.5f,  -0.5f, 0}, .color = u32_from_rgba({0,1,0,1})},
	{.pos = { 0.5f,  -0.5f, 0}, .color = u32_from_rgba({0,0,1,1})},
};

Vertex axis_vertices[] = {
	{.pos = {},      .color = u32_from_rgba({1,0,0,1})},
	{.pos = {1,0,0}, .color = u32_from_rgba({1,0,0,1})},
	{.pos = {},      .color = u32_from_rgba({0,1,0,1})},
	{.pos = {0,1,0}, .color = u32_from_rgba({0,1,0,1})},
	{.pos = {},      .color = u32_from_rgba({0,0,1,1})},
	{.pos = {0,0,1}, .color = u32_from_rgba({0,0,1,1})},
};

unit_local_var String meshes_strs[] = {
#define X(name) [Glue(Mesh_, name)] = Stringify(name),
	MESH_LIST
#undef X
};

unit_local_var String textures_strs[] = {
#define X(name) [Glue(Texture_, name)] = Stringify(name),
	TEXTURE_LIST
#undef X
};

unit_local_var String materials_strs[] = {
#define X(name) [Glue(Material_, name)] = Stringify(name),
	MATERIAL_LIST
#undef X
};

unit_local_var String things_enum_strs[] = {
#define X(name) [name] = Stringify(name),
	THING_LIST
#undef X
};

const u32 TEST_SAMPLES = 100;
unit_local_var i32 test_alignments[] = { 8, 16, 32, 64 };

void test_arena_alloc() {
	Arena arena = arena_make();
	Array<u8*, TEST_SAMPLES> arr = {};
	Array<u32, TEST_SAMPLES> sizes = {};
	Array<u32, TEST_SAMPLES> values = {};
	Loop(i, TEST_SAMPLES) {
		u32 size = rand_u32(8, KB(1));
		u64 align = ArrayRand(test_alignments);
		arr[i] = push_buffer(arena, size, align);
		sizes[i] = size;
		values[i] = rand_u32(0, 255);
		MemSet(arr[i], values[i], size);
	}
	Loop(i, TEST_SAMPLES) {
		u8* buf = arr[i];
		u32 size = sizes[i];
		u32 value = values[i];
		Loop(j, size) {
			AssertAlways(buf[j] == value);
		}
	}
	arena_destroy(arena);
}

void test_alloc() {
	Scratch scratch;
	Alloc alloc = alloc_make(scratch);
	defer{alloc_destroy(alloc);};
	struct AllocCtx {
		u8* data;
		u64 size;
	};
	Array<AllocCtx, TEST_SAMPLES> arr = {};

	Loop(i, TEST_SAMPLES) {
		u64 size = rand_u32(8, KB(1));
		u64 align = ArrayRand(test_alignments);
		array_push(arr, {mem_alloc(alloc, size, align), size});
		MemZero(arr[i].data, size);
	}
	Array<u32, TEST_SAMPLES> indices = {};
	Loop(i, TEST_SAMPLES) array_push(indices, (u32)i);
	rand_shuffle(slice(indices));
	Loop(i, TEST_SAMPLES) {
		mem_free(alloc, arr[indices[i]].data, arr[indices[i]].size);
	}

	array_clear(arr);
	Loop(i, TEST_SAMPLES) {
		u64 size = rand_u32(8, KB(1));
		u64 align = ArrayRand(test_alignments);
		array_push(arr, {mem_alloc(alloc, size, align), size});
		MemZero(arr[i].data, size);
	}
	array_clear(indices);
	Loop(i, TEST_SAMPLES) array_push(indices, (u32)i);
	rand_shuffle(slice(indices));
	Loop(i, TEST_SAMPLES) {
		mem_free(alloc, arr[indices[i]].data, arr[indices[i]].size);
	}
}

void test_tlsf_oob_alloc() {
	Scratch scratch;
	var nodes = push_slice(scratch, TlsfNodeOOB, KB(1));
	var alloc = tlsf_oob_make(MB(1), nodes.data, KB(1));
	Array<TlsfAllocOOB, TEST_SAMPLES> arr = {};

	Loop(i, TEST_SAMPLES) {
		u64 size = rand_u32(8, KB(1));
		u64 align = ArrayRand(test_alignments);
		array_push(arr, tlsf_oob_alloc(alloc, size, align));
	}
	Array<u32, TEST_SAMPLES> indices = {};
	Loop(i, TEST_SAMPLES) array_push(indices, (u32)i);
	rand_shuffle(slice(indices));
	Loop(i, TEST_SAMPLES) {
		tlsf_oob_free(alloc, arr[indices[i]].node);
	}

	array_clear(arr);
	Loop(i, TEST_SAMPLES) {
		u64 size = rand_u32(8, KB(1));
		u64 align = ArrayRand(test_alignments);
		array_push(arr, tlsf_oob_alloc(alloc, size, align));
	}
	array_clear(indices);
	Loop(i, TEST_SAMPLES) array_push(indices, (u32)i);
	rand_shuffle(slice(indices));
	Loop(i, TEST_SAMPLES) {
		tlsf_oob_free(alloc, arr[indices[i]].node);
	}
	Assert(tlsf_oob_validate(alloc));
}

void test_object_pool() {
	Scratch scratch;
	struct A {
		u32 a;
		u32 b;
	};
	var pool = pool_make<A, OpaqueId>(scratch);
	Array<A, TEST_SAMPLES> values = {};
	Array<OpaqueId, TEST_SAMPLES> handlers = {};

	Loop(i, TEST_SAMPLES) {
		values[i].a = rand_u32(0, TEST_SAMPLES);
		values[i].b = rand_u32(0, TEST_SAMPLES);
	};
	Loop(i, TEST_SAMPLES) {
		handlers[i] = pool_push(pool, values[i]);
	}
	Loop(i, TEST_SAMPLES) {
		AssertAlways(MemMatchStruct(&values[i], &pool_get(pool, handlers[i])));
	}
	Array<u32, TEST_SAMPLES> indices = {};
	Loop(i, TEST_SAMPLES) array_push(indices, (u32)i);
	rand_shuffle(slice(indices));
	Loop(i, TEST_SAMPLES) {
		pool_remove(pool, handlers[i]);
	}

	array_clear(indices);
	Loop(i, TEST_SAMPLES) {
		values[i].a = rand_u32(0, TEST_SAMPLES);
		values[i].b = rand_u32(0, TEST_SAMPLES);
	};
	Loop(i, TEST_SAMPLES) {
		handlers[i] = pool_push(pool, values[i]);
	}
	Loop(i, TEST_SAMPLES) {
		AssertAlways(MemMatchStruct(&values[i], &pool_get(pool, handlers[i])));
	}
	Loop(i, TEST_SAMPLES) array_push(indices, (u32)i);
	rand_shuffle(slice(indices));
	Loop(i, TEST_SAMPLES) {
		pool_remove(pool, handlers[i]);
	}
}

void test_id_pool() {
	Scratch scratch;
	{
		DIdPool id_pool = id_pool_make(scratch);
		Array<u32, TEST_SAMPLES> arr = {};
		Loop(i, TEST_SAMPLES) {
			u32 id = id_pool_push(id_pool);
			array_push(arr, id);
		}
		rand_shuffle(slice(arr));
		Loop(i, arr.count) {
			id_pool_remove(id_pool, arr[i]);
		}
		Array<u32, TEST_SAMPLES> new_arr = {};
		Loop(i, arr.count) {
			u32 id = id_pool_push(id_pool);
			array_push(new_arr, id);
		}
		Loop(i, arr.count) {
			b32 exists = false;
			Loop(j, arr.count) {
				if(arr[i] == new_arr[j]) {
					AssertAlways(exists == false);
					exists = true;
				}
			}
			AssertAlways(exists);
		}
		Loop(i, arr.count) {
			id_pool_remove(id_pool, new_arr[i]);
		}
	}

	{
		IdPool<TEST_SAMPLES> static_id_pool = {};
		id_pool_init(static_id_pool);
		Array<u32, TEST_SAMPLES> arr = {};
		Loop(i, TEST_SAMPLES) {
			u32 id = id_pool_push(static_id_pool);
			array_push(arr, id);
		}
		rand_shuffle(slice(arr));
		Loop(i, arr.count) {
			id_pool_remove(static_id_pool, arr[i]);
		}
		Array<u32, TEST_SAMPLES> new_arr = {};
		Loop(i, arr.count) {
			u32 id = id_pool_push(static_id_pool);
			array_push(new_arr, id);
		}
		Loop(i, arr.count) {
			b32 exists = false;
			Loop(j, arr.count) {
				if(arr[i] == new_arr[j]) {
					AssertAlways(exists == false);
					exists = true;
				}
			}
			AssertAlways(exists);
		}
		Loop(i, arr.count) {
			id_pool_remove(static_id_pool, new_arr[i]);
		}
	}
}

void test_profiler_bar() {
	ProfFunc;
	{
		ProfBlock("block in bar");
		os_sleep_ms(1);
	}
	os_sleep_ms(2);
}

void test_profiler_der() {
	ProfFunc;
	os_sleep_ms(10);
}

void test_profiler_die(i32 i) {
	ProfFunc;
	os_sleep_ms(1);
	if(--i) {
		test_profiler_die(i);
	}
}

// unit_local void test_profile_print_time_elapsed(u64 total_tsc_elapsed, ProfileAnchor anchor) {
//   Scratch scratch;
//   String label_c = push_str_copy(scratch, anchor.label);
//   f64 percent = 100.0 * ((f64)anchor.tsc_elapsed_exclusive / (f64)total_tsc_elapsed);
//   print("  %s[%u64]: %u64 (%.2f%%)", label_c.str, anchor.hit_count, anchor.tsc_elapsed_exclusive, percent);
//   if(anchor.tsc_elapsed_inclusive != anchor.tsc_elapsed_exclusive) {
//     f64 percent_with_children = 100.0 * ((f64)anchor.tsc_elapsed_inclusive / (f64)total_tsc_elapsed);
//     print(", %.2f%% w/children", percent_with_children);
//   }
//   print(")\n");
// }

// unit_local void test_profiler_print() {
	// u64 cpu_freq = cpu_frequency();
	// u64 total_cpu_elapsed = g_st->profiler.prev_tsc_elapsed;
	// if(cpu_freq) {
	//   print("\nTotal time: %0.4fms (CPU freq %lu)\n", 1000.0 * (f64)total_cpu_elapsed / (f64)cpu_freq, cpu_freq);
	// }
	// Slice<ProfileAnchor> anchors = profiler_get_current_frame_anchors();
	// Loop(anchor_idx, anchors.count) {
	//   ProfileAnchor anchor = anchors[anchor_idx];
	//   if(anchor.tsc_elapsed_inclusive) {
	//     test_profile_print_time_elapsed(total_cpu_elapsed, anchor);
	//   }
	// }
// }

void test_profiler() {
	// profiler_begin();
	test_profiler_bar();
	// test_profiler_bar();
	// test_profiler_der();
	// test_profiler_die(10);
}

void test_sort() {
	Scratch scratch;
	{
		Info("insert");
		i32 arr[] = {0, -4, -3, 7, 3};
		sort_insert(slice(arr), [](var a, var b) { return a < b; });
		LoopArray (i, arr) {
			print("%i ", arr[i]);
		}
		print("\n");
	}
	{
		Info("quick");
		i32 arr[] = {0, -4, -3, 7, 3};
		sort_quick(slice(arr), [](var a, var b) { return a < b;});
		LoopArray (i, arr) {
			print("%i ", arr[i]);
		}
		print("\n");
	}
	{
		Scratch scratch;
		Info("merge");
		i32 arr[] = {0, -4, -3, 7, 3};
		sort_merge(scratch, slice(arr), [](var a, var b) { return a < b;});
		LoopArray (i, arr) {
			print("%i ", arr[i]);
		}
		print("\n");
	}
	{
		Scratch scratch;
		Info("radix");
		i32 arr[] = {0, -4, -3, 7, 3};
		var entries = push_slice(scratch, SortEntry, ArrayCount(arr));
		LoopArray (i, arr) entries[i] = {u32(i), sort_i32_key_to_u32(arr[i])};
		sort_radix(entries);
		LoopArray (i, arr) {
			print("%i ", arr[entries[i].idx]);
		}
		print("\n");
	}

	u32 counts[] = {32, 64, 128, 512, KB(1), KB(10), KB(100), MB(1)};
	Slice<u32> arrs[ArrayCount(counts)];
	LoopArray (i, counts) {
		arrs[i] = push_slice(scratch, u32, counts[i]);
		Loop(j, counts[i]) {
			arrs[i][j] = rand_i32();
		}
	}
	print("\n/////////////////\n");
	Info("\nQuick test:");
	Loop(i, 2) {
		LoopArray (i, counts) {
			Info("Count %i", counts[i]);
			rand_shuffle(arrs[i]);
			{
				u64 s = cpu_now();
				sort_quick(arrs[i], [](var a, var b) {return a < b;});
				Info("%fms", ms_from_tsc(cpu_now()-s));
			}
		}
	}
	Info("\nmerge test:");
	Loop(i, 2) {
		LoopArray (i, counts) {
			Scratch scratch;
			Info("Count %i", counts[i]);
			rand_shuffle(arrs[i]);
			{
				u64 s = cpu_now();
				sort_merge(scratch, arrs[i], [](var a, var b) {return a < b;});
				Info("%fms", ms_from_tsc(cpu_now()-s));
			}
		}
	}
	Info("\nradix test:");
	Loop(i, 2) {
		LoopArray (i, counts) {
			Scratch scratch;
			Info("Count %i", counts[i]);
			rand_shuffle(arrs[i]);
			var entries = push_slice(scratch, SortEntry, counts[i]);
			Loop(j, counts[i]) entries[j] = {u32(j), arrs[i][j]};
			{
				u64 s = cpu_now();
				Scratch scratch;
				sort_radix(entries);
				Info("%fms", ms_from_tsc(cpu_now()-s));
			}
		}
	}
}

void test_js() {
	Scratch scratch;
	String d = R"(
	{
		"name": "cube",
		"visible": true,
		"pos": [1.0, 2.0, 3.0],
		"material": {
			"color": [1.0, 0.0, 0.0],
			"roughness": 0.5
		}
	}
	)";

	{
		JsParser p = js_parse_make(scratch, d);
		JsObj root = js_parse(p).obj;
		String name = {}; AssertOk(js_str(root, "name", &name));
		Info("%s", name);
		b32 visible = 0; AssertOk(js_bool(root, "visible", &visible));
		Info("%u", visible);
		Slice<JsVal> pos = {}; AssertOk(js_array(root, "pos", &pos));
		Loop(i, pos.count) {
			Info("%f", pos[i].number);
		}
		{
			JsObj material = {}; AssertOk(js_obj(root, "material", &material));
			Slice<JsVal> color = {}; AssertOk(js_array(material, "color", &color));
			Loop(i, color.count) {
				Info("%f", color[i].number);
			}
			f64 roughness = 0; AssertOk(js_f64(material, "roughness", &roughness));
			Info("%f", roughness);
		}
	}
}

void test_co1(Coroutine& co, f32 dt) {
	co_begin(co);

	Info("child");
	co_wait(1);
	co_yield();
	Info("child waits");
	co_wait(1);

	co_end();
}

void test_co(Coroutine& co, f32 dt) {
	f32 wait_time = 1;
	var& a = co_var(co, u32);
	co_begin(co);

	Info("start");
	co_wait(wait_time);
	co_yield();

	Info("waited 0, %i", a++);
	co_wait(wait_time);
	co_call(test_co1(co, dt));
	Info("waited 1, %i", a);
	co_wait(wait_time);
	Info("waited 2, %i", a);

	co_end();
}

void test() {
	ProfFunc;
	// test_sort();
	// os_exit(0);
	test_alloc();
	test_arena_alloc();
	test_tlsf_oob_alloc();
	test_tlsf_oob_alloc();
	test_object_pool();
	// test_handle_darray();
	test_id_pool();
}

void debug_window_apply_state(DebugWindow& win) {
	if(win.toggle_fullscreen) {
		if(win.fullscreen) {
			win.fullscreen = false;
			ImGui::SetNextWindowPos(win.pos);
			ImGui::SetNextWindowSize(win.size);
			win.flags = NoFlags;
		} else {
			win.fullscreen = true;
			ImGui::SetNextWindowPos(ImVec2(0, 0));
			ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
			win.flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings;
		}
		win.toggle_fullscreen = false;
	}
}

void debug_window_track_state(DebugWindow& win) {
	if(!win.fullscreen) {
		win.pos = ImGui::GetWindowPos();
		win.size = ImGui::GetWindowSize();
	}
}

void debug_window_toggle_fullscreen(DebugWindow& win) {
	win.toggle_fullscreen = 1;
}

void dev_init() {
	var& g = *st;
	g.prof_win = {
		.win.open = false,
		.root_cam = {.zoom = 1, .zoom2 = v2(1)},
		.frames_cam = {.zoom = 1, .zoom2 = v2(1)},
		.launch_cam = {.zoom = 1, .zoom2 = v2(1)},
		.mem_cam = {.zoom = 1, .zoom2 = v2(1)},
	};
	g.imgui_demo_open = false;
	imgui_init();
	g.prof_win.colors = {
		.work = ColorGreyDark,
		.sleep = ColorGreenUi,
		.job = ColorOrangeUi,
		.async = ColorBlueUi,
		.current_frame = ColorGrey3,
		.frame_ok = ColorGreen,
		.frame_warn = ColorYellow,
		.frame_bad = ColorRed,
		.mem_used = ColorGreenUi,
		.mem_committed = ColorBlueUi,
		.mem_cap = ColorRedUi,
	};
	
	array_push(g.windows, {
		.name = str_copy(g.arena, "game"),
		.chord = ImGuiMod_Ctrl | ImGuiKey_1,
		.chord_name = str_copy(g.arena, "Ctrl+1"),
		.op = WindowOp_Game,
		.focused = true
	});
	array_push(g.windows, {
		.name = str_copy(g.arena, "debug"),
		.chord = ImGuiMod_Ctrl | ImGuiKey_2,
		.chord_name = str_copy(g.arena, "Ctrl+2"),
		.op = WindowOp_Profiler,
	});
}

f32 light_rad_min = 300;
f32 light_rad_max = 600;

void dev_update() {
	ProfFunc;
	Scratch scratch;
	var& g = *st;
	if(os_key_pressed(Key_F1)) g.prof_win.win.open = !g.prof_win.win.open;
	if(os_key_pressed(Key_F2)) g.imgui_demo_open = !g.imgui_demo_open;
	if(os_key_pressed(Key_F3)) g.game_win.open = !g.game_win.open;

	var& io = ImGui::GetIO();
	if(io.WantCaptureKeyboard) {
		g.game_input = false;
		if(os_key_down(Key_Ctrl) && os_key_pressed(Key_L)) ImGui::SetWindowFocus(null);
	} else g.game_input = true;
	
	{
		var window_toggle = [](WindowDef& w) {
			if (!w.open)         { w.open = true; w.focus_next = true; }
			else if (!w.focused) { w.focus_next = true; }
			else                 { w.open = false; }
		};
		
		///////////////////////////////////
		// Hotkeys
		{
			// RouteGlobal: works regardless of which window has focus (ImGui 1.90.x+)
			Loop(i, g.windows.count) {
				if(g.windows[i].chord && ImGui::Shortcut(g.windows[i].chord, ImGuiInputFlags_RouteGlobal)) {
					window_toggle(g.windows[i]);
				}
			}
			if(ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_P, ImGuiInputFlags_RouteGlobal)) {
				g.open_palette = true;
			}
			if(ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_I, ImGuiInputFlags_RouteGlobal)) {
				Loop(i, g.windows.count) {
					g.windows[i].open = true;
				}
			}
			if(ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_O, ImGuiInputFlags_RouteGlobal)) {
				Loop(i, g.windows.count) {
					g.windows[i].open = false;
				}
			}
		}

		///////////////////////////////////
		// Main menu bar
		{
			ImGuiBeginMainMenuBar() {
				Loop(i, g.windows.count) {
					var& w = g.windows[i];
					if(ImGui::MenuItem(str_to_c(w.name))) window_toggle(w);
					if(ImGui::IsItemHovered()) ImGui::SetItemTooltip("%s", ImGui::GetKeyChordName(w.chord));
				}
				if(ImGui::MenuItem("Show all")) {
					for(var& w : g.windows) w.open = true;
				}
				if(ImGui::MenuItem("Hide all", "Ctrl+Shift+H")) {
					for(var& w : g.windows) w.open = false;
				}
				if(ImGui::MenuItem("Dear Demo")) {
					g.show_dear_demo = !g.show_dear_demo;
				}
				ImGui::Text("game input %s", g.game_input ? "on" : "off");
			}
		}

		///////////////////////////////////
		// Palette
		{
			if(g.open_palette) {
				ImGui::OpenPopup("##palette");
				g.open_palette = false;
			}
			ImGuiViewport* vp = ImGui::GetMainViewport();
			ImGui::SetNextWindowPos({vp->GetCenter().x, vp->Pos.y + vp->Size.y * 0.15f}, 0, {0.5f, 0.0f});
			ImGui::SetNextWindowSize({460, 0});
			ImGuiBeginPopup("##palette", ImGuiWindowFlags_NoMove) {
				local_persist char query[64];
				if(ImGui::IsWindowAppearing()) {
					query[0] = 0;
					ImGui::SetKeyboardFocusHere();
				}
				ImGui::InputTextWithHint("##q", "Type a window name...", query, sizeof(query));
				SortEntry entries[g.windows.count];
				Loop(i, g.windows.count) entries[i] = {u32(i), fuzzy_score(query, g.windows[i].name)};
				sort_radix_msd(Slice(entries, g.windows.count));
				i32 chosen = -1;
				Loop(i, g.windows.count) {
					var& w = g.windows[entries[i].idx];
					if(ImGui::Button(str_to_c(w.name))) chosen = entries[i].idx;
					if(w.open) {
						ImGui::SameLine();
						ImGui::TextDisabled("(open)");
					}
					if(w.chord) {
						const char* chord_name = ImGui::GetKeyChordName(w.chord);
						ImGui::SameLine(ImGui::GetContentRegionAvail().x - imgui_calc_text_size(chord_name).x + ImGui::GetCursorPosX());
						ImGui::TextDisabled("%s", chord_name);
					}
				}
				if(ImGui::IsKeyPressed(ImGuiKey_Enter)) chosen = entries[0].idx;
				if(ImGui::IsKeyPressed(ImGuiKey_Escape)) ImGui::CloseCurrentPopup();
				if(chosen >= 0) {
					g.windows[chosen].open = true;
					g.windows[chosen].focus_next = true;
					ImGui::CloseCurrentPopup();
				}
			}
		}
		
		///////////////////////////////////
		// Draw windows
		{
			Loop(i, g.windows.count) {
				var& w = g.windows[i];
				if(!w.open) {
					w.focused = false;
					continue;
				}
				if(w.focus_next) {
					ImGui::SetNextWindowFocus();
					w.focus_next = false;
				}
				ImGuiWindowFlags flags = 0;
				if(w.fullscreen) {
					var vp = ImGui::GetMainViewport();
					ImGui::SetNextWindowPos(vp->Pos);
					ImGui::SetNextWindowSize(vp->Size);
					flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings;
				}
				if(w.toggle_fullscreen) {
					w.toggle_fullscreen = false;
					if(w.fullscreen) {
						w.fullscreen = false;
						ImGui::SetNextWindowPos(w.pos);
						ImGui::SetNextWindowSize(w.size);
						flags = 0;
					} else {
						w.fullscreen = true;
					}
				}
				ImGuiBegin(str_to_c(w.name), (bool*)&w.open, w.flags) {
					if(!w.fullscreen) {
						w.pos = ImGui::GetWindowPos();
						w.size = ImGui::GetWindowSize();
					}
					if(ImGui::IsWindowFocused() && ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_0)) w.open = false;
					if(ImGui::IsWindowFocused() && ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_9)) w.toggle_fullscreen = true;
					switch(w.op) {
						case WindowOp_Game: {
							if(ImGui::Button("save state")) {
								save_game_state();
							}
							if(ImGui::Button("load state")) {
								load_game_state();
							}
							ImGui::DragFloat3("cam pos", g.cam.pos.v);
							ImGui::Text("cam rot x:%f y:%f z:%f yaw: %f pitch: %f", g.cam.dir.x, g.cam.dir.y, g.cam.dir.z, g.cam.yaw, g.cam.pitch);
							ImGui::DragFloat("cam vel fric", &g.cam.vel_friction, 0.1, 0, 100);

							imgui_image(g.textures_ids[Texture_Dummy], v2(100));
							
							var& l = pool_get(g.lights, g.light);
							imgui_color_edit("light col", &l.color);
							local_persist V4 c;
							ImGui::ColorEdit3("local col", c.v);

							ImGui::DragFloat3("light pos", l.pos.v, 0.1);
							ImGui::DragFloat("light range", &l.rad);
							ImGui::Text("lights count %u", g.lights_count);
							ImGui::DragInt("add lights count", &g.add_lights_count);
							ImGui::DragFloat("min rad light", &light_rad_min);
							ImGui::DragFloat("max rad light", &light_rad_max);
							if(ImGui::Button("make lights")) {
								make_lights(g.add_lights_count, V2{light_rad_min, light_rad_max});
							}
							if(ImGui::Button("clear lights")) {
								pool_clear(g.lights);
								g.lights_count = 0;
								MemZeroArray(g.lights.pool.data, MaxLights-1);
							}
							ImGui::DragFloat("ambient", &g.ambient, 0.01, 0, 1);
						}break;
						case WindowOp_Profiler: {
							var& prof = prof_st;
							u64 tsc_sum = 0;
							u64 tsc_min = U64_MAX;
							u64 tsc_max = 0;
							Loop(i, ProfHistoryCount) {
								var frame_tsc = prof.frames_tsc[i];
								u64 elapsed = rng1u64_dim(frame_tsc);
								tsc_sum += elapsed;
								tsc_max = Max(tsc_max, elapsed);
								tsc_min = Min(tsc_min, elapsed);
							}
							f32 avg_time = ms_from_tsc(tsc_sum / ProfHistoryCount);
							f32 min_time = ms_from_tsc(tsc_min);
							f32 max_time = ms_from_tsc(tsc_max);
							imgui_text("%.1f fps %.1fms min %.1f, max %.1f, CPU %.1fGhz", 1000/avg_time, avg_time, min_time, max_time, f64(cpu_frequency) / Billion(1));
							ImGui::SameLine();
							if(ImGui::Button(prof.paused ? "unpause" : "pause")) {
								prof.paused = !prof.paused;
							}
							
							u32 bg_text_col = u32_from_rgba({0.5f,0.5f,0.5f,1.0f});
							u32 fg_text_col = u32_from_rgba({0.9f,0.9f,0.9f,1.0f});
							f32 timeline_max_time = 200;
							f32 bar_pad = 2;
							local_persist f32 timeline_scale = 5;
							local_persist V2 timeline_off;
							ImGui::DragFloat("scale", &timeline_scale, 0.01, 0.1, 10);
							ImGui::DragFloat2("scale", timeline_off.v);

							Rng2 timeline_rect = rng2_make(ImGui::GetCursorScreenPos(), ImGui::GetContentRegionAvail());
							V2 cursor = timeline_rect.min + timeline_off;
							V2 size_actual = rng2_dim(timeline_rect);
							f64 timeline_width = size_actual.x * timeline_scale;
							f64 ms_to_ticks = f64(cpu_frequency) / Thousand(1);
							f64 ticks_to_ms = 1/ms_to_ticks;
							f64 ticks_to_pixels = timeline_width / (ms_to_ticks * timeline_max_time);
							u32 history_count = Min(prof.cur_frame, ProfHistoryCount);
							u32 history_start = prof.cur_frame - history_count;
							var first_tsc = prof.frames_tsc[(history_start - ProfHistoryCount) % ProfHistoryCount];
							var draw = ImGui::GetWindowDrawList();
							
							f32 bar_height = 20;
							imgui_draw_rect_filled(draw, {timeline_rect.min, rng2_top_right(timeline_rect) + V2{0,bar_height}}, u32_from_rgba({0,0,0,0.1f}));
							imgui_draw_rect(draw, {timeline_rect.min, rng2_top_right(timeline_rect) + V2{0,bar_height}}, u32_from_rgba({1,1,1,0.4f}));
							f32 min_dist_interval = 80.0f;
							f32 ms_width = ms_to_ticks * ticks_to_pixels;
							f32 interval_size = ceil_to(min_dist_interval / ms_width, 0.5f);
							u32 marker_idx = 0;
							for(f32 interval_time = 0; interval_time < timeline_max_time; interval_time += interval_size, marker_idx++) {
								f32 x0 = interval_time * ms_width;
								V2 tick_pos = V2{cursor.x + x0, timeline_rect.min.y};
								draw->AddLine(tick_pos + V2{0,bar_height/2}, tick_pos + V2{0,bar_height}, bg_text_col);
								imgui_draw_text(draw, tick_pos+V2{0.5,0}, bg_text_col, "%.1f ms", interval_time);
								if(marker_idx % 2 == 0) {
									imgui_draw_rect_filled(draw, {tick_pos, tick_pos + V2{interval_size*ms_width, timeline_rect.max.y}}, u32_from_rgba({1,1,1,0.02f}));
								}
							}
							cursor.y += bar_height;

							b32 first_time = true;
							ImGuiPushClipRect(timeline_rect) Loop(k, Thread_WorkerCount+1) {
								String name = {};
								if(k == 0) name = "Main Thread";
								else name = strf(scratch, "Worker %i", k-1);
								imgui_draw_rect_filled(draw, {V2{timeline_rect.min.x, cursor.y}, V2{timeline_rect.max.x, cursor.y+bar_height}}, u32_from_rgba(v4(v3(0.3f),0.3f)));
								imgui_draw_text(draw, V2{timeline_rect.min.x, cursor.y}, bg_text_col, name);
								cursor.y += bar_height;
								var& track = prof.tracks[k];
								u32 track_depth = 0;

								Loop(i, history_count) {
									u32 frame_idx = (history_start - ProfHistoryCount + i) % ProfHistoryCount;
									var range = track.events_ranges[frame_idx];
									var frame_tsc = prof.frames_tsc[frame_idx];
									Rng2 rect = rng2_shift({V2{f32((frame_tsc.min - first_tsc.min) * ticks_to_pixels), timeline_rect.min.y}, V2{f32((frame_tsc.max - first_tsc.min) * ticks_to_pixels), timeline_rect.max.y}}, V2{cursor.x});
									if(!rng2_intersect(timeline_rect, rect)) continue;
									if((i % 2 == 0) && first_time) {
										imgui_draw_rect_filled(draw, rect, u32_from_rgba(v4(0.3)));
									}
									LoopRange(j, range) {
										var event = track.events.data[j % ProfEventCount];
										track_depth = Max(track_depth, event.depth+1);
										f32 start = (event.tsc_start - first_tsc.min) * ticks_to_pixels;
										f32 end = (event.tsc_end - first_tsc.min) * ticks_to_pixels;
										f32 bar_h = 20;
										f32 y = event.depth * bar_h;
										Rng2 rect = rng2_shift({V2{start, y}, V2{end, y+bar_h}}, cursor);
										if(rng2_intersect(timeline_rect, rect)) {
											V4 col = rgba_from_hsva({f32(hash(event.name))/U64_MAX, 0.6f, 0.5f, 1});
											V4 col_bottom = v4_hadamard(col, {0.8f, 0.8f, 0.8f, 1.0f});

											f32 max_pad_x = Max(rng2_width(rect) / 2 - 1, 0);
											V2 pad = {Min(max_pad_x, bar_pad), bar_pad};
											imgui_draw_rect_filled_multi_color(draw, rng2_pad(rect, -pad), u32_from_rgba(col), u32_from_rgba(col), u32_from_rgba(col_bottom), u32_from_rgba(col_bottom));
											
											f64 ms = (event.tsc_end - event.tsc_start) * ticks_to_ms;
											if(rng2_width(rect) > 20.0f) {
												String bar_text = event.name;
												V2 text_size = imgui_calc_text_size(bar_text);
												V2 text_pos = rect.min;
												if(text_size.x * 2 < rng2_width(rect)) {
													bar_text = strf(scratch, "%s (%.2f ms)", event.name, ms);
													text_size = imgui_calc_text_size(bar_text);
													text_pos = rng2_align_dim_at_center(rect, text_size).min;
												}
												rect = rng2_pad(rect, {-2,0});
												ImGuiPushClipRect(rect) imgui_draw_text(draw, text_pos, fg_text_col, bar_text);
											}
										}
									}
								}
								first_time = false;
								cursor.y += bar_height * track_depth;
							}

							if(ImGui::IsWindowHovered()) {
								f32 zoom_dt = 0;
								if(ImGui::IsKeyDown(ImGuiKey_LeftCtrl)) {
									zoom_dt += ImGui::GetIO().MouseWheel / 5;
								}
								if(zoom_dt != 0) {
									f32 log_scale = Loge(timeline_scale) + zoom_dt;
									f32 new_scale = Clamp(Exp(log_scale), 0.02, 10000);
									f32 scale_factor = new_scale / timeline_scale;
									timeline_scale = new_scale;
									V2 mouse_pos = ImGui::GetMousePos() - timeline_rect.min;
									timeline_off.x = mouse_pos.x - (mouse_pos.x - timeline_off.x) * scale_factor;
								} else {
									timeline_off += V2{ImGui::GetIO().MouseWheelH, ImGui::GetIO().MouseWheel} * 10;
								}
							}

						}break;
					}
					w.focused = ImGui::IsWindowFocused(ImGuiFocusedFlags_ChildWindows);
				}
			}
		}
	}
	
	if(g.show_dear_demo) ImGui::ShowDemoWindow((bool*)&g.show_dear_demo);

	///////////////////////////////////
	// Profiler
	{
		struct  {
			f32 tabs_height = 30;
			f32 top_bar_height = 48;
			f32 thread_name_text_size = 20;
			f32 time_bar_text_size = 15;
			f32 bar_height = 30;
			f32 thread_height_off = 200;
			f32 bar_race_height = 10;
		}l;

		ProfBlock("Profiler");
		var& prof = prof_st;
		var& prof_win = g.prof_win;

		// Avg, min, max
		// u64 tsc_elapsed_sum = 0;
		// u64 tsc_elapsed_max = 0;
		// u64 tsc_elapsed_min = U64_MAX;
		// for(var frame : prof.frames_times) {
		// 	u64 elapsed = frame.tsc_end - frame.tsc_start;
		// 	tsc_elapsed_sum += elapsed;
		// 	tsc_elapsed_max = Max(tsc_elapsed_max, elapsed);
		// 	tsc_elapsed_min = Min(tsc_elapsed_min, elapsed);
		// }
		// f32 frame_avg_time = ms_from_tsc(tsc_elapsed_sum / ProfHistoryNum);
		// f32 frame_max_time = ms_from_tsc(tsc_elapsed_max);
		// f32 frame_min_time = ms_from_tsc(tsc_elapsed_min);

		// Prev frame
		// ProfFrame prev_frame = prof_get_prev_frame();
		// u64 prev_frame_tsc_start = prev_frame.frame_time.tsc_start;
		// u64 prev_frame_tsc_end = prev_frame.frame_time.tsc_end;
		// u64 prev_frame_tsc_elapsed = prev_frame_tsc_end - prev_frame_tsc_start;
		ProfColors colors = prof_win.colors;
		// if(os_key_is_pressed(Key_H)) {
		// 	ImGui::SetNextWindowFocus(); 
		// }
		if(prof_win.win.open) {
			debug_window_apply_state(prof_win.win);
			ImGuiBegin("Profiler", null, prof_win.win.flags) {
				debug_window_track_state(prof_win.win);
				if(os_key_pressed(Key_1)) prof_win.active_tab = ProfileTabActive_Root;
				if(os_key_pressed(Key_2)) prof_win.active_tab = ProfileTabActive_Frames;
				if(os_key_pressed(Key_3)) prof_win.active_tab = ProfileTabActive_Time;
				if(os_key_pressed(Key_4)) prof_win.active_tab = ProfileTabActive_LaunchTime;
				if(os_key_pressed(Key_5)) prof_win.active_tab = ProfileTabActive_Memory;
				if(os_key_pressed(Key_P)) prof.paused = !prof.paused;
				if(ImGui::IsWindowHovered() && os_key_pressed(Key_V)) {
					debug_window_toggle_fullscreen(prof_win.win);
				}
				var draw = ImGui::GetWindowDrawList();
				Rng2 win_rect = rng2_make(ImGui::GetCursorScreenPos(), ImGui::GetContentRegionAvail());
				ImGuiPushClipRect2(win_rect);
				ImGuiBeginTabBar("MyTabBar") {
					rng2_cut_top(&win_rect, l.tabs_height);
					var top_bar_rect = rng2_cut_top(&win_rect, l.top_bar_height);
					var info_rect = win_rect;
					ImGui::SetCursorScreenPos(top_bar_rect.min);
					// local_persist f32 fps;
					// if(time_now_tick(0.1f)) fps = 1000 / ms_from_tsc(prev_frame_tsc_elapsed);
					// imgui_text("%.1ffps %.1fms CPU %.1fGhz, Recording: %s", fps, ms_from_tsc(prev_frame_tsc_elapsed), (f64)cpu_frequency / Billion(1), prof.paused ? S("off") : S("on"));
					// imgui_text("avg %.1fms, max %.1f, min %.1f", frame_avg_time, frame_max_time, frame_min_time);

					///////////////////////////////////
					// Tab mouse click
					var tab_mouse_click_handle = [&](ProfTabActive tab) {
						Rng2 tab_rect = {ImGui::GetItemRectMin(), ImGui::GetItemRectMax()};
						if(os_mouse_is_button_pressed(MouseButton_Left)) {
							if(rng2_contains(tab_rect, os_mouse_pos())) switch(tab) {
								case ProfileTabActive_Root: prof_win.active_tab = ProfileTabActive_Root; break;
								case ProfileTabActive_Frames: prof_win.active_tab = ProfileTabActive_Frames; break;
								case ProfileTabActive_Time: prof_win.active_tab = ProfileTabActive_Time; break;
								case ProfileTabActive_LaunchTime: prof_win.active_tab = ProfileTabActive_LaunchTime; break;
								case ProfileTabActive_Memory: prof_win.active_tab = ProfileTabActive_Memory; break;
							}
						}
					};

					var draw_thread_names = [&](Rng2 rect, Camera2 cam) {
						f32 thread_height = 200;
						f32 thread_height_offset = 0;
						f32 text_height_off = -30;
						String str = strf(scratch, "Main thread");
						V2 text_pos = {0, text_height_off};
						text_pos = {rect.min.x, world_to_screen2(cam, text_pos, rect.min).y};
						imgui_draw_text(draw, l.thread_name_text_size, text_pos, ColorWhite, str);
						Loop(i, Thread_WorkerCount) {
							thread_height_offset += thread_height;
							String str = strf(scratch, "Worker %i", i);
							V2 text_pos = {0, thread_height_offset + text_height_off};
							text_pos = {rect.min.x, world_to_screen2(cam, text_pos, rect.min).y};
							imgui_draw_text(draw, l.thread_name_text_size, text_pos, ColorWhite, str);
						}
					};

					// var draw_frame_graph = [&](Rng2 info_rect, Slice<Slice<ProfAnchor>> slices, ProfFrameTime time, f32 width_off, Camera2 cam, b32 wrap = false) {
					// 	ProfFunc;
					// 	Scratch scratch;
					// 	Loop(i, slices.count) {
					// 		var anchors = slices[i];
					// 		u64 tsc_elapsed = time.tsc_end - time.tsc_start;
					// 		for(var anchor : anchors) {

					// 			// Handle async anchors
					// 			if(wrap) {
					// 				if(anchor.tsc_end == 0) {
					// 					anchor.tsc_elapsed_excl = time.tsc_end - anchor.tsc_start;
					// 					anchor.tsc_end = time.tsc_end;
					// 				}
					// 				if(anchor.tsc_start < time.tsc_start) {
					// 					anchor.tsc_start = time.tsc_start;
					// 				}
					// 			} else if(anchor.tsc_end == 0) continue;
					// 			 af32 width = remap_f64(anchor.tsc_end-anchor.tsc_start, tsc_elapsed, rng2_width(info_rect));
					// 			f32 start_off = remap_f64(anchor.tsc_start, time.tsc_start, time.tsc_end, 0, rng2_width(info_rect));
					// 			Rng2 item_rect = rng2_make(V2{start_off, anchor.depth*l.bar_height}, V2{width, l.bar_height});

					// 			// Offset
					// 			item_rect = rng2_shift(item_rect, V2{width_off, l.thread_height_off * i});

					// 			// To Screen
					// 			item_rect.min = world_to_screen2(cam, item_rect.min, info_rect.min);
					// 			item_rect.max = world_to_screen2(cam, item_rect.max, info_rect.min);

					// 			///////////////////////////////////
					// 			// Draw
					// 			u32 color = {};
					// 			String str = {};
					// 			switch(anchor.type) {
					// 				InvalidDefaultCase;
					// 				case ProfType_Default: {
					// 					color = colors.work;
					// 					str = "work";
					// 				}break;
					// 				case ProfType_Sleep: {
					// 					color = colors.sleep;
					// 					str = "sleep";
					// 				}break;
					// 				case ProfType_Worker: {
					// 					color = colors.job;
					// 					str = "job";
					// 				}break;
					// 				case ProfType_Async: {
					// 					color = colors.async;
					// 					str = "async";
					// 				}break;
					// 			}
					// 			imgui_draw_rect_filled(draw, item_rect, color);
					// 			imgui_draw_rect(draw, item_rect, ColorGreyLight);
					// 			if(rng2_contains(item_rect, os_mouse_pos())) ImGuiBeginToolTip() {
					// 				imgui_text("Label: %s", anchor.label);
					// 				imgui_text("Percent: %f%%", rng2_dim(item_rect).x / rng2_dim(info_rect).x * 100);
					// 				imgui_text("Time: %fms", tsc_to_ms(anchor.tsc_end - anchor.tsc_start));
					// 				imgui_text("Time exclusive: %fms", tsc_to_ms(anchor.tsc_elapsed_excl));
					// 				imgui_text("Type: %s", str);
					// 			}

					// 			// Text
					// 			str = strf(scratch, "%s %.3f", anchor.label, tsc_to_ms(anchor.tsc_end - anchor.tsc_start));
					// 			V2 text_size = imgui_calc_text_size(str);
					// 			if(rng2_dim(item_rect).x < 30.1 || cam.zoom2.y < 0.3) {
					// 				continue;
					// 			}
					// 			V2 text_pos = {};
					// 			if(text_size.x > rng2_dim(item_rect).x) {
					// 				text_pos.x = item_rect.min.x;
					// 				text_pos.y = rng1_align_center(rng2_rng_y(item_rect), text_size.y);
					// 			} else {
					// 				text_pos = rng2_align_dim_at_center(item_rect, text_size).min;
					// 			}
					// 			ImGuiPushClipRect2(item_rect);
					// 			imgui_draw_text(draw, l.time_bar_text_size, text_pos, ColorWhite, str);
					// 		}
					// 	}
					// };

					///////////////////////////////////
					// Root
					var active_tab = prof_win.active_tab;
					ImGuiBeginTabItem("root", active_tab == ProfileTabActive_Root ? ImGuiTabItemFlags_SetSelected : 0) {
						if(ImGui::IsWindowHovered()) {
							camera_zoom_and_pan(prof_win.root_cam, info_rect.min);
						}
						draw_thread_names(info_rect, prof_win.root_cam);
						// Slice<ProfAnchor> slices[ArrayCount(prof.prof_threads)] = {};
						// u32 idx = (current_frame-1) % ArrayCount(prof.frames_times);
						local_persist i32 frequency = 1;
						ImGui::SetCursorScreenPos(rng2_subrng_x01(top_bar_rect, {0.5,1}).min);
						ImGui::PushItemWidth((50));
						ImGui::DragInt("show freq", &frequency, 0.1f, 1, ProfHistoryCount); ImGui::SameLine();
						ImGui::DragInt("fps max", (i32*)&g.fps, 1.0f, 10, 2000); ImGui::SameLine();
						ImGui::SliderFloat("scale", &st->scale, 0.01, 1);
						ImGui::PopItemWidth();
						// idx /= ProfRecordHistoryNum/frequency;

						// Little bars
						// Rng2 race_bar_rect = rng2_cut_top(&info_rect, l.bar_race_height);
						// Loop(i, ArrayCount(prof.frames_times)) {
						// 	ProfFrameTime frame_time = prof.frames_times[i];
						// 	f32 ms = tsc_to_ms(frame_time.tsc_end - frame_time.tsc_start);
						// 	f32 width = rng2_width(race_bar_rect) / ArrayCount(prof.frames_times);
						// 	V2 max = race_bar_rect.min + V2(width * i + width, l.bar_race_height);
						// 	V2 s = {width, ms};
						// 	var rect = rng2_make(max - s, s);
						// 	if(rng2_contains(rect, os_mouse_pos())) {
						// 		if(os_mouse_is_button_pressed(MouseButton_Left)) {
						// 			prof_win.frames_cam.pos = V2(rng2_width(race_bar_rect) * i, 0);
						// 			prof_win.frames_cam.zoom2 = V2(1);
						// 			prof_win.frames_cam.zoom = 1;
						// 		}
						// 	}
						// 	Color color = {};
						// 	if(i == current_frame % ArrayCount(prof.frames_times)) {
						// 		color = colors.current_frame;
						// 	} else {
						// 		color = colors.frame_ok;
						// 		if(rng1_contains({17, 21}, ms)) {
						// 			color = colors.frame_warn;
						// 		} else if(ms >= 21) {
						// 			color = colors.frame_bad;
						// 		}
						// 	}
						// 	imgui_draw_rect_filled(draw, rect, color);
						// 	Color c = ColorGrey0;
						// 	c.a = 0.3f * 255;
						// 	imgui_draw_rect(draw, rect, c);
						// }

						// LoopArray(i, slices) slices[i] = slice(prof.prof_threads[i].recorded_anchors[idx]);
						// draw_frame_graph(info_rect, slice(slices), prof.frames_times[idx], 0, prof_win.root_cam, true);

						// Gpu flame graph
						{
							local_persist Gfx_ProfileFrame pf;
							if(time_now_tick(0.5f)) pf = st->gfx.cur_prof_frame;
							var& zones = pf.zones;
							f64 elapsed = pf.end_ms-pf.start_ms;
							f64 time_start = pf.start_ms;
							f64 time_end = pf.end_ms;
							f32 gpu_offset_height = -100;

							Rng2 item_rect = rng2_make(V2{}, V2{rng2_width(info_rect), l.bar_height});
							item_rect = rng2_shift(item_rect, V2{0, gpu_offset_height - l.bar_height});
							item_rect.min = world_to_screen2(prof_win.root_cam, item_rect.min, info_rect.min);
							item_rect.max = world_to_screen2(prof_win.root_cam, item_rect.max, info_rect.min);
							imgui_draw_rect_filled(draw, item_rect, colors.work);
							imgui_draw_rect(draw, item_rect, ColorGreyLight);

							{
								String str = strf(scratch, "gpu frame %.3f", elapsed);
								V2 text_size = imgui_calc_text_size(str);
								V2 text_pos = rng2_align_dim_at_center(item_rect, text_size).min;
								ImGuiPushClipRect2(item_rect);
								imgui_draw_text(draw, l.time_bar_text_size, text_pos, ColorWhite, str);
							}

							for(var zone : zones) {
								f32 width = remap_f64(zone.end - zone.start, elapsed, rng2_width(info_rect));
								f32 start_off = remap_f64(zone.start, time_start, time_end, 0, rng2_width(info_rect));
								Rng2 item_rect = rng2_make(V2{start_off, zone.depth*l.bar_height}, V2{width, l.bar_height});

								item_rect = rng2_shift(item_rect, V2{0, gpu_offset_height});

								item_rect.min = world_to_screen2(prof_win.root_cam, item_rect.min, info_rect.min);
								item_rect.max = world_to_screen2(prof_win.root_cam, item_rect.max, info_rect.min);

								imgui_draw_rect_filled(draw, item_rect, colors.work);
								imgui_draw_rect(draw, item_rect, ColorGreyLight);
								
								if(rng2_contains(item_rect, os_mouse_pos())) ImGuiBeginToolTip() {
									imgui_text("vert count: %u, frag count: %u, %.3fm", zone.vert_invocations, zone.frag_invocations, f64(zone.frag_invocations) / Million(1));
								}

								// Text
								String str = strf(scratch, "%s %.3f", zone.name, zone.end - zone.start);
								V2 text_size = imgui_calc_text_size(str);
								if(rng2_dim(item_rect).x < 30.1 || prof_win.root_cam.zoom2.y < 0.3) {
									continue;
								}
								V2 text_pos = {};
								if(text_size.x > rng2_dim(item_rect).x) {
									text_pos.x = item_rect.min.x;
									text_pos.y = rng1_align_center(rng2_rng_y(item_rect), text_size.y);
								} else {
									text_pos = rng2_align_dim_at_center(item_rect, text_size).min;
								}
								ImGuiPushClipRect2(item_rect);
								imgui_draw_text(draw, l.time_bar_text_size, text_pos, ColorWhite, str);
							}
						}
					}tab_mouse_click_handle(ProfileTabActive_Root);
					// ImGuiBeginTabItem("frames", active_tab == ProfileTabActive_Frames ? ImGuiTabItemFlags_SetSelected : 0) {
					// 	if(ImGui::IsWindowHovered()) {
					// 		camera_zoom_and_pan(prof_win.frames_cam, info_rect.min);
					// 	}
					// 	// Little bars
					// 	Rng2 race_bar_rect = rng2_cut_top(&info_rect, l.bar_race_height);
					// 	Loop(i, ArrayCount(prof.frames_times)) {
					// 		ProfFrameTime frame_time = prof.frames_times[i];
					// 		f32 ms = tsc_to_ms(frame_time.tsc_end - frame_time.tsc_start);
					// 		f32 width = rng2_width(race_bar_rect) / ArrayCount(prof.frames_times);
					// 		V2 max = race_bar_rect.min + V2(width * i + width, l.bar_race_height);
					// 		V2 s = {width, ms};
					// 		var rect = rng2_make(max - s, s);
					// 		if(rng2_contains(rect, os_mouse_pos())) {
					// 			if(os_mouse_is_button_pressed(MouseButton_Left)) {
					// 				prof_win.frames_cam.pos = V2(rng2_width(info_rect) * i, 0);
					// 				prof_win.frames_cam.zoom2 = V2(1);
					// 				prof_win.frames_cam.zoom = 1;
					// 			}
					// 		}
					// 		Color color = {};
					// 		if(i == current_frame % ArrayCount(prof.frames_times)) {
					// 			color = colors.current_frame;
					// 		} else {
					// 			color = colors.frame_ok;
					// 			if(rng1_contains({17, 21}, ms)) {
					// 				color = colors.frame_warn;
					// 			} else if(ms >= 21) {
					// 				color = colors.frame_bad;
					// 			}
					// 		}
					// 		imgui_draw_rect_filled(draw, rect, color);
					// 		var c = ColorGrey0;
					// 		c.a = 0.3f * 255;
					// 		imgui_draw_rect(draw, rect, c.a);
					// 	}
					// 	draw_thread_names(info_rect, prof_win.frames_cam);
					// 	// Draw graph per thread
					// 	LoopArray(j, prof.frames_times) {
					// 		Slice<ProfAnchor> slices[ArrayCount(prof.prof_threads)] = {};
					// 		LoopArray(i, prof.prof_threads) slices[i] = slice(prof.prof_threads[i].recorded_anchors[j]);
					// 		draw_frame_graph(info_rect, slice(slices), prof.frames_times[j], j * rng2_width(info_rect), prof_win.frames_cam);
					// 	}
					// }tab_mouse_click_handle(ProfileTabActive_Frames);

					///////////////////////////////////
					// Time
					// ImGuiBeginTabItem("time", active_tab == ProfileTabActive_Time ? ImGuiTabItemFlags_SetSelected : 0) {
					// 	var sort_entries = push_slice(scratch, SortEntry64, prev_frame.anchors.count);
					// 	Loop(i, sort_entries.count) sort_entries[i] = {u32(i), prev_frame.anchors[i].tsc_end - prev_frame.anchors[i].tsc_start};
					// 	sort_radix64_msd(sort_entries);
					// 	Loop(i, prev_frame.anchors.count) {
					// 		ProfEvent anchor = prev_frame.anchors[sort_entries[i].idx];
					// 		u64 elapsed = anchor.tsc_end - anchor.tsc_start;
					// 		f32 width = remap_f64(elapsed, prev_frame_tsc_elapsed, rng2_width(info_rect));
					// 		f32 height = 30;
					// 		var rect = rng2_make(info_rect.min+V2{0,height*i}, V2{width,height});
					// 		imgui_draw_rect_filled(draw, rect, ColorGreyDark);
					// 		imgui_draw_rect(draw, rect, ColorGreyLight);
					// 		V2 text_size = imgui_calc_text_size(anchor.label);
					// 		V2 pos = {
					// 			rect.min.x,
					// 			rng1_align_center(rng2_rng_y(rect), text_size.y),
					// 		};
					// 		imgui_draw_text(draw, pos, ColorWhite, anchor.label);
					// 		String ms_str = strf(scratch, "%.3fms", ms_from_tsc(elapsed));
					// 		pos = {
					// 			rng2_width(info_rect) * 0.92f,
					// 			info_rect.min.y + height * i,
					// 		},
					// 		imgui_draw_text(draw, pos, ColorWhite, ms_str);
					// 	}
					// }tab_mouse_click_handle(ProfileTabActive_Time);

					///////////////////////////////////
					// Launch
					// ImGuiBeginTabItem("launch", active_tab == ProfileTabActive_LaunchTime ? ImGuiTabItemFlags_SetSelected : 0) {
					// 	if(ImGui::IsWindowHovered()) {
					// 		camera_zoom_and_pan(prof_win.launch_cam, info_rect.min);
					// 	}
					// 	draw_thread_names(info_rect, prof_win.launch_cam);
					// 	Slice<ProfAnchor> slices[ArrayCount(prof.prof_threads)] = {};
					// 	LoopArray(i, prof.prof_threads) slices[i] = slice(prof.prof_threads[i].launch_anchors);
					// 	draw_frame_graph(info_rect, slice(slices), prof.launch_time, 0, prof_win.launch_cam, true);
					// }tab_mouse_click_handle(ProfileTabActive_LaunchTime);

					///////////////////////////////////
					// Memory
					ImGuiBeginTabItem("memory", active_tab == ProfileTabActive_Memory ? ImGuiTabItemFlags_SetSelected : 0) {
						if(ImGui::IsWindowHovered()) {
							camera_zoom_and_pan(prof_win.mem_cam, info_rect.min, true);
						}
						var mem_info_top = rng2_cut_top(&info_rect, 20);
						AllocatorInfoList infos = mem_track_info();
						var sort_entries = push_slice(scratch, SortEntry64, infos.count);
						u64 mem_usage = 0;
						u32 idx = 0;
						LoopNode(it, infos.first) {
							var& entry = sort_entries[idx++];
							entry.p = it;
							entry.sort_key = it->pos;
							mem_usage += it->cap;
						}
						sort_radix64_msd(sort_entries);
						u64 max_pos = ((AllocatorInfo*)sort_entries[0].p)->pos;
						f32 mem_levels[] = {KB(1), KB(10), KB(100), MB(1), MB(10), MB(100), GB(1)};
						DArray<AllocatorInfo*> mem_arrays[ArrayCount(mem_levels)] = {};
						for(var& arr : mem_arrays) arr = array_make<AllocatorInfo*>(scratch);
						u32 max_mem_level = 0;
						LoopArray(i, mem_levels) {
							if(max_pos < mem_levels[i]) { 
								max_mem_level = i;
								break;
							}
						}
						Loop(i, sort_entries.count) {
							var info = (AllocatorInfo*)sort_entries[i].p;
							u32 max_level = 0;
							LoopArray(j, mem_levels) {
								if(info->pos < mem_levels[j]) {
									max_level = j;
									break;
								}
							}
							array_push(mem_arrays[max_level], info);
						}
						f32 height_off = 0;
						LoopReverse(mem_idx, max_mem_level+1) {
							if(mem_arrays[mem_idx].count) {
								V2 rect_size = {50, 25};
								// var pos = rng1_align_center(rng2_rng_x(info_rect), rect_size.x);
								var pos = rng1_align_center(Rng1(0, rng2_width(info_rect)), rect_size.x);
								// var rect = rng2_make(V2(pos, info_rect.min.y) + V2(0,height_off), rect_size);
								var rect = rng2_make(V2{pos, 0} + V2{0,height_off}, rect_size);
								rect = world_to_screen(prof_win.mem_cam, rect, info_rect.min);

								// rect = world_to_screen(prof_win.mem_cam, rect, info_rect.min);

								imgui_draw_rect_filled(draw, rect, ColorBlueUi);
								imgui_draw_rect(draw, rect, ColorGreyLight);
								MemFormatSize mem_fmt = mem_format_size(mem_levels[mem_idx]);
								String str = strf(scratch, "%.0f%s", mem_fmt.size, mem_fmt.format);
								V2 text_size = imgui_calc_text_size(str);
								Rng2 text_rect = rng2_align_dim_at_center(rect, text_size);
								imgui_draw_text(draw, text_rect.min, ColorWhite, str);
								height_off += 40;
							}
							Loop(parent_idx, mem_arrays[mem_idx].count) {
								var info = mem_arrays[mem_idx][parent_idx];
								f32 excl_width = remap(info->pos - info->children_size, mem_levels[mem_idx], rng2_width(info_rect));
								f32 incl_width = remap(info->pos, mem_levels[mem_idx], rng2_width(info_rect));
								f32 cap_width = remap(info->cap, mem_levels[mem_idx], rng2_width(info_rect));
								f32 height = 30;
								// var r = rng2_make(info_rect.min + V2(0, height_off), {rng2_width(info_rect), height});
								var r = rng2_make(V2{0, height_off}, V2{rng2_width(info_rect), height});
								var excl_rect = rng2_cut_left(&r, excl_width);
								var incl_rect = rng2_cut_left(&r, incl_width-excl_width);
								var cap_rect =  rng2_cut_left(&r, cap_width-incl_width);
								excl_rect = world_to_screen(prof_win.mem_cam, excl_rect, info_rect.min);
								incl_rect = world_to_screen(prof_win.mem_cam, incl_rect, info_rect.min);
								cap_rect = world_to_screen(prof_win.mem_cam, cap_rect, info_rect.min);
								height_off += 30;
								imgui_draw_rect_filled(draw, excl_rect, ColorGreenUi);
								imgui_draw_rect(draw, excl_rect, ColorGreyLight);
								imgui_draw_rect_filled(draw, incl_rect, ColorBlueUi);
								imgui_draw_rect(draw, incl_rect, ColorGreyLight);
								imgui_draw_rect_filled(draw, cap_rect, ColorRedUi);
								imgui_draw_rect(draw, cap_rect, ColorGreyLight);
								MemFormatSize incl_mem = mem_format_size(info->pos);
								MemFormatSize excl_mem = mem_format_size(info->pos - info->children_size);
								MemFormatSize cmt_mem = mem_format_size(info->cap);
								if(rng2_contains(rng2_union(excl_rect, cap_rect), os_mouse_pos())) ImGuiBeginToolTip() {
									imgui_text(strf(scratch, "inclusive: %.2f%s", incl_mem.size, incl_mem.format));
									imgui_text(strf(scratch, "exclusive: %.2f%s", excl_mem.size, excl_mem.format));
									imgui_text(strf(scratch, "file: %s, line: %i", String(info->file), info->line));
								}
								String name_str = strf(scratch, "%s", String(info->name));
								String mem_str = strf(scratch, "%.2f%s pos, %.2f%s cap", incl_mem.size, incl_mem.format, cmt_mem.size, cmt_mem.format);
								imgui_draw_text(draw, excl_rect.min, ColorWhite, name_str);
								imgui_draw_text(draw, excl_rect.min + V2{200, 0}, ColorWhite, mem_str);
								var sort_entries = push_slice(scratch, SortEntry64, info->child_count);
								u32 idx = 0;
								LoopNode(it, info->first) {
									var& entry = sort_entries[idx++];
									entry.p = it;
									entry.sort_key = it->pos;
								}
								sort_radix64_msd(sort_entries);
								Loop(child_idx, sort_entries.count) {
									var info = (AllocatorInfo*)sort_entries[child_idx].p;
									f32 c_width = remap(info->pos, mem_levels[mem_idx], rng2_width(info_rect));
									f32 c_cap_width = remap(info->cap, mem_levels[mem_idx], rng2_width(info_rect));
									f32 height = 30;
									var r = rng2_make(V2{0, height_off}, V2{rng2_width(info_rect), height});
									var rect = rng2_cut_left(&r, c_width);
									var cap_rect =  rng2_cut_left(&r, c_cap_width - c_width);
									r = world_to_screen(prof_win.mem_cam, r, info_rect.min);
									rect = world_to_screen(prof_win.mem_cam, rect, info_rect.min);
									cap_rect = world_to_screen(prof_win.mem_cam, cap_rect, info_rect.min);
									height_off += 30;
									imgui_draw_rect_filled(draw, rect, ColorGreyDark);
									imgui_draw_rect(draw, rect, ColorGreyLight);
									imgui_draw_rect_filled(draw, cap_rect, ColorRedUi);
									imgui_draw_rect(draw, cap_rect, ColorGreyLight);
									MemFormatSize mem = mem_format_size(info->pos);
									MemFormatSize cap_mem = mem_format_size(info->cap);
									if(rng2_contains(rng2_union(rect, cap_rect), os_mouse_pos())) ImGuiBeginToolTip() {
										imgui_text(strf(scratch, "pos: %.2f%s", mem.size, mem.format));
										imgui_text(strf(scratch, "file: %s, line: %i", String(info->file), info->line));
									}
									String name_str = strf(scratch, "%s", String(info->name));
									String mem_str = strf(scratch, "%.2f%s pos, %.2f%s cap", mem.size, mem.format, cap_mem.size, cap_mem.format);
									imgui_draw_text(draw, rect.min, ColorWhite, name_str);
									imgui_draw_text(draw, rect.min + V2{200, 0}, ColorWhite, mem_str);
								}
								if(sort_entries.count) height_off += 10;
								height_off+=2;
							}
						}

						// overall usage
						ImGui::SetCursorScreenPos(mem_info_top.min);
						MemFormatSize mem_fmt = mem_format_size(mem_usage);
						MemFormatSize os_commited_fmt = mem_format_size(os_commited_size());
						MemFormatSize os_address_reserved_fmt = mem_format_size(os_reserved_size());
						imgui_text("os commited: %.2f%s, address reserved %.2f%s, mem usage: %.2f%s",
							os_commited_fmt.size, os_commited_fmt.format,
							os_address_reserved_fmt.size, os_address_reserved_fmt.format,
							mem_fmt.size, mem_fmt.format);

						// Gpu memory
						{
							// var& gfx = st->gfx;
							// u64 cpu_cap = st->gfx.cpu_mem.cap;
							// u64 gpu_cap = st->gfx.gpu_mem.cap;
							// u64 images_size = st->gfx.images_mem_usage;
							// u64 target_images_size = st->gfx.target_images_mem_usage;
							// u64 max = Max(Max3(cpu_cap, gpu_cap, images_size), target_images_size);
							// struct Info {
							// 	u64 pos;
							// 	u64 cap;
							// 	String name;
							// } infos[] = {
							// 	{gfx.cpu_buf.pos, gfx.cpu_buf.cap, "cpu"},
							// 	{gfx.gpu_buf.pos, gfx.gpu_buf.cap, "gpu"},
							// 	// {gfx.stage_buffer.pos, gfx.stage_buffer.size, "stage"},
							// 	{gfx.images_mem_usage, gfx.images_mem_usage, "images"},
							// 	{gfx.target_images_mem_usage, gfx.target_images_mem_usage, "targets images"},
							// };

							// f32 height_off = -150;
							// LoopArray(i, infos) {
							// 	f32 height = 30;
							// 	f32 pos_width = remap(infos[i].pos, max, rng2_width(info_rect));
							// 	f32 cap_width = remap(infos[i].cap, max, rng2_width(info_rect));
	
							// 	var r = rng2_make(V2(), V2{rng2_width(info_rect), height});
							// 	var pos_r = rng2_cut_left(&r, pos_width);
							// 	var cap_r = rng2_cut_left(&r, cap_width - pos_width);
	
							// 	pos_r = rng2_shift(pos_r, V2{0, height_off});
							// 	cap_r = rng2_shift(cap_r, V2{0, height_off});
							// 	height_off += height;
	
							// 	pos_r = world_to_screen(prof_win.mem_cam, pos_r, info_rect.min);
							// 	cap_r = world_to_screen(prof_win.mem_cam, cap_r, info_rect.min);
	
							// 	imgui_draw_rect_filled(draw, pos_r, ColorGreenUi);
							// 	imgui_draw_rect(draw, pos_r, ColorGreyLight);
							// 	imgui_draw_rect_filled(draw, cap_r, ColorRedUi);
							// 	imgui_draw_rect(draw, cap_r, ColorGreyLight);
	
							// 	var pos_fmt = mem_format_size(infos[i].pos);
							// 	var cap_fmt = mem_format_size(infos[i].cap);
							// 	imgui_draw_text(draw, pos_r.min, ColorWhite, strf(scratch, "%s pos: %.2f%s cap: %.2f%s", infos[i].name, pos_fmt.size, pos_fmt.format, cap_fmt.size, cap_fmt.format));
							// }
						}
					}tab_mouse_click_handle(ProfileTabActive_Memory);
				}
			}
		}
	}
}

MeshDesc load_obj(Allocator arena, String name) {
	Scratch scratch(arena);
	var positions = array_make<V3>(scratch);
	var normals = array_make<V3>(scratch);
	var uvs = array_make<V2>(scratch);
	var indexes = array_make<V3u>(scratch);

	// String str = R"(
	//   v  -4.4   14 4.1
	//   v   1.4  -14 4.1
	//   vt -4.4   14
	//   vt  1.4  -14
	//   vn -4.4   14 4.1
	//   vn  1.4  -14 4.1
	//   f 10/4/1 1/2/3 11/22/33
	//   f 20/2/2 91/42/13 141/22/33
	// )";

	struct WordLexer {
		String str;
		u32 cursor;
	};
	var word_lexer_next = [](WordLexer& l) {
		while(l.cursor < l.str.size && char_is_ws(l.str.str[l.cursor])) {
			l.cursor++;
		}
		u32 word_base = l.cursor;
		while(l.cursor < l.str.size && !char_is_ws(l.str.str[l.cursor])) {
			l.cursor++;
		}
		String res = {l.str.str + word_base, l.cursor - word_base};
		return res;
	};
	WordLexer l = {os_file_path_read_all_str(scratch, name)};
	for(String word = {}; (word = word_lexer_next(l)).size;) {
		// Info("%s", word);
		if(word.str[0] == 'v' && word.str[1] == ' ') {
			V3 pos = {
			 f32_from_str(word_lexer_next(l)),
			 f32_from_str(word_lexer_next(l)),
			 f32_from_str(word_lexer_next(l)),
			};
			array_push(positions, pos);
			// Info("%f %f %f", pos.x, pos.y, pos.z);
		} else if(word.str[0] == 'v' && word.str[1] == 'n') {
			V3 norm = {
				f32_from_str(word_lexer_next(l)),
				f32_from_str(word_lexer_next(l)),
				f32_from_str(word_lexer_next(l)),
			};
			array_push(normals, norm);
			// Info("%f %f %f", norm.x, norm.y, norm.z);
		} else if(word.str[0] == 'v' && word.str[1] == 't') {
			V2 uv = {
				f32_from_str(word_lexer_next(l)),
				f32_from_str(word_lexer_next(l)),
			};
			array_push(uvs, uv);
			// Info("%f %f", uv.x, uv.y);
		} else if(word.str[0] == 'f' && word.str[1] == ' ') {
			Loop(i, 3) {
				V3u raw = {};
				String word = word_lexer_next(l);
				u32 cursor = 0;
				String r = {};
				Loop(i, 3) {
					u32 num_base = cursor;
					while(cursor < word.size && char_is_digit(word.str[cursor])) {
						cursor++;
					}
					r = {word.str+num_base, cursor - num_base};
					raw.v[i] = u64_from_str(r) - 1;
					cursor++;
				}
				// Info("%u %u %u", raw.x, raw.y, raw.z);
				V3u v = {raw.x, raw.z, raw.y};
				array_push(indexes, v);
			}
		}
	}

	var vertices = array_make<Vertex>(arena);
	var final_indices = array_make<u16>(arena);
	var map = map_make<u16>(scratch);
	Loop(i, indexes.count) {
		V3u idx = indexes[i];
		u64 h = hash_bytes(&idx, sizeof(V3u));
		u16 value = 0;
		if(map_get(map, h, &value)) {
			array_push(final_indices, value);
		} else {
			Vertex v = {
			 .pos = v3f16(positions[idx.x]),
			 // .norm = normals[idx.y],
			 // .uv = v2_to_V2u16(uvs[idx.z]),
			 // .uv = v2_to_V2i8(uvs[idx.z]),
			 // .uv = uvs[idx.z],
			};
			u16 new_index = vertices.count;
			array_push(vertices, v);
			array_push(final_indices, new_index);
			map_set(map, h, new_index);
		} 
	}
	MeshDesc mesh = {
		.vertices = slice(vertices),
		// .indices = slice(final_indices),
	};
	return mesh;
}

#define Gltf_i8  5120
#define Gltf_u8  5121
#define Gltf_i16 5122
#define Gltf_u16 5123
#define Gltf_u32 5125
#define Gltf_f32 5126

GltfInfo2 load_gltf2(Allocator arena, String name, b32 is_glb) {
	Scratch scratch(arena);
	String path = strf(scratch, "%s/%s", st->models_dir, name);
	String json = {};
	Slice<u8> cursor = {};
	if(is_glb) {
		struct FileHeader {
			u32 magic;
			u32 version;
			u32 size;
		};
		struct ChunkHeader {
			u32 chunk_length;
			u32 chunk_type;
		};
		cursor = os_file_path_read_all(scratch, path);

		FileHeader* header = (FileHeader*)cursor.data;
		NoOp(header);
		Assert(str_match(String((u8*)&header->magic, 4), "glTF"));
		cursor = slice_skip(cursor, sizeof(FileHeader));

		ChunkHeader* json_chunk = (ChunkHeader*)cursor.data;
		Assert(str_match(String((u8*)&json_chunk->chunk_type, 4), "JSON"));
		cursor = slice_skip(cursor, sizeof(ChunkHeader));
		json = str_make(slice_prefix(cursor, json_chunk->chunk_length));
		cursor = slice_skip(cursor, json_chunk->chunk_length);

		ChunkHeader* bin_chunk = (ChunkHeader*)cursor.data;
		NoOp(bin_chunk);
		Assert(str_match(String((u8*)&bin_chunk->chunk_type, 3), "BIN"));
		cursor = slice_skip(cursor, sizeof(ChunkHeader));
	} else {
		json = os_file_path_read_all_str(scratch, path);
	}

	String bin_path = strf(scratch, "%s.bin", str_chop_last_dot(path));
	Slice bin = is_glb ? cursor : os_file_path_read_all(scratch, bin_path);

	GltfInfo2 res = {};

	JsParser p = js_parse_make(scratch, json);
	JsObj root = js_parse(p).obj;
	Slice<JsVal> nodes; AssertOk(js_array(root, "nodes", &nodes));
	Slice<JsVal> accessors; AssertOk(js_array(root, "accessors", &accessors));
	Slice<JsVal> buffer_views; AssertOk(js_array(root, "bufferViews", &buffer_views));
	Slice<JsVal> materials = {}; js_array(root, "materials", &materials);
	Slice<JsVal> textures = {}; js_array(root, "textures", &textures);
	Slice<JsVal> images = {}; js_array(root, "images", &images);

	///////////////////////////////////
	// Mesh
	var make_attributes = [&](JsObj primitive)->GltfAttributes{
		GltfAttributes res = {};
		JsObj attributes; AssertOk(js_obj(primitive, "attributes", &attributes));
		{
			u32 attribute; AssertOk(js_u32(attributes, "POSITION", &attribute));
			JsObj accessor = accessors[attribute].obj;
			u64 count; AssertOk(js_u64(accessor, "count", &count));
			u32 buffer_view; AssertOk(js_u32(accessor, "bufferView", &buffer_view));
			JsObj buffer_view_obj = buffer_views[buffer_view].obj;
			u64 off = 0; js_u64(buffer_view_obj, "byteOffset", &off);
			res.pos = {(V3*)(bin.data+off), count};
			V3 min; AssertOk(js_v3(accessor, "min", &min));
			V3 max; AssertOk(js_v3(accessor, "max", &max));
			res.aabb = {min, max};
		}
		{
			u32 attribute; AssertOk(js_u32(attributes, "NORMAL", &attribute));
			JsObj accessor = accessors[attribute].obj;
			u64 count; AssertOk(js_u64(accessor, "count", &count));
			u32 buffer_view; AssertOk(js_u32(accessor, "bufferView", &buffer_view));
			JsObj buffer_view_obj = buffer_views[buffer_view].obj;
			u64 off = 0; js_u64(buffer_view_obj, "byteOffset", &off);
			res.norm = {(V3*)(bin.data+off), count};
		}
		{
			u32 attribute; AssertOk(js_u32(attributes, "TEXCOORD_0", &attribute));
			JsObj accessor = accessors[attribute].obj;
			u64 count; AssertOk(js_u64(accessor, "count", &count));
			u32 buffer_view; AssertOk(js_u32(accessor, "bufferView", &buffer_view));
			JsObj buffer_view_obj = buffer_views[buffer_view].obj;
			u64 off = 0; js_u64(buffer_view_obj, "byteOffset", &off);
			res.texcoord = {(V2*)(bin.data+off), count};
		}
		{
			u32 attribute; AssertOk(js_u32(primitive, "indices", &attribute));
			JsObj accessor = accessors[attribute].obj;
			AssertOk(js_u32(accessor, "componentType", &res.indices_type));
			u64 count; AssertOk(js_u64(accessor, "count", &count));
			res.indices_count = count;
			u32 buffer_view; AssertOk(js_u32(accessor, "bufferView", &buffer_view));
			JsObj buffer_view_obj = buffer_views[buffer_view].obj;
			u64 size; Assert(js_u64(buffer_view_obj, "byteLength", &size));
			u64 off = 0; js_u64(buffer_view_obj, "byteOffset", &off);
			if(res.indices_type == Gltf_u32) {
				res.indices32 = (u32*)(bin.data+off);
			} else {
				res.indices16 = (u16*)(bin.data+off);
			}
		}
		{
			u32 attribute = 0;
			if(js_u32(attributes, "JOINTS_0", &attribute)) {
				JsObj accessor = accessors[attribute].obj;
				u32 buffer_view; AssertOk(js_u32(accessor, "bufferView", &buffer_view));
				u64 count; AssertOk(js_u64(accessor, "count", &count));
				JsObj buffer_view_obj = buffer_views[buffer_view].obj;
				u64 off; AssertOk(js_u64(buffer_view_obj, "byteOffset", &off));
				res.joints = {(V4u8*)(bin.data+off), count};
			}
		}
		{
			u32 attribute = 0;
			if(js_u32(attributes, "WEIGHTS_0", &attribute)) {
				JsObj accessor = accessors[attribute].obj;
				u32 buffer_view; AssertOk(js_u32(accessor, "bufferView", &buffer_view));
				u64 count; AssertOk(js_u64(accessor, "count", &count));
				JsObj buffer_view_obj = buffer_views[buffer_view].obj;
				u64 size; AssertOk(js_u64(buffer_view_obj, "byteLength", &size));
				u64 off; AssertOk(js_u64(buffer_view_obj, "byteOffset", &off));
				res.weights = {(V4*)(bin.data+off), count};
			}
		}
		{
			u32 mat = 0;
			if(js_u32(primitive, "material", &mat)) {
				JsObj mat_obj = materials[mat].obj;
				JsObj pbr;
				if(js_obj(mat_obj, "pbrMetallicRoughness", &pbr)) {
					JsObj base_color;
					if(js_obj(pbr, "baseColorTexture", &base_color)) {
						u32 idx; AssertOk(js_u32(base_color, "index", &idx));
						u32 source; AssertOk(js_u32(textures[idx].obj, "source", &source));
						String name; AssertOk(js_str(images[source].obj, "uri", &name));
						res.texture = name;
					}
				}
			}
		}
		return res;
	};
	Slice<JsVal> meshes; AssertOk(js_array(root, "meshes", &meshes));
	var atts = array_make<GltfAttributes>(arena);
	
	for(var mesh : meshes) {
		Slice<JsVal> primitives; AssertOk(js_array(mesh.obj, "primitives", &primitives));
		for(var prim : primitives) {
			var att = make_attributes(prim.obj);
			array_push(atts, att);
		}
	}
	res.attributes = slice(atts);

	///////////////////////////////////
	// Skin
	{
		Slice<JsVal> skins = {};
		if(js_array(root, "skins", &skins)) {
			JsObj first_skin = skins[0].obj;
			u32 inv_matrices_attribute; AssertOk(js_u32(first_skin, "inverseBindMatrices", &inv_matrices_attribute));
			JsObj inv_matrices_accessor = accessors[inv_matrices_attribute].obj;
			u32 buffer_view; AssertOk(js_u32(inv_matrices_accessor, "bufferView", &buffer_view));
			JsObj inv_matrices_buffer_view = buffer_views[buffer_view].obj;
			u64 size; AssertOk(js_u64(inv_matrices_buffer_view, "byteLength", &size));
			u64 off; AssertOk(js_u64(inv_matrices_buffer_view, "byteOffset", &off));
			var matrices = slice_reinterpret<M4x4>(slice_n(bin, off, size));
			var& inv_matrices = res.inv_matrices;
			inv_matrices = push_slice(arena, M4x4, matrices.count);
			Slice<JsVal> joints_indices; AssertOk(js_array(first_skin, "joints", &joints_indices));
			var& bones = res.bones;
			bones = push_slice(arena, Bone, joints_indices.count);
			u32 bone_count = 0;
			u32 node_to_joint[255] = {};
			u32 node_to_bone[255] = {};
			Loop(joint_idx, joints_indices.count) {
				u32 node_idx = joints_indices[joint_idx].number;
				node_to_joint[node_idx] = joint_idx;
			}
			var dfs = [&](var dfs, u32 node_idx, u32 parent_idx) -> void {
				JsObj node = nodes[node_idx].obj;
				u32 bone_idx = bone_count++;
				node_to_bone[node_idx] = bone_idx;
				inv_matrices[bone_idx] = matrices[node_to_joint[node_idx]];
				Transform trans = {
					.pos = V3(),
					.rot = quat_identity,
					.scale = v3(1),
				};
				js_v3(node, "translation", &trans.pos);
				js_v4(node, "rotation", &trans.rot);
				js_v3(node, "scale", &trans.scale);
				bones[bone_idx].local = trans;
				bones[bone_idx].parent = parent_idx;
				Slice<JsVal> children = {}; js_array(node, "children", &children);
				Loop(i, children.count) {
					dfs(dfs, children[i].number, bone_idx);
				}
			};
			dfs(dfs, joints_indices[0].number, 0);

			// Animation
			Slice<JsVal> animations = {};
			if(js_array(root, "animations", &animations)) {
				var first_animation = animations[0].obj;
				Slice<JsVal> js_channels; AssertOk(js_array(first_animation, "channels", &js_channels));
				var& channels = res.anim.channels;
				channels = push_slice(arena, Channel, js_channels.count);
				Loop(i, js_channels.count) {
					var channel = js_channels[i].obj;
					u32 sampler; AssertOk(js_u32(channel, "sampler", &sampler));
					JsObj target; AssertOk(js_obj(channel, "target", &target));
					u32 node; AssertOk(js_u32(target, "node", &node));
					String path; AssertOk(js_str(target, "path", &path));
					channels[i].bone = node_to_bone[node];
					channels[i].sampler = sampler;
					AnimPath anim_path = {};
					if(str_match(path, "translation")) {
						anim_path = AnimPath_Pos;
					} else if(str_match(path, "rotation")) {
						anim_path = AnimPath_Rot;
					} else if(str_match(path, "scale")) {
						anim_path = AnimPath_Scale;
					} else InvalidPath;
					channels[i].path = anim_path;
				}
				Slice<JsVal> js_samplers; AssertOk(js_array(first_animation, "samplers", &js_samplers));
				var& samplers = res.anim.samplers;
				samplers = push_slice(arena, Sampler, js_samplers.count);
				Loop(i, js_samplers.count) {
					var sampler = js_samplers[i].obj;
					u32 input; AssertOk(js_u32(sampler, "input", &input));
					JsObj input_accessor = accessors[input].obj;
					u32 input_buffer_view; AssertOk(js_u32(input_accessor, "bufferView", &input_buffer_view));
					JsObj js_input_buffer_view = buffer_views[input_buffer_view].obj;
					u64 input_size; AssertOk(js_u64(js_input_buffer_view, "byteLength", &input_size));
					u64 input_off; AssertOk(js_u64(js_input_buffer_view, "byteOffset", &input_off));
					var timestamps = slice_reinterpret<f32>(slice_n(bin, input_off, input_size));
					samplers[i].times = slice_clone(arena, timestamps).data;
					samplers[i].count = timestamps.count;

					u32 output; AssertOk(js_u32(sampler, "output", &output));
					JsObj output_accessor = accessors[output].obj;
					u32 output_buffer_view; AssertOk(js_u32(output_accessor, "bufferView", &output_buffer_view));
					String output_type; AssertOk(js_str(output_accessor, "type", &output_type));
					JsObj js_output_buffer_view = buffer_views[output_buffer_view].obj;
					u64 output_size; AssertOk(js_u64(js_output_buffer_view, "byteLength", &output_size));
					u64 output_off; AssertOk(js_u64(js_output_buffer_view, "byteOffset", &output_off));
					if(str_match(output_type, "VEC3")) {
						var values = slice_reinterpret<V3>(slice_n(bin, output_off, output_size));
						samplers[i].values = slice_clone(arena, values).data;
					} else if(str_match(output_type, "VEC4")) {
						var values = slice_reinterpret<V4>(slice_n(bin, output_off, output_size));
						samplers[i].values = slice_clone(arena, values).data;
					} else InvalidPath;
				}
			}
		}
	}

	res.anim.duration = animation_duration(res.anim);
	return res;
}

Slice<MeshDesc> gltf_mesh_descs(Allocator arena, GltfInfo2 gltf) {
	var meshes = array_make<MeshDesc>(arena);
	for(var att : gltf.attributes) {
		Slice vertices = push_slice(arena, Vertex, att.pos.count);
		Slice indices = push_slice(arena, u32, att.indices_count);
		Loop(i, indices.count) {
			if(att.indices_type == Gltf_u32) {
				indices[i] = att.indices32[i];
			} else {
				indices[i] = att.indices16[i];
			}
		}
		Loop(i, vertices.count) {
			vertices[i] = {
				.pos = v3f16(att.pos[i]),
				.norm = pack_v3_snorm8(att.norm[i]),
				.uv = v2f16(att.texcoord[i]),
			};
		}
		if(att.joints.count) {
			Loop(i, vertices.count) {
				vertices[i].joints.v[0] = att.joints[i].v[0];
				vertices[i].joints.v[1] = att.joints[i].v[1];
				vertices[i].joints.v[2] = att.joints[i].v[2];
				vertices[i].joints.v[3] = att.joints[i].v[3];
				vertices[i].weights.v[0] = att.weights[i].v[0] * 255;
				vertices[i].weights.v[1] = att.weights[i].v[1] * 255;
				vertices[i].weights.v[2] = att.weights[i].v[2] * 255;
				vertices[i].weights.v[3] = att.weights[i].v[3] * 255;
			}
		}
		array_push(meshes, {.vertices = vertices, .indices = indices, .aabb = att.aabb});
	}
	return slice(meshes);
}

V3 sample_v3(Sampler s, f32 time) {
	u32 found = -1;
	LoopOff(i, 1, s.count) {
		if(time < s.times[i]) {
			found = i-1;
			break;
		}
	}
	if(found == -1)
		return ((V3*)s.values)[s.count - 1];
	f32 t0 = s.times[found];
	f32 t1 = s.times[found + 1];
	f32 t = unlerp(t0, t1, time);
	V3 a = ((V3*)s.values)[found];
	V3 b = ((V3*)s.values)[found + 1];
	return v3_lerp(a, b, t);
}
V4 sample_quat(Sampler s, f32 time) {
	u32 found = -1;
	LoopOff(i, 1, s.count) {
		if(time < s.times[i]) {
			found = i-1;
			break;
		}
	}
	if(found == -1)
		return ((V4*)s.values)[s.count - 1];
	f32 t0 = s.times[found];
	f32 t1 = s.times[found + 1];
	f32 t = unlerp(t0, t1, time);
	V4 a = ((V4*)s.values)[found];
	V4 b = ((V4*)s.values)[found + 1];
	return quat_slerp(a, b, t);
}

void update_animation(Animation anim, Slice<Bone> bones, f32 time) {
	for(var channel : anim.channels) {
		var sampler = anim.samplers[channel.sampler];
		var& trans = bones[channel.bone].local;
		switch(channel.path) {
			case AnimPath_Pos: {
				trans.pos = sample_v3(sampler, time);
			}break;
			case AnimPath_Rot: {
				trans.rot = sample_quat(sampler, time);
			}break;
			case AnimPath_Scale: {
				trans.scale = sample_v3(sampler, time);
			}break;
		}
	}
}

f32 animation_duration(Animation anim) {
	f32 duration = 0;
	for(var sampler : anim.samplers) {
		f32 last_time = sampler.times[sampler.count - 1];
		duration = Max(duration, last_time);
	}
	return duration;
}

JsParser js_parse_make(Allocator arena, String str) {
	JsParser res = {
		.arena = arena,
		.str = str,
	};
	return res;
}
b32 js_is_end(JsParser& p) {
	return p.cursor >= p.str.size;
}
u8 js_peek(JsParser& p) {
	if(js_is_end(p)) return 0;
	return p.str.str[p.cursor];
}
void js_skip_ws(JsParser& p) {
	while(char_is_ws(js_peek(p))) {
		p.cursor++;
	}
}
String js_parse_str(JsParser& p) {
	Assert(js_peek(p) == '\"');
	p.cursor++;
	u32 start = p.cursor;
	while(js_peek(p) != '\"' && !js_is_end(p)) {
		p.cursor++;
	}
	Assert(js_peek(p) == '\"'); 
	String res = str_substr(p.str, Rng1u(start, p.cursor));
	p.cursor++;
	return res;
}
f64 js_parse_number(JsParser& p) {
	u32 start = p.cursor;
	if(js_peek(p) == '-')
		p.cursor++;
	while(char_is_digit(js_peek(p)))
		p.cursor++;
	if(js_peek(p) == '.') {
		p.cursor++;
		while(char_is_digit(js_peek(p)))
			p.cursor++;
	}
	if(js_peek(p) == 'e' || js_peek(p) == 'E') {
		p.cursor++;
		if(js_peek(p) == '+' || js_peek(p) == '-')
			p.cursor++;
		while(char_is_digit(js_peek(p)))
			p.cursor++;
	}
	String str = str_substr(p.str, Rng1u(start, p.cursor));
	f64 res = f64_from_str(str);
	return res;
}
JsVal js_parse(JsParser& p) {
	js_skip_ws(p);
	switch(js_peek(p)) {
		default:   return {.type = JsType_Number, .number = js_parse_number(p)};
		case '\"': return {.type = JsType_Str, .str = js_parse_str(p)};
		case 't': p.cursor += 4; return {.type = JsType_Bool, .boolean = true};
		case 'f': p.cursor += 5; return {.type = JsType_Bool, .boolean = false};
		case 'n': p.cursor += 4; return {.type = JsType_Null};
		case '[': {
			p.cursor++;
			var arr = array_make<JsVal>(p.arena);
			For {
				js_skip_ws(p);
				if(js_peek(p) == ']') {
					p.cursor++;
					break;
				}
				var val = js_parse(p);
				// switch(val->type) {
				//   case JsType_Null: Info("null"); break;
				//   case JsType_Bool: Info("bool: %u", val->boolean); break;
				//   case JsType_Number: Info("num: %f", val->number); break;
				//   case JsType_Str: Info("str: %s", val->str); break;
				//   case JsType_Array: Info("array"); break;
				//   case JsType_Obj:  Info("obj"); break;
				// }
				array_push(arr, val);
				js_skip_ws(p);
				if(js_peek(p) == ',') {
					p.cursor++;
				}
			}
			JsVal res = {
				.type = JsType_Array,
				.array = slice(arr),
			};
			return res;
		}break;
		case '{': {
			p.cursor++;
			var fields = array_make<JsField>(p.arena);
			For {
				js_skip_ws(p);
				if(js_peek(p) == '}') {
					p.cursor++;
					break;
				}
				String key = js_parse_str(p);
				js_skip_ws(p);
				Assert(js_peek(p) == ':');
				p.cursor++;
				var val = js_parse(p);
				// switch(val->type) {
				//   case JsType_Null: Info("null"); break;
				//   case JsType_Bool: Info("bool: %u", val->boolean); break;
				//   case JsType_Number: Info("num: %f", val->number); break;
				//   case JsType_Str: Info("str: %s", val->str); break;
				//   case JsType_Array: Info("array"); break;
				//   case JsType_Obj:  Info("obj"); break;
				// }
				array_push(fields, {.key = key, .val = val});
				js_skip_ws(p);
				if(js_peek(p) == ',') {
					p.cursor++;
				}
			}
			JsVal res = {
				.type = JsType_Obj,
				.obj = slice(fields),
			};
			return res;
		}break;
	}
}

b32 js_val(JsVal val, String key, JsVal* out) {
	for(var& field : val.obj.fields) {
		if(str_match(field.key, key)) {
			*out = field.val;
			return true;
		}
	}
	return false;
}
b32 js_bool(JsObj obj, String key, b32* out) {
	JsVal v = {};
	if(js_val({.obj = obj}, key, &v)) {
		*out = v.boolean;
		return true;
	}
	return false;
}
b32 js_f64(JsObj obj, String key, f64* out) {
	JsVal v = {};
	if(js_val({.obj = obj}, key, &v)) {
		*out = v.number;
		return true;
	}
	return false;
}
b32 js_f32(JsObj obj, String key, f32* out) {
	f64 r = 0;
	if(js_f64(obj, key, &r)) {
		*out = r;
		return true;
	}
	return false;
}
b32 js_u64(JsObj obj, String key, u64* out) {
	f64 r = 0;
	if(js_f64(obj, key, &r)) {
		*out = r;
		return true;
	}
	return false;
}
b32 js_u32(JsObj obj, String key, u32* out) {
	f64 r = 0;
	if(js_f64(obj, key, &r)) {
		*out = r;
		return true;
	}
	return false;
}
b32 js_str(JsObj obj, String key, String* out) {
	JsVal v = {};
	if(js_val({.obj = obj}, key, &v)) {
		*out = v.str;
		return true;
	}
	return false;
}
b32 js_array(JsObj obj, String key, Slice<JsVal>* out) {
	JsVal v = {};
	if(js_val({.obj = obj}, key, &v)) {
		*out = v.array;
		return true;
	}
	return false;
}
b32 js_obj(JsObj obj, String key, JsObj* out) {
	JsVal v = {};
	if(js_val({.obj = obj}, key, &v)) {
		*out = v.obj;
		return true;
	}
	return false;
}
b32 js_v3(JsObj obj, String key, V3* out) {
	JsVal v = {};
	if(js_val({.obj = obj}, key, &v)) {
		V3 res = {};
		Loop(i, 3) {
			res.v[i] = v.array[i].number;
		}
		*out = res;
		return true;
	}
	return false;
}
b32 js_v4(JsObj obj, String key, V4* out) {
	JsVal v = {};
	if(js_val({.obj = obj}, key, &v)) {
		V4 res = {};
		Loop(i, 4) {
			res.v[i] = v.array[i].number;
		}
		*out = res;
		return true;
	}
	return false;
}

f32 parse_f32(Parser& p) {
	b32 negative = false;
	if(tok_match(p, TokenType_Minus)) {
		negative = true;
	}
	Token tok = tok_expect(p, TokenType_Number);
	f32 v = f32_from_str(tok.str);
	return negative ? -v : v;
}
f32 parse_u32(Parser& p) {
	b32 negative = false;
	if(tok_match(p, TokenType_Minus)) {
		negative = true;
	}
	Token tok = tok_expect(p, TokenType_Number);
	i32 v = u32_from_str(tok.str);
	return negative ? -v : v;
}
f32 parse_i32(Parser& p) {
	b32 negative = false;
	if(tok_match(p, TokenType_Minus)) {
		negative = true;
	}
	Token tok = tok_expect(p, TokenType_Number);
	i32 v = i32_from_str(tok.str);
	return negative ? -v : v;
}
V3 parse_v3(Parser& p) { return {parse_f32(p), parse_f32(p), parse_f32(p)}; }
V4 parse_v4(Parser& p) { return {parse_f32(p), parse_f32(p), parse_f32(p), parse_f32(p)}; }
String write_v3(Allocator alloc, V3 v) { return strf(alloc, "%f %f %f", v.x, v.y, v.z); }
String write_v4(Allocator alloc, V4 v) { return strf(alloc, "%f %f %f %f", v.x, v.y, v.z, v.w); }

V2 world_to_screen(Camera2 c, V2 p, V2 screen_center) {
	return screen_center + (p - c.pos) * c.zoom;
}
Rng2 world_to_screen(Camera2 c, Rng2 rect, V2 screen_center) {
	Rng2 res = {
		screen_center + (rect.min - c.pos) * c.zoom,
		screen_center + (rect.max - c.pos) * c.zoom,
	};
	return res;
}
V2 world_to_screen2(Camera2 c, V2 p, V2 screen_center) {
	V2 res = {
		screen_center.x + (p.x - c.pos.x) * c.zoom2.x,
		screen_center.y + (p.y - c.pos.y) * c.zoom2.y,
	};
	return res;
}
V2 screen_to_world(Camera2 c, V2 p, V2 screen_center) {
	return c.pos + (p - screen_center) / c.zoom;
}
V2 screen_to_world2(Camera2 c, V2 p, V2 screen_center) {
	V2 res = {
		c.pos.x + (p.x - screen_center.x) / c.zoom2.x,
		c.pos.y + (p.y - screen_center.y) / c.zoom2.y,
	};
	return res;
}
void camera_zoom_at(Camera2& c, V2 mouse, V2 screen_center, f32 factor) {
	V2 before = screen_to_world(c, mouse, screen_center);
	c.zoom *= factor;
	V2 after = screen_to_world(c, mouse, screen_center);
	c.pos += before - after;
}
void camera_zoom_at2(Camera2& c, V2 mouse, V2 screen_center, f32 factor) {
	V2 before = screen_to_world2(c, mouse, screen_center);
	c.zoom *= factor;
	V2 after = screen_to_world2(c, mouse, screen_center);
	c.pos += before - after;
}
void camera_zoom_at_pow_clamp(Camera2& c, V2 mouse, V2 screen_center, f32 factor) {
	V2 before = screen_to_world2(c, mouse, screen_center);
	c.zoom *= factor;
	c.zoom = ClampBot(c.zoom, 0.02);
	c.zoom2.y = Clamp(c.zoom, 0.01, 3);
	f32 t = Pow(c.zoom + 1, 2);
	f32 ratio = t * 0.3;
	c.zoom2.x = c.zoom2.y * ratio;
	if(c.zoom2.y > 1) {
		f32 inv = 1.0f / c.zoom;
		f32 target = inv / (1.0f + inv);
		c.zoom2.y = lerp(1.0f, target, 0.3f);
	}
	V2 after = screen_to_world2(c, mouse, screen_center);
	c.pos += before - after;
}
void camera_pan(Camera2& camera, V2 screen_delta) {
	camera.pos -= screen_delta / camera.zoom;
}
void camera_pan2(Camera2& camera, V2 screen_delta) {
	camera.pos.x -= screen_delta.x / camera.zoom2.x;
	camera.pos.y -= screen_delta.y / camera.zoom2.y;
}
void camera_zoom_and_pan(Camera2& c, V2 screen_center, b32 linear) {
	// f32 wheel = os_mouse_wheel();
	f32 wheel = 0;
	if(wheel) {
		if(os_key_down(Key_LCtrl)) {
			if(!linear) {
				camera_zoom_at_pow_clamp(c, os_mouse_pos(), screen_center, wheel > 0 ? 1.3f : 1 / 1.3f);
			} else {
				camera_zoom_at(c, os_mouse_pos(), screen_center, wheel > 0 ? 1.3f : 1 / 1.3f);
			}
		} else {
			// f32 wheel_h = os_mouse_wheel_horizontal();
			f32 wheel_h = 0;
			camera_pan2(c, V2{wheel_h * 100, wheel * 100});
		}
	} else {
		// f32 wheel_h = os_mouse_wheel_horizontal();
		f32 wheel_h = 0;
		camera_pan2(c, V2{wheel_h * 100, wheel * 100});
	}
}

void watch_add(String watch_name, WatchOp op) {
	var& g = *st;
	FileProperties props = os_file_path_properties(watch_name);
	WatchFile file_watch = {
		.path = watch_name,
		.modified = props.modified,
		.op = op,
	};
	array_push(g.watches, file_watch);
}

void watch_directory_add(String watch_name, WatchOp op, OS_WatchFlags flags) {
	var& g = *st;
	String dir_path = strf(st->arena, "%s", watch_name);
	OS_Watch watch = os_watch_open(flags);
	os_watch_attach(watch, dir_path);
	WatchDirectory dir_watch = {
		.path = dir_path,
		.watch = watch,
		.op = op,
	};
	array_push(g.watch_directories, dir_watch);
}

void watch_update() {
	Scratch scratch;
	var& g = *st;
	for(var& watch : g.watches) {
		var props = os_file_path_properties(watch.path);
		if(props.modified > watch.modified) {
			switch(watch.op) {
				InvalidDefaultCase;
				case WatchOp_NotifyHotreload: {
					g.hotreload = true;
				}break;
			}
			watch.modified = props.modified;
		}
	}
	for(var dir : g.watch_directories) {
		var strs = os_watch_check(scratch, dir.watch);
		Loop(i, strs.count) {
			String name = strs[i];
			switch(dir.op) {
				InvalidDefaultCase;
				case WatchOp_RecompileShader: {
					String shader_filepath = strf(scratch, "%s/%s", g.shader_dir, name);
					String shader_compiled_filepath = strf(scratch, "%s/%s%s", g.shader_compiled_dir, str_chop_last_dot(name), String(".spv"));
					String args[] = {S("slangc"), shader_filepath, S("-target"), S("spirv"), S("-O0"), S("-g3"), S("-o"), shader_compiled_filepath};
					os_process_make(slice(args));
				}break;
				case WatchOp_ReloadShader: {
					String shader_name = str_chop_last_dot(name);
					String shader_name_slang = strf(scratch, "%s.slang", shader_name);
					String shader_filepath = strf(scratch, "%s/%s", g.shader_dir, shader_name_slang);
					String shader_compiled_filepath = strf(scratch, "%s/%s", g.shader_compiled_dir, name);
					os_file_path_copy_mtime(shader_filepath, shader_compiled_filepath);
					reload_shader(shader_name);
				}break;
			}
		}
	}
}

ThingDesc default_thing_desc() {
	var& g = *st;
	ThingDesc res = {
		.scale = v3(1),
		.rot = quat_identity,
		.color = ColorWhite,
		.mesh_id = g.meshes_ids[Mesh_Cube],
		.mat_id = g.materials_ids[Material_Orange],
	};
	return res;
}

MaterialProps default_material_props() {
	MaterialProps props = {
		.ambient = v3(1),
		.diffuse = v3(1),
		.specular = v3(1),
		.shininess = 1,
	};
	return props;
}

Thing& get_thing(ThingId id) { return pool_get(st->things, id); }

void push_child_thing(ThingId parent, ThingId id) {
	var& g = *st;
	var& t = get_thing(parent);
	hdll_push_back(g.things.pool.data, t.first, t.last, id);
}

String dumb_struct(Allocator arena, Slice<MemberDefinition> members, void* ptr, EntityFlags flags) {
	Scratch scratch(arena);
	var string = dstr_make(arena);
	for(var member : members) {
		u8* member_ptr = Offset(ptr, member.offset);
		switch(member.type) {
			default:break;
			case MetaType_u32: {
				dstr_push(string, strf(scratch, "%s %u\n", member.name, *(u32*)member_ptr));
			}break;
			case MetaType_i32: {
				dstr_push(string, strf(scratch, "%s %u\n", member.name, *(i32*)member_ptr));
			}break;
			case MetaType_b32: {
				dstr_push(string, strf(scratch, "%s %u\n", member.name, *(b32*)member_ptr));
			}break;
			case MetaType_f32: {
				dstr_push(string, strf(scratch, "%s %f\n", member.name, *(f32*)member_ptr));
			}break;
			case MetaType_v2: {
				V2 v = *(V2*)member_ptr;
				dstr_push(string, strf(scratch, "%s %f %f\n", member.name, v.x, v.y));
			}break;
			case MetaType_v3: {
				V3 v = *(V3*)member_ptr;
				dstr_push(string, strf(scratch, "%s %f %f %f\n", member.name, v.x, v.y, v.z));
			}break;
			case MetaType_v4: {
				V4 v = *(V4*)member_ptr;
				dstr_push(string, strf(scratch, "%s %f %f %f %f\n", member.name, v.x, v.y, v.z, v.w));
			}break;
			case MetaType_Rng3: {
				Rng3 v = *(Rng3*)member_ptr;
				dstr_push(string, strf(scratch, "%s %f %f %f %f %f %f\n", member.name, v.min.x,v.min.y,v.min.z, v.max.x,v.max.y,v.max.z));
			}break;
			case MetaType_String: {
				String v = *(String*)member_ptr;
				dstr_push(string, strf(scratch, "%s \"%s\"\n", member.name, v));
			}break;
			case MetaType_MeshId: {
				MeshId v = *(MeshId*)member_ptr;
				dstr_push(string, strf(scratch, "%s \"%s\"\n", member.name, st->str_from_mesh_id[v.idx]));
			}break;
			case MetaType_MaterialId: {
				MaterialId v = *(MaterialId*)member_ptr;
				dstr_push(string, strf(scratch, "%s \"%s\"\n", member.name, st->str_from_material_id[v.idx]));
			}break;
		}
	}
	return string;
}

void dumb_struct_load(Slice<MemberDefinition> members, void* ptr, Parser* parser) {
	Parser& p = *parser;
	while(!tok_match(p, TokenType_CloseBrace)) {
		MemberDefinition member = {};
		Token ident_token = tok_advance(p);
		if(ident_token.type == TokenType_Identifier) {
			Loop(i, members.count) {
				if(str_match(members[i].name, ident_token.str)) {
					member = members[i];
					break;
				}
			}
		}
		u8* mem = Offset(ptr, member.offset);
		switch(member.type) {
			default:break;
			case MetaType_u32: {
				Token tok = tok_advance(p);
				*(u32*)mem = u32_from_str(tok.str);
			}break;
			case MetaType_i32: {
				*(u32*)mem = parse_i32(p);
			}break;
			case MetaType_b32: {
				Token tok = tok_advance(p);
				*(u32*)mem = u32_from_str(tok.str);
			}break;
			case MetaType_f32: {
				*(f32*)mem = parse_f32(p);
			}break;
			case MetaType_v2: {
				*(V2*)mem = {parse_f32(p), parse_f32(p)};
			}break;
			case MetaType_v3: {
				*(V3*)mem = parse_v3(p);
			}break;
			case MetaType_v4: {
				*(V4*)mem = parse_v4(p);
			}break;
			case MetaType_Rng3: {
				*(Rng3*)mem = {parse_v3(p), parse_v3(p)};
			}break;
			// case MetaType_R_MeshId: {
			// 	Token tok = tok_expect(p, TokenType_String);
			// 	var [mesh, ok] = map_get(st->str_to_mesh, hash(tok.str));
			// 	Assert(ok);
			// 	*(R_MeshId*)mem = mesh;
			// }break;
			// case MetaType_MaterialId: {
			// 	Token tok = tok_expect(p, TokenType_String);
			// 	var [material, ok] = map_get(st->str_to_material, hash(tok.str));
			// 	Assert(ok);
			// 	*(R_MaterialId*)mem = material;
			// }break;
			// case MetaType_String: {
			// 	Token tok = tok_expect(p, TokenType_String);
			// 	*(String*)mem = push_str_copy(st->arena, tok.str);
			// }break;
			// case MetaType_EntityFlags: {
			// 	*(EntityFlags*)mem = parse_u32(p);
			// }break;
		}
	}
}

struct Observation {
	ThingId observer;
	ThingId observed;
	u32 next_observed, prev_observed;
	u32 next_observer, prev_observer;
};

Pool<Observation, KB(1)> observations;
Map<u32, KB(1)> first_observed;
Map<u32, KB(1)> first_observer;

Slice<ThingId> find_observed(Allocator arena, ThingId observer) {
	var res = array_make<ThingId>(arena);
	u64 key = observer.idx;
	u32 first_idx = 0;
	if(!map_get(first_observed, key, &first_idx)) {
		return {};
	}
	u32 idx = first_idx;
	do {
		Observation o = observations.data[idx];
		array_push(res, o.observed);
		idx = o.next_observed;
	}while(idx != first_idx);
	return slice(res);
}

Slice<ThingId> find_observers(Allocator arena, ThingId observed) {
	var res = array_make<ThingId>(arena);
	u64 key = observed.idx;
	u32 first_idx = 0;
	if(!map_get(first_observed, key, &first_idx)) {
		return {};
	}
	u32 idx = first_idx;
	do {
		Observation o = observations.data[idx];
		array_push(res, o.observer);
		idx = o.next_observer;
	}while(idx != first_idx);
	return slice(res);
}

u32 add_observation(ThingId observer, ThingId observed) {
	u32 idx = pool_push(observations, {.observed = observed, .observer = observer});
	{
		u64 key = observer.idx;
		u32 first = 0;
		if(map_get(first_observed, key, &first)) {
			dll_insert_before_ex(observations.data, first, idx, next_observed, prev_observed);
		} else {
			dll_list_init_ex(observations.data, idx, next_observed, prev_observed);
			map_set(first_observed, key, idx);
		}
	}
	{
		u64 key = observed.idx;
		u32 first = 0;
		if(map_get(first_observer, key, &first)) {
			dll_insert_before_ex(observations.data, first, idx, next_observer, prev_observer);
		} else {
			dll_list_init_ex(observations.data, idx, next_observer, prev_observer);
			map_set(first_observer, key, idx);
		}
	}
	return idx;
}

void remove_observation(u32 idx) {
	var o = observations.data[idx];
	{
		dll_remove_ex(observations.data, idx, next_observed, prev_observed);
		u64 key = o.observer.idx;
		u32 first = 0;
		map_get(first_observed, key, &first);
		if(first == idx) {
			if(o.next_observed != idx) {
				map_set(first_observed, key, o.next_observed);
			} else {
				map_remove(first_observed, key);
			}
		}
	}
	{
		dll_remove_ex(observations.data, idx, next_observer, prev_observer);
		u64 key = o.observed.idx;
		u32 first = 0;
		map_get(first_observer, key, &first);
		if(first == idx) {
			if(o.next_observer != idx) {
				map_set(first_observer, key, o.next_observer);
			} else {
				map_remove(first_observer, key);
			}
		}
	}
	pool_remove(observations, idx);
}

void print_observed(ThingId id) {
	Scratch scratch;
	var s = find_observed(scratch, id);
	print("Thing %i is observed by: ", id.idx);
	for(var idx : s) {
		print("%i ", idx);
	}
	println("");
}

void print_observers(ThingId id) {
	Scratch scratch;
	var s = find_observers(scratch, id);
	print("Thing %i is observing: ", id.idx);
	for(var idx : s) {
		print("%i ", idx);
	}
	println("");
}

void check_observer_observed() {
	Scratch scratch;

	add_observation({2}, {1}); /* Enemy A observes Player      -> idx 0 */
	u32 enemyB_watches_player =
	add_observation({3}, {1}); /* Enemy B observes Player      -> idx 1 */
	add_observation({4}, {1});	 /* Enemy C observes Player      -> idx 2 */
	add_observation({2}, {5});	 /* Enemy A also observes QuestGiver -> idx 3 */

	Info("-- before removal --");
	print_observers({1}); /* expect: 2 3 4 (some order) */
	print_observed({2});	 /* expect: 1 5 */
	print_observed({3});	 /* expect: 1 */
	print_observers({5}); /* expect: 2 */

	/* Enemy B stops observing Player */
	remove_observation(enemyB_watches_player);

	Info("\n-- after Enemy B stops observing Player --");
	print_observers({1}); /* expect: 2 4 only, no 3 */
	print_observed({3});	 /* expect: (nothing) - B's chain is now empty */
}

void init() {
	Scratch scratch;
	var& g = *st;
	
	g.asset_dir = strf(g.arena, "%s/%s", os_cur_directory(), String("../assets"));
	g.shader_dir = str_cat(g.arena, g.asset_dir, "/shaders");
	g.shader_compiled_dir = str_cat(g.arena, g.shader_dir, "/compiled");
	g.models_dir = str_cat(g.arena, g.asset_dir, "/models");
	g.textures_dir = str_cat(g.arena, g.asset_dir, "/textures");
	g.fonts_dir = str_cat(g.arena, g.asset_dir, "/fonts");

	for(var s : os_args()) {
		if(str_match(s, "compile_shaders")) {
			u64 s = os_now_ns();
			shaders_compile(scratch);
			shaders_compile_join();
			Info("took: %fms", f64(os_now_ns()-s) / Million(1));
			os_exit(0);
		}
	}

	g.gpa = alloc_make(g.arena);
	g.frame_arena = arena_make();
	shaders_compile(scratch);
	cpu_find_frequency();
	{
		ProfBlock("init");
		os_gfx_init();
		thread_pool_init();
		test();
		r_init();
		dev_init();
		init_game();
		watch_directory_add(g.shader_dir, WatchOp_RecompileShader);
		watch_directory_add(g.shader_compiled_dir, WatchOp_ReloadShader);
	}
}

shared_function void update(HotReloadData* data) {
	Scratch scratch;
if(data->ctx == null) {
		Arena arena = arena_make(.name = "common arena");
		data->ctx = st = push_struct_zero(arena, GlobalState);
		st->arena = arena;
		u64 start = cpu_now();
		init();
		Debug("init time: %fms", ms_from_tsc(cpu_now() - start));
#if HOTRELOAD_BUILD
		watch_add(data->lib_path, WatchOp_NotifyHotreload);
#endif
	}
	if(!st) {
		st = (GlobalState*)data->ctx;
		st->hotreload = false;
	}

	var& g = *st;
	g.fps = 60;
	u64 prev_ns = os_now_ns();
	while(!os_window_should_close()) {
		if(st->hotreload) {
			goto hotreload;
		}
		u64 target_fps = Billion(1) / g.fps;
		prof_begin_frame();
		{
			ProfBlock("frame");
			os_pump_messages();
			u64 now_ns = os_now_ns();
			time_dt = f64(now_ns - prev_ns) / Billion(1);
			time_now += time_dt;
			prev_ns = now_ns;
			imgui_impl_new_frame();
			update_game();
			r_end();
			watch_update();

			u64 frame_duration = os_now_ns() - now_ns;
			if(frame_duration < target_fps) {
				u64 sleep_time = target_fps - frame_duration;
				ProfBlock("main sleep");
				os_sleep_ms(sleep_time / Million(1));
			}
		}
		prof_end_frame();
		current_frame++;
		arena_clear(st->frame_arena);
		mem_track_end();
	}

	// vk_shutdown();
	// os_gfx_shutdown();
	os_exit(0);

	hotreload:
	// thread_wait_remanings();
	thread_wait_all();

	prof_st = {};

}

// b32 ray_intersect_AABB(Ray ray, AABB aabb) {
//   V3 tMin = v3_hadamard_div(aabb.min - ray.origin, ray.dir);
//   V3 tMax = v3_hadamard_div(aabb.max - ray.origin, ray.dir);
//   V3 t1 = v3_less(tMin, tMax);
//   V3 t2 = v3_greater(tMin, tMax);
//   f32 tNear = Max3(t1.x, t1.y, t1.z);
//   f32 tFar = Min3(t2.x, t2.y, t2.z);
//   if(tNear > tFar) {
//     return false;
//   }
//   return true;
// };

b32 input_key_down(Key key)     { return bit_array_get(st->prev_input, key) == true; }
b32 input_key_up(Key key)       { return bit_array_get(st->prev_input, key) == false; }
b32 input_key_was_down(Key key) { return bit_array_get(st->cur_input, key) == true; }
b32 input_key_was_up(Key key)   { return bit_array_get(st->cur_input, key) == false; }
b32 input_key_pressed(Key key)  { return input_key_down(key) && input_key_was_up(key); }
b32 input_key_released(Key key) { return input_key_up(key) && input_key_was_down(key); }

ThingId make_thing(ThingDesc desc) {
	var& g = *st;
	Thing e = {
		.pos = desc.pos,
		.rot = desc.rot,
		.scale = desc.scale,
		.mesh = desc.mesh_id,
		.mat = desc.mat_id,
		.aabb = desc.aabb,
		.color = desc.color,
		.vel = desc.vel,
	};
	ThingId id = pool_push(g.things, e);
	return id;
}

void destroy_thing(ThingId id) {
	var& g = *st;
	pool_remove(g.things, id);
}

void select_obj() {
	var& g = *st;
	Ray r = screen_to_ray(g.inv_view_proj, g.cam.pos, os_mouse_pos());
	var desc = default_thing_desc();
	desc.pos = g.cam.pos;
	desc.scale = v3(0.3);
	desc.vel = v3_norm(r.dir) * 30;
	make_thing(desc);
	r.dir *= 10;
	array_push(g.persistent_lines, r.pos);
	array_push(g.persistent_lines, r.pos + r.dir);
}

void save_game_state() {
	Scratch scratch;
	var& g = *st;
	DString data = dstr_make(scratch);

	{
		dstr_push(data, "Camera {\n");
		dstr_pushf(data, "pos %s\n", write_v3(scratch, g.cam.pos));
		dstr_pushf(data, "dir %f %f %f\n", write_v3(scratch, g.cam.dir));
		dstr_pushf(data, "yaw %f\n", g.cam.yaw);
		dstr_pushf(data, "pitch %f\n", g.cam.pitch);
		dstr_pushf(data, "fov %f\n", g.cam.fov);
		dstr_pushf(data, "accel %f\n", g.cam.accel);
		dstr_pushf(data, "vel %s\n", write_v3(scratch, g.cam.vel));
		dstr_pushf(data, "vel_friction %f\n", g.cam.vel_friction);
		dstr_push(data, "}\n");
	}

	{
		dstr_push(data, "Things {\n");
		u32 idx = 0;
		LoopOff(i, 1, MaxThings) {
			var& e = g.things.pool.data[i];
			if(!e.active) continue;
			e.serialized_idx = idx;
			dstr_push(data, "{\n");
			dstr_pushf(data, "pos %s\n", write_v3(scratch, e.pos));
			dstr_pushf(data, "rot %s\n", write_v4(scratch, e.rot));
			dstr_pushf(data, "scale %s\n", write_v3(scratch, e.scale));
			dstr_pushf(data, "mesh \"%s\"\n", g.str_from_mesh_id[e.mesh.idx]);
			dstr_pushf(data, "mat \"%s\"\n", g.str_from_material_id[e.mat.idx]);
			dstr_push(data, "}\n");
			idx++;
		}
		dstr_push(data, "}\n");
		dstr_push(data, "ThingEnum {\n");
		LoopEnumNonZero(i, ThingEnum) {
			// var id = g.thing_enums[i];
			// if(pool_is_valid_handle(g.things.pool, id)) {
			// 	var& t = get_thing(id);
			// 	dstr_pushf(data, "%s %u\n", things_enum_strs[i], t.serialized_idx);
			// }
		}
		dstr_push(data, "}\n");
	}

	// {
	// 	dstr_push(data, "Camera {\n");
	// 	dstr_push(data, dumb_struct(scratch, slice(members_of_Camera), &g.cam));
	// 	dstr_push(data, "}\n");
	// }

	// // Things
	// dstr_push(data, "Things {\n");
	// {
	// 	Thing e = get_thing(g.cube1);
	// 	dstr_push(data, "cube1 {\n");
	// 	dstr_push(data, dumb_struct(scratch, slice(members_of_Thing), &e));
	// 	dstr_push(data, "}\n");
	// }
	// dstr_push(data, "}\n");

	// {
	// 	LoopIter(it, things_begin()) {
	// 		Thing& e = *it;
	// 		dstr_push(data, "Thing {\n");
	// 		dstr_push(data, dumb_struct(scratch, slice(members_of_Thing), &e, e.flags));
	// 		dstr_push(data, "}\n");
	// 	}
	// }
	os_file_path_write_all(strf(scratch, "%s/saved", os_cur_directory(), String("saved")), dstr_slice(data));
}

void load_game_state() {
	var& g = *st;
	Scratch scratch;
	LoopOff(i, 1, MaxThings) {
		if(!g.things.pool.data[i].active) continue;
		destroy_thing(pool_get_handle(g.things, i));
	}
	pool_clear(g.things);
	g.things_count = 0;
	String str = os_file_path_read_all_str(scratch, strf(scratch, "%s/saved", os_cur_directory(), String("saved")));
	Slice tokens = tokens_from_str(scratch, str);
	Parser p = parser_make(tokens);
	while(p.cur < p.tokens.count) {
		Token tok = tok_advance(p);
		if(tok.type == TokenType_Identifier) {
			if(str_match(tok.str, "Camera")) {
				tok_expect(p, TokenType_OpenBrace);
				tok_expect(p, TokenType_Identifier); g.cam.pos = parse_v3(p);
				tok_expect(p, TokenType_Identifier); g.cam.dir = parse_v3(p);
				tok_expect(p, TokenType_Identifier); g.cam.yaw = parse_f32(p);
				tok_expect(p, TokenType_Identifier); g.cam.pitch = parse_f32(p);
				tok_expect(p, TokenType_Identifier); g.cam.fov = parse_f32(p);
				tok_expect(p, TokenType_Identifier); g.cam.accel = parse_f32(p);
				tok_expect(p, TokenType_Identifier); g.cam.vel = parse_v3(p);
				tok_expect(p, TokenType_Identifier); g.cam.vel_friction = parse_f32(p);
				tok_expect(p, TokenType_CloseBrace);
			} else if(str_match(tok.str, "Things")) {
				tok_expect(p, TokenType_OpenBrace);
				while(tok_match(p, TokenType_OpenBrace)) {
					ThingDesc desc = {};
					tok_expect(p, TokenType_Identifier); desc.pos = parse_v3(p);
					tok_expect(p, TokenType_Identifier); desc.rot = parse_v4(p);
					tok_expect(p, TokenType_Identifier); desc.scale = parse_v3(p);
					tok_expect(p, TokenType_Identifier); map_get(g.mesh_id_from_str, hash(tok_advance(p).str), &desc.mesh_id);
					tok_expect(p, TokenType_Identifier); map_get(g.material_id_from_str, hash(tok_advance(p).str), &desc.mat_id);
					make_thing(desc);
					tok_expect(p, TokenType_CloseBrace);
				}
				tok_expect(p, TokenType_CloseBrace);
			} else if(str_match(tok.str, "ThingEnum")) {
				tok_expect(p, TokenType_OpenBrace);
				while(!tok_match(p, TokenType_CloseBrace)) {
					// var t = tok_expect(p, TokenType_Identifier);
					// u32 thing_idx = parse_u32(p) + 1;
					// u32 enum_idx = map_get(g.str_to_thing_enum, hash(t.str)).value;
					// g.thing_enums[enum_idx] = pool_get_handle(g.things.pool, thing_idx);
				}
			}
		}
	}

	// while(p.cur < p.tokens.count) {
	// 	Token tok = tok_advance(p);
	// 	if(tok.type == TokenType_Identifier) {
	// 		if(str_match(tok.str, "Camera")) {
	// 			dumb_struct_load(slice(members_of_Camera), &g.cam, &p);
	// 		} else if(str_match(tok.str, "Entity")) {
	// 			ThingId id = make_thing({});
	// 			Thing& e = get_thing(id);
	// 			dumb_struct_load(slice(members_of_Thing), &e, &p);
	// 			if(flag_has(e.flags, EntityFlag_Referenced)) {
	// 				if(str_match("monkey", e.name)) {
	// 					g.monkey0 = id;
	// 				} else if(str_match("axis_attached_to_cam", e.name)) {
	// 					g.axis_attached_to_cam_id = id;
	// 				} else if(str_match("rotating_cube", e.name)) {
	// 					g.cube0 = id;
	// 				} 
	// 			}
	// 		} else if(str_match(tok.str, "e")) {
	// 			ThingId e_id = make_thing({});
	// 			Thing& e = get_thing(e_id);
	// 			dumb_struct_load(slice(members_of_Thing), &e, &p);
	// 			g.cube1 = e_id;
	// 		}
	// 	}
	// }
}

void make_lights(u32 count, V2 rng) {
	var& g = *st;
	Loop(i, count) {
		Light light = {
			.pos = v3_rand(V3{-1300, 0, -600}, V3{1200, 800, 500}),
			.intensity = rand_f32(0.3f, 1),
			.color = u32_from_rgb(v3_rand(V3{}, v3(1))),
			.rad = rand_f32(rng.x, rng.y),
			.active = true,
		};
		pool_push(g.lights, light);
		g.lights_count++;
	}
}

void init_game() {
	ProfFunc;
	Scratch scratch;
	var& g = *st;

	///////////////////////////////////
	// Assets
	{
		var pip_state = array_push(g.pip_states, {
			.depth = {
				.compare = Gfx_CompareOp_Less,
				.write_enabled = true,
			}
		});
		var pip_state_line = array_push(g.pip_states, {
			.primitive_type = Gfx_PrimitiveType_Line,
			.depth = {
				.compare = Gfx_CompareOp_Less,
				.write_enabled = true,
			}
		});

		g.shader = {pip_state, ShaderType::Texture};
		// g.color_shader = {pip_state, ShaderType::E_Color};
		
		set_cubemap(make_texture({.name = "night_cubemap", .is_cube = true}));

		var mesh_set = [&](MeshEnum mesh_enum, MeshId id) { 
			g.meshes_ids[mesh_enum] = id;
			String str = str_copy(g.arena, meshes_strs[mesh_enum]);
			map_set(g.mesh_id_from_str, hash(str), id);
			g.str_from_mesh_id[id.idx] = str;
		};
		Rng3 triangle_aabb = rng3_empty();
		for(var v : triangle_vertices) rng3_push(triangle_aabb, v3(v.pos));
		mesh_set(Mesh_Triangle, make_mesh({.vertices = slice(triangle_vertices), .aabb = triangle_aabb}));
		Rng3 axis_aabb = rng3_empty();
		for(var v : axis_vertices) rng3_push(axis_aabb, v3(v.pos));
		mesh_set(Mesh_Axis, make_mesh({.vertices = slice(axis_vertices), .aabb = axis_aabb}));

		// Mesh
		var load_mesh = [&](MeshEnum enum_name, String name) {
			MeshId id = make_mesh({.name = name});
			g.meshes_ids[enum_name] = id;
			map_set(g.mesh_id_from_str, hash(name), id);
			g.str_from_mesh_id[id.idx] = str_copy(g.arena, name);
		};
		load_mesh(Mesh_Cube, "cube_ok_uv.glb");
		load_mesh(Mesh_MonkeyGlb, "monkey.glb");
		load_mesh(Mesh_CubeGlft, "cube.gltf");
		load_mesh(Mesh_Barrack, "castle.gltf");
		load_mesh(Mesh_CubeTest, "test_cube.glb");
		{
			var info = load_gltf2(g.arena, "t1.gltf", false);
			mesh_set(Mesh_T, make_mesh(gltf_mesh_descs(g.arena, info)[0]));
			array_push_elems(g.bones, info.bones);
			array_push_elems(g.inv_matrices, info.inv_matrices);
			g.anim = info.anim;
		}
		{
			// var info = load_gltf(g.arena, "Sponza.gltf", false);
			// g.model.meshes = push_slice(g.arena, MeshId, info.meshes.count);

			var info2 = load_gltf2(g.arena, "Sponza.gltf", false);
			var meshes_desc = gltf_mesh_descs(g.arena, info2);
			g.model.meshes = push_slice(g.arena, MeshId, meshes_desc.count);
			g.model.materials = push_slice(g.arena, MaterialId, meshes_desc.count);
			Loop(i, g.model.meshes.count) {
				g.model.meshes[i] = make_mesh(meshes_desc[i]);
				g.model.materials[i] = make_material({
				 .type = ShaderType::Texture,
				 .pip_state = pip_state,
				 .base_color = make_texture({.name = strf(g.arena, "sponza/%s", info2.attributes[i].texture)}),
				});
			}
		}

		// Texture
		var load_texture = [&](TextureEnum enum_name, String name) {
			TextureId id = make_texture({.name = name});
			g.textures_ids[enum_name] = id;
			map_set(g.texture_id_from_str, hash(name), id);
			g.str_from_texture_id[id.idx] = str_copy(g.arena, name);
		};
		load_texture(Texture_Orange, "orange_lines_512.png");
		load_texture(Texture_Container, "container.jpg");
		load_texture(Texture_Barrack, "castle_diffuse.png");
		load_texture(Texture_Bricks, "bricks.png");

		// Materials
		var set_mat = [&](MaterialEnum enum_name, Material desc) {
			MaterialId id = make_material(desc);
			g.materials_ids[enum_name] = id;
			String str = str_copy(g.arena, materials_strs[enum_name]);
			map_set(g.material_id_from_str, hash(str), id);
			g.str_from_material_id[id.idx] = str;
		};
		set_mat(Material_Dummy, {
			.type = ShaderType::Texture,
			.pip_state = pip_state,
			.props = default_material_props(),
			.base_color = g.textures_ids[Texture_Dummy],
		});
		set_mat(Material_Orange, {
			.type = ShaderType::Texture,
			.pip_state = pip_state,
			.props = default_material_props(),
			.base_color = g.textures_ids[Texture_Orange],
		});
		set_mat(Material_Container, {
			.type = ShaderType::Texture,
			.pip_state = pip_state,
			.props = default_material_props(),
			.base_color = g.textures_ids[Texture_Container],
		});
		set_mat(Material_Axis, {
			.type = ShaderType::VertColor,
			.pip_state = pip_state_line,
		});
		set_mat(Material_Line, {
			.type = ShaderType::E_Color,
			.pip_state = pip_state_line,
		});
		set_mat(Material_Barrack, {
			.type = ShaderType::Texture,
			.pip_state = pip_state,
			.props = default_material_props(),
			.base_color = g.textures_ids[Texture_Barrack],
		});
	}

	///////////////////////////////////
	// Camera
	{
		g.cam.pos = {0,0,5};
		g.cam.yaw = 180;
		g.cam.fov = 45;
		g.cam.vel_friction = 7.7f;
		g.cam.accel = 300;
		g.cam.dir = spherical_coord(1, g.cam.yaw, g.cam.pitch);
		g.view = m4x4_look_at(g.cam.pos, g.cam.dir, v3_up);
	}
	
	g.light = pool_push(g.lights, {
		.color = WHITE,
		.rad = 1000,
		.intensity = 1,
		.active = true,
		.pos = {2,2,0},
	});
	make_lights(25, V2{light_rad_min, light_rad_max});
	g.lights_count++;
	g.ambient = 0.1;
	g.scale = 0.5;
	g.game_input = true;
}

void update_game() {
	ProfFunc;
	Scratch scratch;
	var& g = *st;
	if(g.game_input) {
		MemCopy(&g.cur_input, os_get_keys(), 32);
		MemCopy(&g.prev_input, &g.cur_input, 32);
	}
	dev_update();

	array_clear(g.runtime_bones);
	array_push_elems(g.runtime_bones, slice(g.bones));
	update_animation(g.anim, {slice(g.runtime_bones)}, fract(time_now));

	// Test jobs
	#if 0
	{
		ProfBlock("push jobs");
		Loop(i, 2) {
			// thread_push({.fn = [](void* ctx) {os_sleep_ms(rand_u32()%6);}, .priority = TaskPriority_Low});
			thread_push(0, TaskPriority_High, [=]() { rand_u32(6); });
		}
		// WaitGroup id0 = thread_push({.fn = [](void* ctx) { os_sleep_ms(2); }});
		// WaitGroup id1 = thread_push({.fn = [](void* ctx) { os_sleep_ms(2); }});
		// WaitGroup id2 = thread_push({.fn = [](void* ctx) { os_sleep_ms(2); }});
		// WaitGroup id3 = thread_push({.fn = [](void* ctx) { os_sleep_ms(2); }});
		// TaskDesc tasks[] = {
		// 	{.fn = [](void* ctx) { os_sleep_ms(2); }},
		// 	{.fn = [](void* ctx) { os_sleep_ms(2); }},
		// 	{.fn = [](void* ctx) { os_sleep_ms(2); }},
		// 	{.fn = [](void* ctx) { os_sleep_ms(2); }},
		// };
		// WaitGroup batch = thread_push_batch(slice(tasks));
		// NoOp(id0);
		// NoOp(id1);
		// NoOp(id2);
		// NoOp(id3);
		// NoOp(batch);

		// thread_wg_wait(id0);
		// thread_wg_wait(id1);
		// thread_wg_wait(id2);
		// thread_wg_wait(id3);
		// thread_wg_wait(batch);

		// WaitGroup wg = {};
		thread_push(0, TaskPriority_High, [=]() { Info("hello"); }); // closure copied into the task
		// thread_push(&wg, &my_ctx, my_fn);															 // old-style ctx + fn still works
		// thread_wait(&wg);

		// thread_parallel_for(n, 256, &data, [](void* ctx, u32 base, u32 count) { /* ... */ });
	}
	#endif

	if(os_key_down(Key_Escape)) {
		os_window_close();
	}
	if(os_key_pressed(Key_U)) {
		if(g.cam.fps) {
			os_cursor_unlock();
		} else {
			os_cursor_lock();
		}
		g.cam.fps = !g.cam.fps;
	}
	if(os_key_pressed(Key_I)) {
		select_obj();
	}
	
	Loop(i, MaxThings) {
		var& t = g.things.pool.data[i];
		if(!t.active) continue;
		t.pos += t.vel * time_dt;
		draw_thing(pool_get_handle(g.things, i));
	}
	for(u32 i = 0; i < g.persistent_lines.count; i += 2) {
		draw_line(g.persistent_lines[i], g.persistent_lines[i+1], ColorWhite);
	}
	
	///////////////////////////////////
	// Camera
	{
		if(input_key_down(Key_LAlt) && os_key_pressed(Key_P)) {
			g.game_input = !g.game_input;
		}
		f32 rotation_speed = 180.0f * time_dt;
		if(input_key_down(Key_A)) {
			g.cam.yaw += rotation_speed;
		}
		if(input_key_down(Key_D)) {
			g.cam.yaw -= rotation_speed;
		}
		if(input_key_down(Key_R)) {
			g.cam.pitch += rotation_speed;
		}
		if(input_key_down(Key_F)) {
			g.cam.pitch -= rotation_speed;
		}
		if(g.cam.fps) {
			f32 rot_speed = 10;
			g.cam.pitch -= os_mouse_dt().y * time_dt * rot_speed;
			g.cam.yaw -= os_mouse_dt().x * time_dt * rot_speed;
		}
		f32 speed = 1;
		V3 mov = {};
		if(input_key_down(Key_W)) {
			mov += m4x4_view_forward(g.view);
		}
		if(input_key_down(Key_S)) {
			mov += m4x4_view_backward(g.view);
		}
		if(input_key_down(Key_Q)) {
			mov += m4x4_view_left(g.view);
		}
		if(input_key_down(Key_E)) {
			mov += m4x4_view_right(g.view);
		}
		if(input_key_down(Key_Space)) {
			mov.y += 1.0f;
		}
		if(input_key_down(Key_X)) {
			mov.y -= 1.0f;
		}
		if(input_key_down(Key_Shift)) {
			speed *= 10;
		}
		if(input_key_down(Key_LAlt)) {
			speed *= 0.1;
		}
		mov *= g.cam.accel * speed;
		f32 dt = time_dt;

		g.cam.vel += mov * dt;
		g.cam.pos += g.cam.vel * dt;
		g.cam.vel -= g.cam.vel * g.cam.vel_friction * dt;
		V4 yaw = quat_axis_angle(v3_up, deg2rad(g.cam.yaw+180));
		V4 pitch = quat_axis_angle(v3_right, deg2rad(g.cam.pitch));
		V4 quat = quat_mul(yaw, pitch);
		g.cam.dir = quat_back(quat);
		g.view = m4x4_look_at(g.cam.pos, g.cam.pos + g.cam.dir, quat_up(quat));
		g.proj = m4x4_perspective(deg2rad(g.cam.fov), f32(os_win_width()) / os_win_height(), 0.1f, 5000.0f);
		g.view_proj = g.proj * g.view;
		g.inv_view = m4x4_look_at_inverse(g.cam.pos, g.cam.pos + g.cam.dir);
		g.inv_proj = m4x4_perspective_inverse(deg2rad(g.cam.fov), f32(os_win_width()) / os_win_height(), 0.1f, 1000.0f);
		g.inv_view_proj = g.inv_view * g.inv_proj;

		// f32 ratio = f32(os_win_width()) / os_win_height();
		// f32 height = 40;
		// f32 width = height * ratio;
		// projection = m4x4_orthographic(-width,width,-height,height,0.1f,1000);
	}

	// XYZ Axis at center
	{
		f32 line_len = 5;
		V3 pos = {0, 0.1f, 0};
		draw_line(pos, line_len * v3_right, ColorRed);
		draw_line(pos, line_len * v3_up, ColorGreen);
		draw_line(pos, line_len * v3_forward, ColorBlue);
	}

	// Axis aligned at edge of screen
	{
		M4x4& view = st->view;
		V3 forward = m4x4_view_forward(view);
		V3 right   = m4x4_view_right(view);
		V3 up      = m4x4_view_up(view);
		f32 dist = 1.0f;
		f32 xoff = 0.3f;
		f32 yoff = 0.3f;
		V3 pos = g.cam.pos + forward*dist + right*xoff + up*yoff;
		draw_mesh_trs(g.meshes_ids[Mesh_Axis], g.materials_ids[Material_Axis], pos, quat_identity, v3(0.1f));
	}
	draw_mesh(g.meshes_ids[Mesh_Barrack], g.materials_ids[Material_Barrack], V3{0,0,-40});
	draw_grid(v3(0), 40, 2, u32_from_rgba(v4(0.8)));

	// draw_mesh(g.meshes_ids[Mesh_T], g.materials_ids[Material_Container], V3(-2,0,2), DrawCallFlag_Skeleton);
	draw_mesh(g.meshes_ids[Mesh_T], g.materials_ids[Material_Container], {}, DrawCallFlag_Skeleton);
	// draw_mesh(g.meshes_ids[Mesh_T], g.materials_ids[Material_Container], g_pos);

	// draw_mesh(g.meshes_ids[Mesh_Cube], g.materials_ids[Material_Container], V3(2,0,3));
	// draw_mesh(g.meshes_ids[Mesh_CubeTest], g.materials_ids[Material_Orange], V3(2,0,5));
	
	Loop(i, g.model.meshes.count) {
		// draw_mesh(g.model.meshes[i], g.materials_ids[Material_Orange], V3());
		draw_mesh(g.model.meshes[i], g.model.materials[i], V3());
	}
	// draw_mesh(g.mesh, g.materials_ids[Material_Orange], V3());

	// draw_mesh(g.meshes_ids[Mesh_Cube],a, DrawCall)
	// pool_get(g.lights, g.light).pos = g.cam.pos;
	// draw_mesh_trs(Mesh_Cube, g.shader, GREEN, pool_get(g.lights, g.light).pos, quat_identity, V3(0.2));
	draw_mesh_trs(Mesh_Cube, g.shader, GREEN, pool_get(g.lights, g.light).pos, quat_identity, v3(1));
	LoopOff(i, 1, MaxLights) {
		var& light = g.lights.pool.data[i];
		if(!light.active) continue;
		// light.rad = 1000;

		draw_mesh_trs(Mesh_Cube, g.shader, light.color, light.pos, quat_identity, v3(1));
	}

	// Loop(i, MaxLights) {
	// 	var& light = g.lights.pool.data[i];
	// 	if(!light.active) continue;
	// 	V4 q = quat_axis_angle(v3_up, time_dt);
	// 	light.pos = quat_rotate(q, light.pos);
	// }


}
