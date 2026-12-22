#include "game.h"

#include "gfx.cpp"
#include "meta.cpp"

#include "generated.h"
global_var GlobalState* st;

const GFX_PipelineState g_pip_states[] = {
	[PipState_Def] = {
			.depth = {
				.compare = GFX_CompareOp_LessEqual,
				.write_enabled = true,
			},
	},
	[PipState_Line] = {
			.primitive_type = GFX_PrimitiveType_Line,
			.depth = {
				.compare = GFX_CompareOp_LessEqual,
				.write_enabled = true,
			}
	},
	[PipState_Blend] = {
			.depth = {
				.compare = GFX_CompareOp_Less,
			},
			.blend_enable = true,
			.blend_equation = {
				.src_factor_rgb = GFX_BlendFactor_SrcAlpha,
				.dst_factor_rgb = GFX_BlendFactor_OneMinusSrcAlpha,
				.src_factor_alpha = GFX_BlendFactor_SrcAlpha,
				.dst_factor_alpha = GFX_BlendFactor_OneMinusSrcAlpha,
			}
	},
	[PipState_BlendLine] = {
			.depth = {
				.compare = GFX_CompareOp_Less,
			},
			.primitive_type = GFX_PrimitiveType_Line,
			.blend_enable = true,
			.blend_equation = {
				.src_factor_rgb = GFX_BlendFactor_SrcAlpha,
				.dst_factor_rgb = GFX_BlendFactor_OneMinusSrcAlpha,
				.src_factor_alpha = GFX_BlendFactor_SrcAlpha,
				.dst_factor_alpha = GFX_BlendFactor_OneMinusSrcAlpha,
			},
	},
	[PipState_BlendStrip] = {
			.depth = {
				.compare = GFX_CompareOp_Less,
			},
			.primitive_type = GFX_PrimitiveType_TriangleStrip,
			.blend_enable = true,
			.blend_equation = {
				.src_factor_rgb = GFX_BlendFactor_SrcAlpha,
				.dst_factor_rgb = GFX_BlendFactor_OneMinusSrcAlpha,
				.src_factor_alpha = GFX_BlendFactor_SrcAlpha,
				.dst_factor_alpha = GFX_BlendFactor_OneMinusSrcAlpha,
			}
	},
	[PipState_Sky] = {},
};

u64 key_opaque(u64 layer, u64 pip, u64 mesh, f32 depth) {
	return layer << 60 | 0ull << 59 | pip << 48 | mesh << 32 | sort_u32_from_f32(depth);
}
u64 key_transparent(u64 layer, f32 depth) {
	return layer << 60 | 1ull << 59 | ~sort_u32_from_f32(depth);
}
u32 key_layer(u64 k)          { return k >> 60; }
b32 key_is_transparent(u64 k) { return (k >> 59) & 1; }
u32 key_pip(u64 k)            { return (k >> 48) & ((1 << 11) - 1); }
u32 key_mesh(u64 k)           { return (k >> 32) & ((1 << 16) - 1); }

GFX_Cmd r_cur_cmd() { return st->render_cmds[st->cur_frame]; }

void r_prof_begin_block(GFX_Cmd cmd, String name) {
	var& g = *st;
	if(prof_st.paused) return;
	g.inflight_query_count[g.cur_frame]++;
	u32 idx = array_push(g.in_flight_events[g.cur_frame], {
		.depth = g.stack_depth,
		.name = name,
	});
	g.stack_idx[g.stack_depth++] = idx;
	gfx_cmd_write_timestamp(cmd, g.query_pools[g.cur_frame], idx*2);
	gfx_cmd_begin_query(cmd, g.stats_query_pools[g.cur_frame], idx);
}

void r_prof_end_block(GFX_Cmd cmd) {
	var& g = *st;
	if(prof_st.paused) return;
	g.stack_depth--;
	u32 idx = g.stack_idx[g.stack_depth];
	gfx_cmd_write_timestamp(cmd, g.query_pools[g.cur_frame], idx*2 + 1);
	gfx_cmd_end_query(cmd, g.stats_query_pools[g.cur_frame], idx);
}

u64 r_push_buffer(R_Buffer& buf, u64 size) {
	u64 res = offset_push(buf.pos, size) + buf.buf;
	Assert(buf.pos < buf.size);
	return res;
}

void r_make_mipmaps(GFX_Cmd cmd, GFX_Image img, u32 mip_count, u32 width, u32 height, GFX_Sync* out_sync) {
	LoopOff(i, 1, mip_count) {
		u32 base_mip = i - 1;
		gfx_cmd_image_barrier_now(cmd, img, out_sync, GFX_Sync_TransferSrc, 0, 1, base_mip, 1);
		u32 old_width = width;
		u32 old_height = height;
		width = width > 1 ? width / 2 : 1;
		height = height > 1 ? height / 2 : 1;
		gfx_cmd_blit(cmd, img, img, Rng2u{.max = {old_width, old_height}}, Rng2u{.max = {width, height}}, base_mip, i);
		gfx_cmd_image_barrier_now(cmd, img, out_sync, GFX_Sync_ShaderRead, 0, 1, base_mip, 1);
		*out_sync = GFX_Sync_TransferDst;
	}
	gfx_cmd_image_barrier_now(cmd, img, out_sync, GFX_Sync_ShaderRead, 0, 1, mip_count - 1, 1);
}

void r_stage_pump() {
	Scratch scratch;
	var& g = *st;
	u64 done = gfx_semaphore_counter(g.stage_semaphore);
	while(queue_count(g.in_flight) && queue_front(g.in_flight).val <= done) {
		os_mutex_lock(g.stage_mutex);
		ring_release_to(g.stage_ring, queue_front(g.in_flight).ring_end);
		os_mutex_unlock(g.stage_mutex);
		os_futex_wake(&g.stage_epoch, I32_MAX);
		queue_pop(g.in_flight);
	}
	if(queue_full(g.in_flight)) return;
	os_mutex_lock(g.stage_mutex);
	var ops = push_slice(scratch, R_UploadOp, queue_count(g.stage_ops));
	for(var& o : ops) o = queue_pop(g.stage_ops);
	u64 ring_end = g.stage_ring.write;
	u64 value = ops.count ? g.stage_next_value++ : 0;
	os_mutex_unlock(g.stage_mutex);
	if(!ops.count) return;

	var cmd = g.upload_cmds[value % FRAMES_IN_FLIGHT];
	gfx_begin_cmd(cmd);
	for(var& op : ops) {
		if(op.img.h) {
			GFX_Sync sync = {};
			gfx_cmd_image_barrier_now(cmd, op.img, &sync, GFX_Sync_TransferDst, 0, op.img_count, 0, op.mip_count);
			gfx_cmd_copy_buffer_to_image(cmd, op.img, op.width, op.height, op.img_count, op.stage_off);
			if(op.mip_count > 1) r_make_mipmaps(cmd, op.img, op.mip_count, op.width, op.height, &sync);
			gfx_cmd_image_barrier_now(cmd, op.img, &sync, GFX_Sync_ShaderRead, 0, op.img_count, 0, op.mip_count);
		} else {
			gfx_cmd_copy_buffer(cmd, op.dst, op.stage_off, op.size);
		}
	}
	gfx_end_cmd(cmd);
	VkCommandBuffer cmds[] = {cmd};
	GFX_SemaphoreSubmit signal[] = {{g.stage_semaphore, value}};
	gfx_submit({.cmds = slice(cmds), .signal = slice(signal)});
	queue_push(g.in_flight, {cmd, value, ring_end});
}

u64 r_upload(Slice<R_UploadOp> ops) {
	var& g = *st;
	u64 total = 0;
	for(var& op : ops) {
		op.size = 0;
		for(var s : op.src) op.size += s.count;
		total += op.size;
	}
	Assert(total <= STAGE_BUFFER_SIZE);
	For {
		u32 epoch = atomic_load(&g.stage_epoch);
		os_mutex_lock(g.stage_mutex);
		u64 base;
		if(ring_try_alloc(g.stage_ring, total, &base)) {
			u64 off = 0;
			for(var& op : ops) {
				op.stage_off = u64(g.stage_ring.base) + base + off;
				for(var s : op.src) {
					mem_copy(g.stage_ring.base + base + off, s);
					off += s.count;
				}
				queue_push(g.stage_ops, op);
			}
			u64 ticket = g.stage_next_value;
			os_mutex_unlock(g.stage_mutex);
			return ticket;
		}
		os_mutex_unlock(g.stage_mutex);
		if(tctx.id == 0) {
			r_stage_pump();
			if(queue_count(g.in_flight)) r_stage_wait(queue_front(g.in_flight).val);
			r_stage_pump();
		} else {
			os_futex_wait(&g.stage_epoch, epoch);
		}
	}
}

void r_stage_wait(u64 ticket) {
	if(tctx.id == 0) r_stage_pump();
	gfx_wait_semaphore(st->stage_semaphore, ticket);
}

TextureDesc decode_image(Bytes img) {
	u32 required_channel_count = 4;
	u32 channel_count;
	TextureDesc res = {};
	res.data = stbi_load_from_memory(img.data, img.count, (i32*)&res.width, (i32*)&res.height, (i32*)&channel_count, required_channel_count);
	Assert(res.data);
	return res;
}

void load_texture(TextureDesc* desc) {
	Scratch scratch;
	if(!desc->name.size) return;
	u32 required_channel_count = 4;
	u32 channel_count;
	if(desc->is_cube) {
		String sides[] = {
			"right", "left",
			"top", "bottom",
			"front", "back",
		};
		Loop(i, ArrayCount(sides)) {
			String name = strf(scratch, "%s/%s/%s%s", st->texture_dir, desc->name, sides[i], S(".png"));
			var buf = os_file_path_read_all(scratch, name);
			u8* res = stbi_load_from_memory(buf.data, buf.count, (i32*)&desc->width, (i32*)&desc->height, (i32*)&channel_count, required_channel_count);
			Assert(res);
			desc->cube[i] = res;
		}
	} else {
		String path = strf(scratch, "%s/%s", st->texture_dir, desc->name);
		var buf = os_file_path_read_all(scratch, path);
		u8* res = stbi_load_from_memory(buf.data, buf.count, (i32*)&desc->width, (i32*)&desc->height, (i32*)&channel_count, required_channel_count);
		Assert(res);
		desc->data = res;
	}
}

void load_mesh(Allocator arena, MeshDesc* desc) {
	if(!desc->name.size) return;
	Scratch scratch(arena);
	String format = str_skip_last_dot(desc->name);
	String s = desc->name;
	if(str_match(format, "glb")) {
		*desc = gltf_mesh_descs(arena, load_gltf2(arena, desc->name, true))[0];
	} else if(str_match(format, "gltf")) {
		*desc = gltf_mesh_descs(arena, load_gltf2(arena, desc->name, false))[0];
	} else {
		InvalidPath;
	}
	desc->name = s;
}

Texture dummy_texture(b32 is_cube) { return is_cube ? st->textures[Texture_DummyCubeMap] : st->textures[Texture_Dummy]; }
Mesh dummy_mesh() { return st->meshes[Mesh_Dummy]; }

TexUpload upload_texture(TextureDesc desc) {
	Scratch scratch;
	u32 count = desc.is_cube ? 6 : 1;
	u32 mip_count = desc.mipmaps ? bit_width(Max(desc.width, desc.height)) : 1;
	u64 face_size = desc.width * desc.height * gfx_format_bytesize(desc.format);
	var data = alloca_slice(Bytes, count);
	Loop(i, count) data[i] = {desc.cube[i], face_size};
	GFX_Image img = gfx_make_image(desc.is_cube ? GFX_ImageType_Cube : GFX_ImageType_2D, desc.width, desc.height, count, desc.format, 1, mip_count);
	GFX_View view = gfx_make_view(desc.is_cube ? GFX_ViewType_Cube : GFX_ViewType_2D, img, desc.format, 0, count, 0, mip_count);
	R_UploadOp ops[] = {{.img = img, .src = data, .img_count = count, .mip_count = mip_count, .format = desc.format, .width = desc.width, .height = desc.height}};
	return {img, view, r_upload(slice(ops))};
}

Texture build_texture_blocking(TextureDesc desc) {
	var& g = *st;
	DefSet(desc.format, GFX_Format_RGBA8);
	load_texture(&desc);
	TexUpload u = upload_texture(desc);
	r_stage_wait(u.ticket);
	u32 count = desc.is_cube ? 6 : 1;
	u32 mip_count = desc.mipmaps ? bit_width(Max(desc.width, desc.height)) : 1;
	u32 idx = desc.is_cube ? g.texture_count++ : g.cubemap_count++;
	gfx_bind_view(u.view, desc.is_cube ? Binding_CubeTextures : Binding_Textures, idx);
	return {u.img, u.view, .width = desc.width, .height = desc.height, .count = count, .mip_count = mip_count, .format = desc.format, .descriptor_idx = idx};
}

TextureId make_texture_blocking(TextureDesc desc) {
	var& g = *st;
	Texture tex = build_texture_blocking(desc);
	return {array_push(g.textures, tex)};
}

void make_texture_blocking_at(TextureId slot, TextureDesc desc) {
	var& g = *st;
	Assert(slot.idx < Texture_COUNT);
	Texture tex = build_texture_blocking(desc);
	g.textures[slot.idx] = tex;
}

void build_texture_async(TextureId tex_id, TextureDesc desc) {
	DefSet(desc.format, GFX_Format_RGBA8);
	thread_push(0, TaskPriority_Low, [=]() {
		var& g = *st;
		TextureDesc d = desc;
		load_texture(&d);
		TexUpload u = upload_texture(d);
		u32 count = d.is_cube ? 6 : 1;
		u32 mip_count = d.mipmaps ? bit_width(Max(d.width, d.height)) : 1;
		u32 idx = d.is_cube ? atomic_inc(&g.texture_count) : atomic_inc(&g.cubemap_count);
		gfx_bind_view(u.view, d.is_cube ? Binding_CubeTextures : Binding_Textures, idx);
		MutexScope(g.pending_mutex) array_push(g.pending, {
			.type = PendingType_Texture, .ticket = u.ticket,
			.texture_id = tex_id, .texture = {u.img, u.view, .width = d.width, .height = d.height, .count = count, .mip_count = mip_count, .format = d.format, .descriptor_idx = idx}
		});
	});
}

TextureId make_texture_async(TextureDesc desc) {
	var& g = *st;
	TextureId tex_id = {array_push(g.textures, dummy_texture(desc.is_cube))};
	build_texture_async(tex_id, desc);
	return tex_id;
}

void make_texture_async_at(TextureId slot, TextureDesc desc) {
	Assert(slot.idx < Texture_COUNT);
	build_texture_async(slot, desc);
}

Mesh build_mesh_blocking(MeshDesc desc) {
	var& g = *st;
	Scratch scratch;
	load_mesh(scratch, &desc);
	os_mutex_lock(g.gpu_buf_mutex);
	u32 vert_dst = r_push_buffer(g.gpu_vertices, slice_bytes(desc.vertices));
	u32 base_vert = (vert_dst - g.gpu_vertices.buf) / sizeof(Vertex);
	u32 index_dst	= 0;
	u32 base_index = 0;
	if(desc.indices.count) {
		index_dst = r_push_buffer(g.gpu_indices, slice_bytes(desc.indices));
		base_index = (index_dst - g.gpu_indices.buf) / sizeof(u32);
	}
	os_mutex_unlock(g.gpu_buf_mutex);
	Bytes vert[] = {bytes_from(desc.vertices)};
	Bytes index[] = {bytes_from(desc.indices)};
	R_UploadOp ops[] = {
		{.dst = vert_dst, .src = slice(vert)},
		{.dst = index_dst, .src = slice(index)}
	};
	u64 ticket = r_upload(slice(ops));
	Mesh mesh = {
		.base_vert = base_vert,
		.vert_count = u32(desc.vertices.count),
		.base_index = base_index,
		.index_count = u32(desc.indices.count),
		.aabb = desc.aabb,
		.rad = rng3_radius(desc.aabb),
	};
	return mesh;
	r_stage_wait(ticket);
}

MeshId make_mesh_blocking(MeshDesc desc) {
	var& g = *st;
	Mesh mesh = build_mesh_blocking(desc);
	return {array_push(g.meshes, mesh)};
}

void make_mesh_blocking_at(MeshId slot, MeshDesc desc) {
	var& g = *st;
	Assert(slot.idx < Mesh_COUNT);
	Mesh mesh = build_mesh_blocking(desc);
	g.meshes[slot.idx] = mesh;
}

void build_mesh_async(MeshId mesh_id, MeshDesc desc) {
	thread_push(0, TaskPriority_Low, [=]() {
		Scratch scratch;
		var& g = *st;
		MeshDesc d = desc;
		load_mesh(scratch, &d);
		os_mutex_lock(g.gpu_buf_mutex);
		u32 vert_dst = r_push_buffer(g.gpu_vertices, slice_bytes(d.vertices));
		u32 base_vert = (vert_dst - g.gpu_vertices.buf) / sizeof(Vertex);
		u32 index_dst	= 0;
		u32 base_index = 0;
		if(d.indices.count) {
			index_dst = r_push_buffer(g.gpu_indices, slice_bytes(d.indices));
			base_index = (index_dst - g.gpu_indices.buf) / sizeof(u32);
		}
		os_mutex_unlock(g.gpu_buf_mutex);
		Bytes vert[] = {bytes_from(d.vertices)};
		Bytes index[] = {bytes_from(d.indices)};
		R_UploadOp ops[] = {
			{.dst = vert_dst, .src = slice(vert)},
			{.dst = index_dst, .src = slice(index)}
		};
		u64 ticket = r_upload(slice(ops));
		MutexScope(g.pending_mutex) array_push(g.pending, {
			.type = PendingType_Mesh,
			.ticket = ticket,
			.mesh_id = mesh_id,
			.mesh = {
				.base_vert = base_vert,
				.vert_count = u32(d.vertices.count),
				.base_index = base_index,
				.index_count = u32(d.indices.count),
				.aabb = d.aabb,
				.rad = rng3_radius(d.aabb),
			}
		});
	});
}

MeshId make_mesh_async(MeshDesc desc) {
	ProfFunc;
	var& g = *st;
	MeshId mesh_id = {array_push(g.meshes, dummy_mesh())};
	build_mesh_async(mesh_id, desc);
	return mesh_id;
}

void make_mesh_async_at(MeshId slot, MeshDesc desc) {
	ProfFunc;
	Assert(slot.idx < Mesh_COUNT);
	build_mesh_async(slot, desc);
}

// FontId make_font(FontDesc desc) {
// 	Scratch scratch;
// 	var& g = *st;
// 	FontId font_id = {array_push(g.fonts, g.fonts[g.font_ids[Font_Dummy].idx])};
// 	thread_push({}, {}, [=]() {
// 		Scratch scratch;
// 		var& g = *st;
// 		String path = strf(scratch, "%s/%s", st->font_dir, desc.name);
// 		Slice data = os_file_path_read_all(scratch, path);
// 		stbtt_bakedchar characters_info[96];
// 		u32 font_height = desc.font_height;
// 		u32 pixels_size = 96 * Square(font_height);
// 		u32 dim = Sqrt(pixels_size);
// 		u32 width = round_up(dim, font_height);
// 		u32 height = round_up(dim, font_height);
// 		u8* pixels = push_buffer(scratch, width*height);
// 		stbtt_BakeFontBitmap(data.data, 0, font_height, pixels, width, height, 32, 96, characters_info);
// 		TextureId texture_id = make_texture_async({.width = width, .height = height, .data = pixels, .format = GFX_Format_R8});
// 		Font font = {.font_height = font_height, .texture = texture_id};
// 		Loop(i, ArrayCount(font.glyphs)) {
// 			stbtt_bakedchar bakedchar = characters_info[i];
// 			font.glyphs[i] = {
// 				.rect.x0 = bakedchar.x0,
// 				.rect.y0 = bakedchar.y0,
// 				.rect.x1 = bakedchar.x1,
// 				.rect.y1 = bakedchar.y1,
// 				.xoff = bakedchar.xoff,
// 				.yoff = bakedchar.yoff,
// 				.xadvance = bakedchar.xadvance,
// 			};
// 		}
// 		MutexScope(g.font_mutex) queue_push(g.waiting_fonts, {
// 			.id = font_id,
// 			.font = font,
// 		});
// 	});
// 	return font_id;
// }

// FontId make_font_idle(FontDesc desc) {
// 	Scratch scratch;
// 	var& g = *st;
// 	String path = strf(scratch, "%s/%s", st->font_dir, desc.name);
// 	Slice data = os_file_path_read_all(scratch, path);
// 	stbtt_bakedchar characters_info[96];
// 	u32 font_height = desc.font_height;
// 	u32 pixels_size = 96 * Square(font_height);
// 	u32 dim = Sqrt(pixels_size);
// 	u32 width = round_up(dim, font_height);
// 	u32 height = round_up(dim, font_height);
// 	u8* pixels = push_buffer(g.arena, width*height);
// 	stbtt_BakeFontBitmap(data.data, 0, font_height, pixels, width, height, 32, 96, characters_info);
// 	TextureId texture_id = make_texture_blocking({.width = width, .height = height, .data = pixels, .format = GFX_Format_R8});
// 	Font font = {.font_height = font_height, .texture = texture_id};
// 	Loop(i, ArrayCount(font.glyphs)) {
// 		stbtt_bakedchar bakedchar = characters_info[i];
// 		font.glyphs[i] = {
// 			.rect.x0 = bakedchar.x0,
// 			.rect.y0 = bakedchar.y0,
// 			.rect.x1 = bakedchar.x1,
// 			.rect.y1 = bakedchar.y1,
// 			.xoff = bakedchar.xoff,
// 			.yoff = bakedchar.yoff,
// 			.xadvance = bakedchar.xadvance,
// 		};
// 	}
// 	FontId res = {array_push(g.fonts, font)};
// 	return res;
// }

void reload_shader(String name) {
	Scratch scratch;
	var& g = *st;
	log_info("reload '%s' shader", name);
	var code = os_file_path_read_all(scratch, strf(scratch, "%s/%s.spv", st->shader_compiled_dir, name));
	g.shd = gfx_make_shader(code);
	for(var& pip : g.pipelines) {
		pip.desc.shader = g.shd;
		pip.pip = gfx_make_pipeline(pip.desc);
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
		os_file_path_write_all(saved_time_stamps, bytes_from(&data));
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
			.name = str_copy(arena, f.shader_name),
		};
		log_debug("%s", f.file_path);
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

void bind_pipeline(u32 pip) {
	var& g = *st;
	g.cur_pip = pip;
	gfx_cmd_bind_pipeline(r_cur_cmd(), g.pipelines[pip].pip);
}

void apply_pip_state(GFX_PipelineState s) {
	var& g = *st;
	var cmd = r_cur_cmd();
	DefSet(s.primitive_type, GFX_PrimitiveType_Triangle);
	DefSet(s.face_winding, GFX_FaceWinding_CCW);
	DefSet(s.depth.compare, GFX_CompareOp_Always);
	DefSet(s.color_write_mask, GFX_ColorMask_RGBA);
	DefSet(s.blend_equation.op_rgb, GFX_BlendOp_Add);
	DefSet(s.blend_equation.op_alpha, GFX_BlendOp_Add);
	DefSet(s.sample_count, DEFAULT_SAMPLE_COUNT);
	b32 new_pip = false;
	if(g.cur_pip != g.prev_pip) {
		g.prev_pip = g.cur_pip;
		new_pip = true;
	}
	var& prev = g.prev_pip_state;
	if(new_pip || s.primitive_type != prev.primitive_type) {
		gfx_cmd_primitive_type(cmd, s.primitive_type);
	}
	if(new_pip || s.cull_mode != prev.cull_mode) {
		gfx_cmd_cull_mode(cmd, s.cull_mode);
	}
	if(new_pip || s.face_winding != prev.face_winding) {
		gfx_cmd_face_winding(cmd, s.face_winding);
	}
	if(new_pip || s.depth.test_disable != prev.depth.test_disable) {
		gfx_cmd_depth_test(cmd, s.depth.test_disable);
	}
	if(new_pip || s.depth.write_enabled != prev.depth.write_enabled) {
		gfx_cmd_depth_write(cmd, s.depth.write_enabled);
	}
	if(new_pip || s.depth.compare != prev.depth.compare) {
		gfx_cmd_depth_compare(cmd, s.depth.compare);
	}
	if(new_pip || s.blend_enable != prev.blend_enable) {
		gfx_cmd_color_blend_enable(cmd, s.blend_enable);
	}
	if(s.blend_enable) {
		GFX_BlendEquation b = s.blend_equation;
		GFX_BlendEquation pb = prev.blend_equation;
		if(new_pip || b.src_factor_rgb != pb.src_factor_rgb || b.dst_factor_rgb != pb.dst_factor_rgb || b.op_rgb != pb.op_rgb ||
					b.src_factor_alpha != pb.src_factor_alpha || b.dst_factor_alpha != pb.dst_factor_alpha || b.op_alpha != pb.op_alpha)
		{
			gfx_cmd_color_blend_equation(cmd, s.blend_equation);
		}
	}
	if(new_pip || s.color_write_mask != prev.color_write_mask) {
		gfx_cmd_color_write_mask(cmd, s.color_write_mask);
	}
	if(new_pip || s.sample_count != prev.sample_count) {
		gfx_cmd_sample(cmd, s.sample_count);
	}
	if(new_pip) {
		gfx_cmd_sample_mask(cmd, s.sample_count, U32_MAX);
		gfx_cmd_alpha_to_coverage(cmd, false);
	}
	g.prev_pip_state = s;
}

void r_init() {
	ProfFunc;
	Scratch scratch;
	var& g = *st;
	g.scale = 1;
	g.stage_next_value = 1;
	gfx_init();

	g.transition_cmd = gfx_make_cmd();
	Loop(i, FRAMES_IN_FLIGHT) {
		g.render_cmds[i] = gfx_make_cmd();
		g.query_pools[i] = gfx_make_query(GFX_QueryType_Timestamp, R_MAX_TIME_STAMPS);
		g.stats_query_pools[i] = gfx_make_query(GFX_QueryType_Stats, R_MAX_TIME_STAMPS);
		g.in_flight_fences[i] = gfx_make_fence();
		g.upload_cmds[i] = gfx_make_cmd();
	}
	Loop(i, g.gfx.images_in_flight) {
		g.render_complete_semaphores[i] = gfx_make_semaphore(0, true);
		g.image_available_semaphores[i] = gfx_make_semaphore(0, true);
	}
	g.in_flight_cal[g.cur_frame] = gfx_callibrate();
	
	g.stage_buffer = gfx_make_buffer(STAGE_BUFFER_SIZE, 0);
	g.stage_ring = ring_make((u8*)g.stage_buffer, STAGE_BUFFER_SIZE);
	g.stage_semaphore = gfx_make_semaphore(0);
	
	ProfScope("descriptors") {
		struct R_BufferDesc {
			u32 binding;
			u64 size;
			b32 gpu;
			void* out_buf;
			b32 no_double;
		};
		var r_make_binding_buffers = [](Slice<R_BufferDesc> descs) {
			for(var desc : descs) {
				gfx_make_bind(GFX_BindType_Storage, desc.binding, 1);
				u64 buf = gfx_make_buffer(desc.no_double ? desc.size : desc.size * FRAMES_IN_FLIGHT, desc.gpu);
				if(desc.out_buf) *(u64*)desc.out_buf = buf;
				gfx_bind_buffer(buf, desc.size, desc.binding);
			}
		};
		gfx_make_bind(GFX_BindType_Image, Binding_Textures, GFX_MAX_IMAGES);
		gfx_make_bind(GFX_BindType_Sampler, Binding_Samplers, GFX_MAX_SAMPLERS);
		gfx_make_bind(GFX_BindType_Image, Binding_CubeTextures, GFX_MAX_CUBES);
		g.gpu_vertices.size = 128*MB;
		g.gpu_indices.size = 64*MB;
		R_BufferDesc buffers[] = {
			{
				.binding = Binding_Vertices,
				.size = g.gpu_vertices.size,
				.gpu = true,
				.out_buf = &g.gpu_vertices.buf,
				.no_double = true,
			},
			{
				.binding = Binding_Indices,
				.size = g.gpu_indices.size,
				.gpu = true,
				.out_buf = &g.gpu_indices.buf,
				.no_double = true,
			},
			{
				.binding = Binding_CpuVertices,
				.size = 1*MB,
				.out_buf = &g.cpu_vertices,
			},
			{
				.binding = Binding_State,
				.size = sizeof(GpuState),
				.out_buf = &g.cpu_state,
			},
			// {
			// 	.binding = Binding_Materials,
			// 	.size = sizeof(Material) * MAX_MATERIALS,
			// 	.out_buf = &g.cpu_materials,
			// },
			{
				.binding = Binding_DrawCtx,
				.size = sizeof(GpuDrawObj) * MAX_ENTS,
				.out_buf = &g.cpu_objs,
			},
			{
				.binding = Binding_UI_RectBinding,
				.size = sizeof(UI_Rect) * MAX_UI_RECTS,
				.out_buf = &g.cpu_ui_rects,
			},
			{
				.binding = Binding_SkinMatrices,
				.size = sizeof(M4x4) * MAX_SKIN_MATRICES,
				.out_buf = &g.cpu_skin_matrices,
			},
			{
				.binding = Binding_Lights,
				.size = sizeof(GpuLight) * MAX_LIGHTS,
				.out_buf = &g.cpu_lights,
			},
			{
				.binding = Binding_DrawCallMesh,
				.size = sizeof(DrawCall) * MAX_DRAW_CALLS,
				.out_buf = &g.cpu_draws,
			},
			{
				.binding = Binding_Insts,
				.size = sizeof(u32) * MAX_DRAW_CALLS,
				.out_buf = &g.cpu_insts,
			}
		};
		r_make_binding_buffers(slice(buffers));
		gfx_flush_descriptors();
	}

	ProfScope("render targers") {
		#if 0
		u32 width = os_win_width();
		u32 height = os_win_height();
		var format = g.gfx.swapchain.format;
		g.color_target = {
			.img = gfx_make_image(GFX_ImageType_2D, width, height, 1, g.gfx.swapchain.format, DEFAULT_SAMPLE_COUNT),
			.width = width, .height = height,
		};
		g.color_target.view = gfx_make_view(GFX_ViewType_2D, g.color_target.img, format);
		g.resolve_target = {
			.img = gfx_make_image(GFX_ImageType_2D, width, height, 1, g.gfx.swapchain.format, 1),
			.width = width, .height = height,
		};
		g.resolve_target.view = gfx_make_view(GFX_ViewType_2D, g.resolve_target.img, format);
		g.depth_target = {
			.img = gfx_make_image(GFX_ImageType_2D, width, height, 1, GFX_Format_DepthStencil, DEFAULT_SAMPLE_COUNT),
			.width = width, .height = height,
		};
		g.depth_target.view = gfx_make_view(GFX_ViewType_2D, g.depth_target.img, GFX_Format_DepthStencil);

		g.transition_cmd = gfx_make_cmd();
		Loop(i, FRAMES_IN_FLIGHT) g.upload_cmds[i] = gfx_make_cmd();
		GFX_Barriers b = {};
		gfx_image_barrier(b, g.color_target.img, nil, GFX_Sync_ColorAttachment);
		gfx_image_barrier(b, g.depth_target.img, nil, GFX_Sync_DepthAttachment, 0,1,0,1, GFX_Format_DepthStencil);
		var cmd = g.transition_cmd;
		gfx_begin_cmd(cmd);
		gfx_cmd_flush_barriers(cmd, b);
		gfx_end_cmd(cmd);
		VkCommandBuffer cmds[] = {cmd};
		gfx_submit({.cmds = slice(cmds)});
		gfx_idle();
		#endif
		g.resolve_descriptor_idx = g.texture_count++;
		g.view_descriptor_idx = g.texture_count++;
		g.view_target_width = 300;
		g.view_target_height = 300;
		recreate_targets();
	}
	g.sampler = gfx_make_sampler({});
	gfx_bind_sampler(g.sampler, Binding_Samplers, 1);

	// Dummy
	ProfScope("making dummy") {
		TextureDesc dum = {.name = "dummy.png", .mipmaps = true};
		load_texture(&dum);
		make_texture_blocking_at({Texture_Dummy}, dum);
		TextureDesc cube = {
			.width = dum.width,
			.height = dum.width,
			.is_cube = true,
		};
		Loop(i, 6) cube.cube[i] = dum.data;
		make_texture_blocking_at({Texture_DummyCubeMap}, cube);
		g.cpu_state->cubemap = g.textures[Texture_DummyCubeMap].descriptor_idx;
		make_mesh_blocking_at({Mesh_Dummy}, {.name = "dummy.glb"});
	}
	
	g.meshes.count = Mesh_COUNT;
	g.textures.count = Texture_COUNT;
	// g.font_ids[Font_Dummy] = make_font_idle({"Roboto-Bold.ttf", 32});
	for(var& mesh : g.meshes) mesh = g.meshes[Mesh_Dummy];
	for(var& tex : g.textures) tex = g.textures[Texture_Dummy];

	ProfScope("Waiting for compiling shaders") {
		shaders_compile_join();
	}
	ProfScope("load shaders") {
		g.shd = gfx_make_shader(os_file_path_read_all(scratch, strf(scratch, "%s/%s.spv", st->shader_compiled_dir, S("uber"))));
		var make_pipeline = [](GFX_PipelineDesc desc) {
			var& g = *st;
			DefSet(desc.color, g.gfx.swapchain.format);
			DefSet(desc.depth, GFX_Format_DepthStencil);
			GFX_Pipeline pip = gfx_make_pipeline(desc);
			return array_push(g.pipelines, {.pip = pip, .desc = desc});
		};
		g.uber_pip = make_pipeline({.shader = g.shd, .vs_main = "vs_uber", .fs_main = "fs_uber"});
		g.z_pass_pip = make_pipeline({.shader = g.shd, .vs_main = "vs_uber", .only_vert = true, .only_depth = true});
		// g.ui_rect_pip = make_pipeline({.shader = g.shd, .vs_main = "vs_ui", .fs_main = "fs_ui"});
	}
	log_info("Renderer initialized");
}

DrawMesh make_drawcall_mesh(Mesh mesh, u32 inst_count = 1) {
	DrawMesh res;
	if(mesh.index_count) {
		res = {
			.count = mesh.index_count,
			.instance_count = inst_count,
			.base = mesh.base_index,
			.base_instance = 0,
			.vert_off = i32(mesh.base_vert),
		};
	} else {
		res = {
			.count = mesh.vert_count,
			.instance_count = inst_count,
			.base = mesh.base_vert,
			.base_instance = 0,
		};
	}
	return res;
}

void recreate_targets() {
	var& g = *st;
	if(g.color_target.img.h) {
		gfx_destroy_view(g.color_target.view);
		gfx_destroy_image(g.color_target.img);
		gfx_destroy_view(g.resolve_target.view);
		gfx_destroy_image(g.resolve_target.img);
		gfx_destroy_view(g.depth_target.view);
		gfx_destroy_image(g.depth_target.img);
		
		// view
		gfx_destroy_view(g.view_color_target.view);
		gfx_destroy_image(g.view_color_target.img);
		gfx_destroy_view(g.view_resolve_target.view);
		gfx_destroy_image(g.view_resolve_target.img);
		gfx_destroy_view(g.view_depth_target.view);
		gfx_destroy_image(g.view_depth_target.img);
	}
	g.target_width = os_win_width();
	g.target_height = os_win_height();
	var format = g.gfx.swapchain.format;
	g.color_target.img = gfx_make_image(GFX_ImageType_2D, g.target_width, g.target_height, 1, g.gfx.swapchain.format, DEFAULT_SAMPLE_COUNT);
	g.color_target.view = gfx_make_view(GFX_ViewType_2D, g.color_target.img, format);
	g.resolve_target.img = gfx_make_image(GFX_ImageType_2D, g.target_width, g.target_height, 1, g.gfx.swapchain.format, 1);
	g.resolve_target.view = gfx_make_view(GFX_ViewType_2D, g.resolve_target.img, format);
	g.depth_target.img = gfx_make_image(GFX_ImageType_2D, g.target_width, g.target_height, 1, GFX_Format_DepthStencil, DEFAULT_SAMPLE_COUNT);
	g.depth_target.view = gfx_make_view(GFX_ViewType_2D, g.depth_target.img, GFX_Format_DepthStencil);

	// view
	g.view_color_target.img = gfx_make_image(GFX_ImageType_2D, g.view_target_width, g.view_target_height, 1, g.gfx.swapchain.format, DEFAULT_SAMPLE_COUNT);
	g.view_color_target.view = gfx_make_view(GFX_ViewType_2D, g.view_color_target.img, format);
	g.view_resolve_target.img = gfx_make_image(GFX_ImageType_2D, g.view_target_width, g.view_target_height, 1, g.gfx.swapchain.format, 1);
	g.view_resolve_target.view = gfx_make_view(GFX_ViewType_2D, g.view_resolve_target.img, format);
	g.view_depth_target.img = gfx_make_image(GFX_ImageType_2D, g.view_target_width, g.view_target_height, 1, GFX_Format_DepthStencil, DEFAULT_SAMPLE_COUNT);
	g.view_depth_target.view = gfx_make_view(GFX_ViewType_2D, g.view_depth_target.img, GFX_Format_DepthStencil);
	
	gfx_bind_view(g.resolve_target.view, Binding_Textures, g.resolve_descriptor_idx);
	
	GFX_Barriers b = {};
	gfx_image_barrier(b, g.color_target.img, nil, GFX_Sync_ColorAttachment);
	gfx_image_barrier(b, g.depth_target.img, nil, GFX_Sync_DepthAttachment, 0,1,0,1, GFX_Format_DepthStencil);
	gfx_image_barrier(b, g.view_color_target.img, nil, GFX_Sync_ColorAttachment);
	gfx_image_barrier(b, g.view_depth_target.img, nil, GFX_Sync_DepthAttachment, 0,1,0,1, GFX_Format_DepthStencil);
	var cmd = g.transition_cmd;
	gfx_begin_cmd(cmd);
	gfx_cmd_flush_barriers(cmd, b);
	gfx_end_cmd(cmd);
	GFX_Cmd cmds[] = {cmd};
	gfx_submit({.cmds = slice(cmds)});
	gfx_idle();
}

void r_end() {
	ProfFunc;
	Scratch scratch;
	var& g = *st;
	
	ProfScope("rendering waiting") {
		gfx_wait_fence(g.in_flight_fences[g.cur_frame]);
		gfx_reset_fence(g.in_flight_fences[g.cur_frame]);
	}
	var cmd = r_cur_cmd();
	gfx_begin_cmd(cmd);
	gfx_cmd_bind_descriptor_set(cmd);
	r_stage_pump();

	///////////////////////////////////
	// Profiler
	{
		Assert(g.stack_depth == 0);
		if(!prof_st.paused) {
			u32& query_count = g.inflight_query_count[g.cur_frame];
			if(query_count) {
				u64 timestamps[R_MAX_TIME_STAMPS] = {};
				// GFX_PipelineStats stats[R_MAX_TIME_STAMPS] = {};
				gfx_query(g.stats_query_pools[g.cur_frame], {0, query_count}, g.stats.data, GFX_QueryType_Stats);
				array_clear(g.stats_names);
				Loop(i, query_count) array_push(g.stats_names, g.in_flight_events[g.cur_frame][i].name);
				g.stats.count = query_count;
				gfx_query(g.query_pools[g.cur_frame], {0, query_count*2}, timestamps, GFX_QueryType_Timestamp);
				var& track = prof_st.tracks[Prof_TrackGpu];
				Loop(i, query_count) {
					u64 start = timestamps[i*2 + 0];
					u64 end = timestamps[i*2 + 1];
					var cal = g.in_flight_cal[g.cur_frame];
					f64 ticks_to_tsc = f64(g.gfx.ns_per_tick) * cpu_frequency / Billion;
					u64 start_tsc = cal.tsc + (start - cal.gpu) * ticks_to_tsc;
					u64 end_tsc = cal.tsc + (end - cal.gpu) * ticks_to_tsc;
					var& event = g.in_flight_events[g.cur_frame][i];
					queue_push(track.events, {
						.depth = event.depth,
						.name = event.name,
						.start_tsc = start_tsc,
						.end_tsc = end_tsc,
					});
				}
				u32 cur_write = track.events_ranges[(prof_st.cur_frame - 1) % R_PROF_HISTORY_COUNT].max;
				track.events_ranges[prof_st.cur_frame % R_PROF_HISTORY_COUNT] = {cur_write, track.events.write};
				queue_release(track.events, rng1u_dim(track.events_ranges[(prof_st.cur_frame - R_PROF_HISTORY_COUNT) % R_PROF_HISTORY_COUNT]));
				array_clear(g.in_flight_events[g.cur_frame]);
			}
			gfx_cmd_reset_query(cmd, g.query_pools[g.cur_frame], {0, R_MAX_TIME_STAMPS});
			gfx_cmd_reset_query(cmd, g.stats_query_pools[g.cur_frame], {0, R_MAX_TIME_STAMPS});
			query_count = 0;
		}
		g.in_flight_cal[g.cur_frame] = gfx_callibrate();
	}

	///////////////////////////////////
	// Resize
	if(os_win_size() != g.old_size) {
		g.old_size = os_win_size();
		gfx_recreate_swapchain();
		log_info("Swapchain recreated x: %i y: %i", os_win_width(), os_win_height());
		recreate_targets();
	}

	ProfScope("swapchain flip waiting") g.cur_image = gfx_acquire_next_image(g.image_available_semaphores[g.cur_frame]);
	
	g.cpu_state->res.x = os_win_size().x;
	g.cpu_state->res.y = os_win_size().y;
	g.prev_pip = {};

	// update dummy
	{
		os_mutex_lock(g.pending_mutex);
		u64 done = gfx_semaphore_counter(g.stage_semaphore);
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

		// WaitingFont f;
		// while(queue_try_front(g.waiting_fonts, &f)) {
		// 	if(g.textures[f.font.texture.idx].is_ready) {
		// 		queue_pop(g.waiting_fonts);
		// 		g.fonts[f.id.idx] = f.font;
		// 	} else break;
		// }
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
		g.cpu_state->view_proj = g.view_proj;
		g.cpu_state->proj = g.proj;
		g.cpu_state->view = g.view;
		g.cpu_state->ambient_color = g.ambient_color;
		// u32 idx = 1;
		// LoopOff(i, 1, g.materials.count) {
		// 	var& mat = g.materials[i];
		// 	mat.idx = idx;
		// 	MaterialProps props = mat.props;
		// 	g.cpu_materials[idx++] = {
		// 		.ambient = props.ambient,
		// 		.diffuse = props.diffuse,
		// 		.specular = props.specular,
		// 		.shininess = props.shininess,
		// 		.tex = g.textures[mat.base_color.idx].descriptor_idx,
		// 	};
		// }
		g.cpu_state->cubemap = g.textures[g.cur_cubemap.idx].descriptor_idx;
		mem_copy_array(g.cpu_skin_matrices, g.skin_matrices.data, g.bones.count);
		u32 it = 0;
		Loop(i, MAX_LIGHTS) {
			var light = g.lights.pool.data[i];
			if(!light.active) continue;
			g.cpu_lights[it++] = {
				.color = light.color,
				.pos = light.pos,
				.intensity = light.intensity,
				.rad = light.rad,
			};
		}
		g.cpu_state->light_count = it;
		g.cpu_state->cam_pos = g.cam.pos;
		g.cpu_state->cam_right = m4x4_view_right(g.view);
		g.cpu_state->cam_up = m4x4_view_up(g.view);
		g.cpu_state->ambient = g.ambient;
		g.cpu_state->lit_on = g.lit_on;
	}
	
	gfx_cmd_viewport(cmd, rng2_size({}, v2(os_win_size())), true);
	gfx_cmd_scissor(cmd, rng2_size({}, v2(os_win_size())));

	// struct {
	// 	Array<Rng1u, 10> ranges;
	// 	Array<GFX_PipelineState, 10> states;
	// } pass_story = {};
	
	u32 obj_count = 0;
	u32 draw_count = 0;
	u32 inst_count = 0;
	GFX_Pass2 pass = {};
	GFX_Barriers b = {};
	g.cur_pip = ~0;
	g.prev_pip = ~0 - 1;
	
	Loop(i, g.draw_items.count) {
		var& item = g.draw_items[i];
		var& draw_obj = g.cpu_objs[obj_count++];
		draw_obj = {
			.model = m4x4_transform(item.pos, v3(item.scale), item.rot),
			.color = item.color,
			.flags = item.flags,
			.tex = g.textures[item.tex].descriptor_idx,
		};
		if(g.meshes[item.mesh].index_count > 0) {
			draw_obj.flags |= DrawFlag_Indexed;
		}
	}

	sort_radix64(slice(g.draw_entries));
	var frustum = frustum_from_viewproj(g.view_proj);
	Loop(i, g.draw_entries.count) {
		var& item = g.draw_items[g.draw_entries[i].idx];
		if(!frustum_intersects_sphere(frustum, item.pos, g.meshes[item.mesh].rad * item.scale)) {
			bitset_set(g.culled_draws, i);
		}
	}

	var plan_draws = [&](Allocator arena, Slice<SortEntry64> entries)->Slice<R_Run> {
		var runs = array_make<R_Run>(arena);
		for(u32 pip_begin = 0; pip_begin < entries.count;) {
			if(bitset_get(g.culled_draws, pip_begin)) { pip_begin++; continue; }
			var& a = g.draw_items[entries[pip_begin].idx];
			u32 pip_end = pip_begin + 1;
			while(pip_end < g.draw_entries.count) {
				var& b = g.draw_items[entries[pip_end].idx];
				if(a.pip != b.pip) break;
				pip_end++;
			}
			Rng1u pip_range = {pip_begin, pip_end};
			u32 draw_start = draw_count;
			for(u32 mesh_begin = pip_range.min; mesh_begin < pip_range.max;) {
				if(bitset_get(g.culled_draws, mesh_begin)) { mesh_begin++; continue; };
				u32 a_obj_idx = entries[mesh_begin].idx;
				var& a = g.draw_items[a_obj_idx];
				u32 mesh_end = mesh_begin + 1;
				while(mesh_end < pip_range.max) {
					var& b = g.draw_items[entries[mesh_end].idx];
					if(a.mesh != b.mesh) break;
					mesh_end++;
				}
				Rng1u mesh_range = {u32(mesh_begin), mesh_end};
				u32 mesh_count = rng1u_dim(mesh_range);
				u32 inst_start = inst_count;
				if(mesh_count > 1) {
					LoopRange(i, mesh_range) {
						if(bitset_get(g.culled_draws, i)) continue;
						g.cpu_insts[inst_count++] = entries[i].idx;
					}
				}
				g.cpu_draws[draw_count++] = {
					.mesh = make_drawcall_mesh(g.meshes[a.mesh], mesh_count > 1 ? inst_count - inst_start : 1),
					.obj_idx = mesh_count > 1 ? u32(inst_start) : u32(entries[mesh_begin].idx),
				};
				mesh_begin = mesh_end;
			}
			array_push(runs, {
				.range = {draw_start, draw_count},
				.pip = a.pip,
				.is_transparent = key_is_transparent(entries[pip_begin].key),
			});
			pip_begin = pip_end;
		}
		return slice(runs);
	};
	var replay_runs = [&](Slice<R_Run> runs, b32 skip_transparent) {
		for(var run : runs) {
			if(run.is_transparent && skip_transparent) continue;
			apply_pip_state(g_pip_states[run.pip]);
			gfx_cmd_push_constants(cmd, {run.range.min});
			gfx_cmd_draw_indirect(cmd, run.range, u64(g.cpu_draws), sizeof(DrawCall));
		}
	};
	var runs = plan_draws(scratch, slice(g.draw_entries));
	
	#if 1
	GfxProfScope(cmd, "z-pass") {
		pass = {
			.depth = {
				.view = g.depth_target.view,
				.width = g.target_width,
				.height = g.target_height,
				.load = GFX_LoadOp_Clear,
				.store = GFX_StoreOp_Store,
				.clear = 1,
			},
		};
		gfx_cmd_begin_pass_scope(cmd, pass) {
			bind_pipeline(g.z_pass_pip);
			// plan_draws(slice(g.draw_entries), true);
			replay_runs(runs, true);
		}
		gfx_image_barrier(b, g.resolve_target.img, &g.resolve_target.sync, GFX_Sync_ColorAttachment);
		gfx_cmd_flush_barriers(cmd, b);
	}
	#endif
		
	GfxProfScope(cmd, "world-pass") {
		pass = {
			.color = {
				.view = g.color_target.view,
				.resolve = g.resolve_target.view,
				.store = GFX_StoreOp_Store,
				.width = g.target_width,
				.height = g.target_height,
			},
			.depth = {
				.view = g.depth_target.view,
				.load = GFX_LoadOp_Load,
				// .load = GFX_LoadOp_Clear,
				// .clear = 1,
			},
		};
		gfx_cmd_begin_pass_scope(cmd, pass) {
			bind_pipeline(g.uber_pip);
			// plan_draws(slice(g.draw_entries), false);
			replay_runs(runs, false);

			// Debug drawing
			if(g.draw_lines.count) {
				mem_copy_array(g.cpu_vertices, g.draw_lines.data, g.draw_lines.count);
				apply_pip_state(g_pip_states[PipState_BlendLine]);
				u32 debug_obj_idx = obj_count++;
				u32 debug_draw_idx = draw_count++;
				g.cpu_objs[debug_obj_idx] = {.flags =	DrawFlag_CpuVert | DrawFlag_VertColor, .model = M4X4_IDENTITY, .color = WHITE};
				g.cpu_draws[debug_draw_idx] = {.obj_idx = debug_obj_idx};
				gfx_cmd_push_constants(cmd, {debug_draw_idx});
				gfx_cmd_draw(cmd, 0, g.draw_lines.count);
				array_clear(g.draw_lines);
			}
			// UI drawing
			if(g.draw_rects.count) {
				gfx_cmd_viewport(cmd, rng2_size({}, v2(os_win_size())));
				apply_pip_state(g_pip_states[PipState_BlendStrip]);
				u32 inst_start = inst_count;
				u32 obj_start = obj_count;
				u32 draw_start = draw_count;
				Loop(i, g.draw_rects.count) {
					var rect = g.draw_rects[i];
					if(g.draw_rects.count > 1) {
						g.cpu_insts[inst_count++] = obj_count;
					}
					var& obj = g.cpu_objs[obj_count++];
					obj = {.flags =	DrawFlag_UI, .color = rect.color, .min = rect.min, .max = rect.max, .tex = rect.texture};
					if(rect.texture) {
						obj.flags |= DrawFlag_Texture;
					}
				}
				g.cpu_draws[draw_count++] = {.obj_idx = g.draw_rects.count > 1 ? inst_start : obj_start, .mesh.instance_count = g.draw_rects.count > 1 ? inst_count - inst_start : 1};
				gfx_cmd_push_constants(cmd, {draw_start});
				gfx_cmd_draw(cmd, 0, 4, g.draw_rects.count);
				array_clear(g.draw_rects);
			}
// 			if (g.draw_rects.count) {
//     gfx_cmd_viewport(cmd, rng2_size({}, v2(os_win_size())));
//     apply_pip_state(g_pip_states[PipState_BlendStrip]);

//     u32 inst_start = inst_count;
//     u32 obj_start = obj_count;
//     u32 draw_start = draw_count;

//     Loop(i, g.draw_rects.count) {
//         var rect = g.draw_rects[i];

//         g.cpu_insts[inst_count++] = obj_count;

//         g.cpu_objs[obj_count++] = {
//             .flags = DrawFlag_UI,
//             .color = rect.color,
//             .min = rect.min,
//             .max = rect.max
//         };
//     }

//     g.cpu_draws[draw_count++] = {
//         .obj_idx = inst_start
//     };

//     gfx_cmd_push_constants(cmd, {draw_start});
//     gfx_cmd_draw(cmd, 0, 4, g.draw_rects.count);

//     array_clear(g.draw_rects);
// }
			#if 0
			// UI drawing
			if(g.draw_rects.count) {
				Loop(i, g.draw_rects.count) {
					var rect = g.draw_rects[i];
					g.cpu_ui_rects[i] = {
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
					ArrayCopy(g.cpu_ui_rects[i].colors, rect.colors);
				}
				bind_pipeline(g.ui_rect_pip);
				apply_pip_state({
					.primitive_type = GFX_PrimitiveType_TriangleStrip,
					.blend_enable = true,
					.blend_equation = {
						.src_factor_rgb = GFX_BlendFactor_SrcAlpha,
						.dst_factor_rgb = GFX_BlendFactor_OneMinusSrcAlpha,
						.src_factor_alpha = GFX_BlendFactor_SrcAlpha,
						.dst_factor_alpha = GFX_BlendFactor_OneMinusSrcAlpha,
					}
				});
				gfx_cmd_draw(0, 4, g.draw_rects.count);
				array_clear(g.draw_rects);
			}
			#endif
		}
		gfx_image_barrier(b, g.resolve_target.img, &g.resolve_target.sync, GFX_Sync_ShaderRead);
		gfx_image_barrier(b, {g.gfx.swapchain.images[g.cur_image]}, &g.swapchain_sync, GFX_Sync_ColorAttachment);
		gfx_cmd_flush_barriers(cmd, b);
	}
	
	pass = {
		.color = {
			.view = g.view_color_target.view,
			.resolve = g.view_resolve_target.view,
			.store = GFX_StoreOp_Store,
			.width = g.view_target_width,
			.height = g.view_target_height,
		},
		.depth = {
			.view = g.view_depth_target.view,
			.load = GFX_LoadOp_Clear,
			.clear = 1,
		},
	};
	// gfx_cmd_image_barrier_now(cmd, g.view_resolve_target.img, &g.view_resolve_target.sync, GFX_Sync_ColorAttachment);
	// gfx_cmd_begin_pass_scope(cmd, pass) {
	// 	// plan_draws(slice(g.draw_entries), false);
	// 	replay_runs(runs, false);
	// }
	// gfx_cmd_image_barrier_now(cmd, g.view_resolve_target.img, &g.view_resolve_target.sync, GFX_Sync_ShaderRead);
	
	GfxProfScope(cmd, "swapchain") {
		pass = {
			.color = {
				.view = g.gfx.swapchain.views[g.cur_image],
				.store = GFX_StoreOp_Store,
				.width = os_win_width(),
				.height = os_win_height(),
			},
		};
		gfx_cmd_begin_pass_scope(cmd, pass) {
			gfx_cmd_viewport(cmd, rng2_size(V2(), v2(os_win_size())));
			bind_pipeline(g.uber_pip);
			apply_pip_state({.sample_count = 1});

			u32 swapchain_draw_idx = draw_count++;
			u32 swapchain_obj_idx = obj_count++;
			g.cpu_objs[swapchain_obj_idx] = {
				.flags = DrawFlag_Screen | DrawFlag_Texture,
				.color = WHITE,
				.tex = g.resolve_descriptor_idx,
			};
			g.cpu_draws[swapchain_draw_idx] = {
				.obj_idx = swapchain_obj_idx,
			};
			gfx_cmd_push_constants(cmd, {swapchain_draw_idx});
			gfx_cmd_draw(cmd, 0, 3);
			im::Render();
			ImGui_ImplVulkan_RenderDrawData(im::GetDrawData(), r_cur_cmd());
			im::UpdatePlatformWindows();
			im::RenderPlatformWindowsDefault();
		}
		gfx_image_barrier(b, {g.gfx.swapchain.images[g.cur_image]}, &g.swapchain_sync, GFX_Sync_Present);
		gfx_cmd_flush_barriers(cmd, b);
	}
	ArrayZero(g.culled_draws);
	
	array_clear(g.draw_entries);
	array_clear(g.draw_items);
	g.resolve_target.sync = GFX_Sync_None;
	g.swapchain_sync = GFX_Sync_None;
	
	gfx_end_cmd(cmd);

	///////////////////////////////////
	// Render
	GFX_SemaphoreSubmit wait[] = {{g.image_available_semaphores[g.cur_frame]}};
	GFX_Cmd cmds[] = {r_cur_cmd()};
	GFX_SemaphoreSubmit signal[] = {{g.render_complete_semaphores[g.cur_image]}};
	gfx_submit({.wait = slice(wait), .cmds = slice(cmds), .signal = slice(signal)}, g.in_flight_fences[g.cur_frame]);
	gfx_present(signal->semaphore, g.cur_image);
	g.cur_frame = (g.cur_frame + 1) % FRAMES_IN_FLIGHT;
}

void draw_mesh(DrawParams p) {
	var& g = *st;
	f32 depth = v3_dot(p.pos - g.cam.pos, g.cam.dir);
	u32 i = array_push(g.draw_items, {
		.pos = p.pos,
		.rot = p.rot,
		.scale = p.scale,
		.color = p.color,
		.tex = p.tex,
		.flags = p.flags,
		.material = p.material,
		.pip = p.pip,
		.mesh = p.mesh,
	});
	u64 key = p.transparent ? key_transparent(p.layer, depth) : key_opaque(p.layer, p.pip, p.mesh, depth);
	array_push(g.draw_entries, {key, i});
}

// void draw_mesh(DrawObj call) {
// 	DefSet(call.scale, 1);
// 	DefSet(call.type, Shader_Texture);
// 	DefSet(call.pip, PipState_Def);
// 	V4 zero = {};
// 	if(mem_match_struct(&zero, &call.rot)) call.rot = QUAT_IDENTITY;
// 	array_push(st->draws[call.pip], call);
// }

void r_draw_mesh(Mesh mesh) {
	var cmd = r_cur_cmd();
	if(mesh.index_count) {
		gfx_cmd_draw(cmd, 0, mesh.index_count);
	} else {
		gfx_cmd_draw(cmd, 0, mesh.vert_count);
	}
}

// void draw_thing(ThingId id) {
// 	var& g = *st;
// 	var& e = get_thing(id);
// 	DrawObj cmd = {
// 		.pos = e.pos,
// 		.scale = e.scale,
// 		.rot = e.rot,
// 		.color = e.color,
// 		.mesh = e.mesh,
// 	};
// 	array_push(g.draws[batch_idx], cmd);
// }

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

void draw_rect(Rng2 rect, u32 texture, u32 color) {
	var& g = *st;
	array_push(g.draw_rects, {
		.min = rect.min,
		.max = rect.max,
		.color = color,
		.texture = texture,
	});

	#if 0
	UI_Rect vert = {
		.dst_p0 = rect.min,
		.dst_p1 = rect.max,
		.corner_radius = corner_radius,
		.border_thickness = border_thickness,
		.edge_softness = edge_softness,
	};
	for(var& x : vert.colors) x = color;
	array_push(g.draw_rects, vert);
	#endif
}

// void draw_texture(Rng2 dst, Rng2 src, TextureId tex, u32 color, f32 corner_radius, f32 border_thickness, f32 edge_softness) {
// 	var& g = *st;
// 	var t = g.textures[tex.idx];
// 	V2 tex_size = {f32(t.width), f32(t.height)};
// 	UI_Rect vert = {
// 		.dst_p0 = dst.min,
// 		.dst_p1 = dst.max,
// 		.src_p0 = src.min,
// 		.src_p1 = src.max,
// 		.corner_radius = corner_radius,
// 		.border_thickness = border_thickness,
// 		.edge_softness = edge_softness,
// 		.tex_size = tex_size,
// 		.texture = g.textures[tex.idx].descriptor_idx,
// 	};
// 	for(var& x : vert.colors) x = WHITE;
// 	array_push(g.draw_rects, vert);
// }

// void draw_text(FontId font, V2 pos, String str, u32 color, u32 font_height) {
// 	var& g = *st;
// 	// var fo = g.fonts[font.idx];
// 	var t = g.textures[fo.texture.idx];
// 	V2 tex_size = {f32(t.width), f32(t.height)};
// 	V2 cursor = pos;
// 	f32 scale = (f32)font_height / fo.font_height;
// 	Loop(i, str.size) {
// 		u8 c = str.str[i];
// 		var glyph = fo.glyphs[c - 32];
// 		f32 y0 = cursor.y + glyph.yoff * scale;
// 		f32 x0 = cursor.x + glyph.xoff * scale;
// 		f32 x1 = x0 + rng2u_width(glyph.rect) * scale;
// 		f32 y1 = y0 + rng2u_height(glyph.rect) * scale;
// 		cursor.x += glyph.xadvance * scale;
// 		UI_Rect rect = {
// 			.dst_p0 = {x0,y0},
// 			.dst_p1 = {x1,y1},
// 			.src_p0 = v2(glyph.rect.min),
// 			.src_p1 = v2(glyph.rect.max),
// 			.tex_size = tex_size,
// 			.texture = g.textures[fo.texture.idx].descriptor_idx,
// 			.flags = GpuUI_RectFlag_IsFont,
// 		};
// 		for(var& x : rect.colors) x = color;
// 		array_push(g.draw_rects, rect);
// 	}
// }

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
	var& io = im::GetIO();
	io.DeltaTime = time_dt;
	io.DisplaySize = v2(os_win_size());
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
			io.AddKeyEvent(ImGuiMod_Shift, event.modifier & OS_Modifier_Shift);
			io.AddKeyEvent(ImGuiMod_Alt, event.modifier & OS_Modifier_Alt);
			io.AddKeyEvent(ImGuiMod_Ctrl, event.modifier & OS_Modifier_Ctrl);
		}break;
	}
	im::NewFrame();
}

void imgui_init() {
	ProfFunc;
	im::CreateContext();
	var& io = im::GetIO();
	io.ConfigFlags = ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_DockingEnable;
	io.KeyRepeatDelay = os_key_repeat_delay();
	io.KeyRepeatRate = os_key_repeat_interval();
	var& style = im::GetStyle();
	style.FontScaleDpi = 1.3;
	var& platform_io = im::GetPlatformIO();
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
	vk_check(st->gfx.CreateDescriptorPool(vkdevice, &pool_info, nil, &descriptor_pool));
	VkFormat format = VK_FORMAT_B8G8R8A8_UNORM;
	ImGui_ImplVulkan_InitInfo init_info = {
		.Instance = st->gfx.instance,
		.PhysicalDevice = st->gfx.device.physical_device,
		.Device = st->gfx.device.logical_device,
		.QueueFamily = st->gfx.device.graphics_queue_family_idx,
		.Queue = st->gfx.device.graphics_queue,
		.DescriptorPool = descriptor_pool,
		.MinImageCount = FRAMES_IN_FLIGHT,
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
	}, nil);
	ImGui_ImplVulkan_Init(&init_info);
}

void imgui_image(TextureId id, V2 pos) {
	var& g = *st;
	var& texture = g.textures[id.idx];
	if(texture.imgui_id == 0) {
		texture.imgui_id = (ImTextureID)ImGui_ImplVulkan_AddTexture(g.textures[id.idx].view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
	}
	im::Image(texture.imgui_id, pos);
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
b32 imgui_color_edit(String label, u32* col, ImGuiColorEditFlags flags) {
	V4 rgba = rgba_from_u32(*col);
	b32 res = im::ColorEdit4((const char*)label.str, rgba.v, flags);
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

Vertex g_triangle_vertices[] = {
	// {.pos = V3( 0.0f,   0.5f, 0), .uv = V2(0.5f, 0), .color = u32_from_rgba(V4(1,0,0,1))},
	// {.pos = V3(-0.5f,  -0.5f, 0), .uv = V2(0.0f, 1), .color = u32_from_rgba(V4(0,1,0,1))},
	// {.pos = V3( 0.5f,  -0.5f, 0), .uv = V2(1.0f, 1), .color = u32_from_rgba(V4(0,0,1,1))},
	{.pos = { 0.0f,   0.5f, 0}, .color = u32_from_rgba({1,0,0,1})},
	{.pos = {-0.5f,  -0.5f, 0}, .color = u32_from_rgba({0,1,0,1})},
	{.pos = { 0.5f,  -0.5f, 0}, .color = u32_from_rgba({0,0,1,1})},
};

Vertex g_axis_vertices[] = {
	{.pos = {},      .color = u32_from_rgba({1,0,0,1})},
	{.pos = {1,0,0}, .color = u32_from_rgba({1,0,0,1})},
	{.pos = {},      .color = u32_from_rgba({0,1,0,1})},
	{.pos = {0,1,0}, .color = u32_from_rgba({0,1,0,1})},
	{.pos = {},      .color = u32_from_rgba({0,0,1,1})},
	{.pos = {0,0,1}, .color = u32_from_rgba({0,0,1,1})},
};

const u32 TEST_SAMPLES = 100;
unit_local_var i32 test_alignments[] = { 8, 16, 32, 64 };

void test_arena_alloc() {
	Arena arena = arena_make();
	Array<u8*, TEST_SAMPLES> arr = {};
	Array<u32, TEST_SAMPLES> sizes = {};
	Array<u32, TEST_SAMPLES> values = {};
	Loop(i, TEST_SAMPLES) {
		u32 size = rand_u32_range(8, 1*KB);
		u64 align = rand_choice(slice(test_alignments));
		arr[i] = push_buffer(arena, size, align);
		sizes[i] = size;
		values[i] = rand_u32_range(0, 255);
		mem_set(arr[i], values[i], size);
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

void test_pow2_alloc() {
	Scratch scratch;
	Pow2Alloc alloc = pow2_alloc_make();
	defer{pow2_alloc_destroy(alloc);};
	struct AllocCtx {
		u8* data;
		u64 size;
	};
	Array<AllocCtx, TEST_SAMPLES> arr = {};

	Loop(i, TEST_SAMPLES) {
		u64 size = rand_u32_range(8, 1*KB);
		u64 align = rand_choice(slice(test_alignments));
		array_push(arr, {mem_alloc(alloc, size, align), size});
		mem_zero(arr[i].data, size);
	}
	Array<u32, TEST_SAMPLES> indices = {};
	Loop(i, TEST_SAMPLES) array_push(indices, (u32)i);
	rand_shuffle(slice(indices));
	Loop(i, TEST_SAMPLES) {
		mem_free(alloc, arr[indices[i]].data, arr[indices[i]].size);
	}

	array_clear(arr);
	Loop(i, TEST_SAMPLES) {
		u64 size = rand_u32_range(8, 1*KB);
		u64 align = rand_choice(slice(test_alignments));
		array_push(arr, {mem_alloc(alloc, size, align), size});
		mem_zero(arr[i].data, size);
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
	var nodes = push_slice(scratch, TlsfOOBNode, 1*KB);
	var alloc = tlsf_oob_make(1*MB, nodes);
	Array<TlsfOOBHandle, TEST_SAMPLES> arr = {};

	Loop(i, TEST_SAMPLES) {
		u64 size = rand_u32_range(8, 1*KB);
		u64 align = rand_choice(slice(test_alignments));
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
		u64 size = rand_u32_range(8, 1*KB);
		u64 align = rand_choice(slice(test_alignments));
		array_push(arr, tlsf_oob_alloc(alloc, size, align));
	}
	array_clear(indices);
	Loop(i, TEST_SAMPLES) array_push(indices, (u32)i);
	rand_shuffle(slice(indices));
	Loop(i, TEST_SAMPLES) {
		tlsf_oob_free(alloc, arr[indices[i]].node);
	}
}

void test_tlsf_alloc() {
	Scratch scratch;
	var alloc = tlsf_make();
	defer{tlsf_destroy(alloc);};
	struct AllocCtx {
		u8* data;
		u64 size;
	};
	Array<AllocCtx, TEST_SAMPLES> arr = {};

	Loop(i, TEST_SAMPLES) {
		u64 size = rand_u32_range(8, 1*KB);
		u64 align = rand_choice(slice(test_alignments));
		array_push(arr, {mem_alloc(alloc, size, align), size});
		mem_zero(arr[i].data, size);
	}
	Array<u32, TEST_SAMPLES> indices = {};
	Loop(i, TEST_SAMPLES) array_push(indices, (u32)i);
	rand_shuffle(slice(indices));
	Loop(i, TEST_SAMPLES) {
		mem_free(alloc, arr[indices[i]].data, arr[indices[i]].size);
	}

	array_clear(arr);
	Loop(i, TEST_SAMPLES) {
		u64 size = rand_u32_range(8, 1*KB);
		u64 align = rand_choice(slice(test_alignments));
		array_push(arr, {mem_alloc(alloc, size, align), size});
		mem_zero(arr[i].data, size);
	}
	array_clear(indices);
	Loop(i, TEST_SAMPLES) array_push(indices, (u32)i);
	rand_shuffle(slice(indices));
	Loop(i, TEST_SAMPLES) {
		mem_free(alloc, arr[indices[i]].data, arr[indices[i]].size);
	}
}

// void test_object_pool() {
// 	Scratch scratch;
// 	struct A {
// 		u32 a;
// 		u32 b;
// 	};
// 	var pool = pool_make<A, OpaqueId>(scratch);
// 	Array<A, TEST_SAMPLES> values = {};
// 	Array<OpaqueId, TEST_SAMPLES> handlers = {};

// 	Loop(i, TEST_SAMPLES) {
// 		values[i].a = rand_u32_rng(0, TEST_SAMPLES);
// 		values[i].b = rand_u32_rng(0, TEST_SAMPLES);
// 	};
// 	Loop(i, TEST_SAMPLES) {
// 		handlers[i] = pool_push(pool, values[i]);
// 	}
// 	Loop(i, TEST_SAMPLES) {
// 		AssertAlways(mem_match_struct(&values[i], &pool_get(pool, handlers[i])));
// 	}
// 	Array<u32, TEST_SAMPLES> indices = {};
// 	Loop(i, TEST_SAMPLES) array_push(indices, (u32)i);
// 	rand_shuffle(slice(indices));
// 	Loop(i, TEST_SAMPLES) {
// 		pool_remove(pool, handlers[i]);
// 	}

// 	array_clear(indices);
// 	Loop(i, TEST_SAMPLES) {
// 		values[i].a = rand_u32_rng(0, TEST_SAMPLES);
// 		values[i].b = rand_u32_rng(0, TEST_SAMPLES);
// 	};
// 	Loop(i, TEST_SAMPLES) {
// 		handlers[i] = pool_push(pool, values[i]);
// 	}
// 	Loop(i, TEST_SAMPLES) {
// 		AssertAlways(mem_match_struct(&values[i], &pool_get(pool, handlers[i])));
// 	}
// 	Loop(i, TEST_SAMPLES) array_push(indices, (u32)i);
// 	rand_shuffle(slice(indices));
// 	Loop(i, TEST_SAMPLES) {
// 		pool_remove(pool, handlers[i]);
// 	}
// }

// void test_id_pool() {
// 	Scratch scratch;
// 	{
// 		DIdPool id_pool = id_pool_make(scratch);
// 		Array<u32, TEST_SAMPLES> arr = {};
// 		Loop(i, TEST_SAMPLES) {
// 			u32 id = id_pool_push(id_pool);
// 			array_push(arr, id);
// 		}
// 		rand_shuffle(slice(arr));
// 		Loop(i, arr.count) {
// 			id_pool_remove(id_pool, arr[i]);
// 		}
// 		Array<u32, TEST_SAMPLES> new_arr = {};
// 		Loop(i, arr.count) {
// 			u32 id = id_pool_push(id_pool);
// 			array_push(new_arr, id);
// 		}
// 		Loop(i, arr.count) {
// 			b32 exists = false;
// 			Loop(j, arr.count) {
// 				if(arr[i] == new_arr[j]) {
// 					AssertAlways(exists == false);
// 					exists = true;
// 				}
// 			}
// 			AssertAlways(exists);
// 		}
// 		Loop(i, arr.count) {
// 			id_pool_remove(id_pool, new_arr[i]);
// 		}
// 	}

// 	{
// 		IdPool<TEST_SAMPLES> static_id_pool = {};
// 		id_pool_init(static_id_pool);
// 		Array<u32, TEST_SAMPLES> arr = {};
// 		Loop(i, TEST_SAMPLES) {
// 			u32 id = id_pool_push(static_id_pool);
// 			array_push(arr, id);
// 		}
// 		rand_shuffle(slice(arr));
// 		Loop(i, arr.count) {
// 			id_pool_remove(static_id_pool, arr[i]);
// 		}
// 		Array<u32, TEST_SAMPLES> new_arr = {};
// 		Loop(i, arr.count) {
// 			u32 id = id_pool_push(static_id_pool);
// 			array_push(new_arr, id);
// 		}
// 		Loop(i, arr.count) {
// 			b32 exists = false;
// 			Loop(j, arr.count) {
// 				if(arr[i] == new_arr[j]) {
// 					AssertAlways(exists == false);
// 					exists = true;
// 				}
// 			}
// 			AssertAlways(exists);
// 		}
// 		Loop(i, arr.count) {
// 			id_pool_remove(static_id_pool, new_arr[i]);
// 		}
// 	}
// }

void test_profiler_bar() {
	ProfFunc;
	{
		ProfScope2("block in bar");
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
	// {
	// 	log_info("insert");
	// 	i32 arr[] = {0, -4, -3, 7, 3};
	// 	sort_insert(slice(arr), [](var a, var b) { return a < b; });
	// 	Loop(i, ArrayCount(arr)) {
	// 		print("%i ", arr[i]);
	// 	}
	// 	print("\n");
	// }
	// {
	// 	log_info("quick");
	// 	i32 arr[] = {0, -4, -3, 7, 3};
	// 	sort_quick(slice(arr), [](var a, var b) { return a < b;});
	// 	Loop(i, ArrayCount(arr)) {
	// 		print("%i ", arr[i]);
	// 	}
	// 	print("\n");
	// }
	{
		Scratch scratch;
		log_info("merge");
		i32 arr[] = {0, -4, -3, 7, 3};
		sort_merge(scratch, slice(arr), [](var a, var b) { return a < b;});
		Loop(i, ArrayCount(arr)) {
			print("%i ", arr[i]);
		}
		print("\n");
	}
	{
		Scratch scratch;
		log_info("radix");
		i32 arr[] = {0, -4, -3, 7, 3};
		var entries = push_slice(scratch, SortEntry32, ArrayCount(arr));
		Loop(i, ArrayCount(arr)) entries[i] = {sort_u32_from_i32(arr[i]), u32(i)};
		sort_radix32(entries);
		Loop(i, ArrayCount(arr)) {
			print("%i ", arr[entries[i].idx]);
		}
		print("\n");
	}

	u32 counts[] = {32, 64, 128, 512, 1*KB, 10*KB, 100*KB, 1*MB};
	Slice<u32> arrs[ArrayCount(counts)];
	Loop(i, ArrayCount(counts)) {
		arrs[i] = push_slice(scratch, u32, counts[i]);
		Loop(j, counts[i]) {
			arrs[i][j] = rand_i32();
		}
	}
	// print("\n/////////////////\n");
	// log_info("\nQuick test:");
	// Loop(i, 2) {
	// 	Loop(i, ArrayCount(counts)) {
	// 		log_info("Count %i", counts[i]);
	// 		rand_shuffle(arrs[i]);
	// 		{
	// 			u64 s = cpu_now();
	// 			sort_quick(arrs[i], [](var a, var b) {return a < b;});
	// 			log_info("%fms", ms_from_tsc(cpu_now()-s));
	// 		}
	// 	}
	// }
	log_info("\nmerge test:");
	Loop(i, 2) {
		Loop(i, ArrayCount(counts)) {
			Scratch scratch;
			log_info("Count %i", counts[i]);
			rand_shuffle(arrs[i]);
			{
				u64 s = cpu_now();
				sort_merge(scratch, arrs[i], [](var a, var b) {return a < b;});
				log_info("%fms", ms_from_tsc(cpu_now()-s));
			}
		}
	}
	log_info("\nradix test:");
	Loop(i, 2) {
		Loop(i, ArrayCount(counts)) {
			Scratch scratch;
			log_info("Count %i", counts[i]);
			rand_shuffle(arrs[i]);
			var entries = push_slice(scratch, SortEntry32, counts[i]);
			Loop(j, counts[i]) entries[j] = {arrs[i][j], u32(j)};
			{
				u64 s = cpu_now();
				Scratch scratch;
				sort_radix32(entries);
				log_info("%fms", ms_from_tsc(cpu_now()-s));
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
		log_info("%s", name);
		b32 visible = 0; AssertOk(js_bool(root, "visible", &visible));
		log_info("%u", visible);
		Slice<JsVal> pos = {}; AssertOk(js_array(root, "pos", &pos));
		Loop(i, pos.count) {
			log_info("%f", pos[i].number);
		}
		{
			JsObj material = {}; AssertOk(js_obj(root, "material", &material));
			Slice<JsVal> color = {}; AssertOk(js_array(material, "color", &color));
			Loop(i, color.count) {
				log_info("%f", color[i].number);
			}
			f64 roughness = 0; AssertOk(js_f64(material, "roughness", &roughness));
			log_info("%f", roughness);
		}
	}
}

CoStatus test_co1(Co* co) {
	co_begin(co);
	log_info("child");
	co_end();
}

CoStatus test_co(Co* co) {
	u32* ctx;
	co_begin_l(co, ctx);

	log_info("start");
	co_yield();

	log_info("waited 0, %i", (*ctx)++);
	co_await(test_co1(co));
	
	co_yield();
	log_info("waited 1, %i", (*ctx)++);
	
	co_yield();
	log_info("waited 2, %i", (*ctx)++);

	co_end();
}

void test() {
	ProfFunc;
	// test_sort();
	// os_exit(0);
	test_pow2_alloc();
	test_arena_alloc();
	test_tlsf_oob_alloc();
	test_tlsf_alloc();
	// test_object_pool();
	// test_handle_darray();
	// test_id_pool();
}

void dev_init() {
	var& g = *st;
	imgui_init();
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
	array_push(g.windows, {
		.name = str_copy(g.arena, "memory"),
		.chord = ImGuiMod_Ctrl | ImGuiKey_3,
		.chord_name = str_copy(g.arena, "Ctrl+3"),
		.op = WindowOp_Memory,
	});
	array_push(g.windows, {
		.name = str_copy(g.arena, "Gpu"),
		.chord = ImGuiMod_Ctrl | ImGuiKey_4,
		.chord_name = str_copy(g.arena, "Ctrl+4"),
		.op = WindowOp_Gpu,
	});
}

f32 light_rad_min = 300;
f32 light_rad_max = 600;

void dev_update() {
	ProfFunc;
	Scratch scratch;
	var& g = *st;

	var& io = im::GetIO();
	if(io.WantCaptureKeyboard) {
		g.game_input = false;
		if(os_key_down(Key_Ctrl) && os_key_pressed(Key_L)) im::SetWindowFocus(nil);
	} else g.game_input = true;
	if(os_key_pressed(Key_F1)) g.show_main_bar = !g.show_main_bar;
	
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
				if(g.windows[i].chord && im::Shortcut(g.windows[i].chord, ImGuiInputFlags_RouteGlobal)) {
					window_toggle(g.windows[i]);
				}
			}
			if(im::Shortcut(ImGuiMod_Ctrl | ImGuiKey_P, ImGuiInputFlags_RouteGlobal)) {
				g.open_palette = true;
			}
			if(im::Shortcut(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_I, ImGuiInputFlags_RouteGlobal)) {
				Loop(i, g.windows.count) {
					g.windows[i].open = true;
				}
			}
			if(im::Shortcut(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_O, ImGuiInputFlags_RouteGlobal)) {
				Loop(i, g.windows.count) {
					g.windows[i].open = false;
				}
			}
		}

		///////////////////////////////////
		// Main menu bar
		if(g.show_main_bar) {
			ImBeginMainMenuBar() {
				Loop(i, g.windows.count) {
					var& w = g.windows[i];
					// if(im::MenuItem(str_to_c(w.name))) window_toggle(w);
					if(im::MenuItem(w.name)) window_toggle(w);
					if(im::IsItemHovered()) im::SetItemTooltip("%s", im::GetKeyChordName(w.chord));
				}
				if(im::MenuItem("Show all")) {
					for(var& w : g.windows) w.open = true;
				}
				if(im::MenuItem("Hide all", "Ctrl+Shift+H")) {
					for(var& w : g.windows) w.open = false;
				}
				if(im::MenuItem("Dear Demo")) {
					g.show_dear_demo = !g.show_dear_demo;
				}
				im::Text("game input %s", g.game_input ? "on" : "off");
			}
		}

		///////////////////////////////////
		// Palette
		{
			if(g.open_palette) {
				im::OpenPopup("##palette");
				g.open_palette = false;
			}
			ImGuiViewport* vp = im::GetMainViewport();
			im::SetNextWindowPos({vp->GetCenter().x, vp->Pos.y + vp->Size.y * 0.15f}, 0, {0.5f, 0.0f});
			im::SetNextWindowSize({460, 0});
			ImBeginPopup("##palette", ImGuiWindowFlags_NoMove) {
				local_persist char query[64];
				if(im::IsWindowAppearing()) {
					query[0] = 0;
					im::SetKeyboardFocusHere();
				}
				im::InputTextWithHint("##q", "Type a window name...", query, sizeof(query));
				var entries = alloca_slice(SortEntry32, g.windows.count);
				Loop(i, g.windows.count) entries[i] = {~fuzzy_score(query, g.windows[i].name), u32(i)};
				sort_radix32(entries);
				i32 chosen = -1;
				Loop(i, g.windows.count) {
					var& w = g.windows[entries[i].idx];
					if(im::Button(w.name)) chosen = entries[i].idx;
					if(w.open) {
						im::SameLine();
						im::TextDisabled("(open)");
					}
					if(w.chord) {
						const char* chord_name = im::GetKeyChordName(w.chord);
						im::SameLine(im::GetContentRegionAvail().x - im::CalcTextSize(chord_name).x + im::GetCursorPosX());
						im::TextDisabled("%s", chord_name);
					}
				}
				if(im::IsKeyPressed(ImGuiKey_Enter)) chosen = entries[0].idx;
				if(im::IsKeyPressed(ImGuiKey_Escape)) im::CloseCurrentPopup();
				if(chosen >= 0) {
					g.windows[chosen].open = true;
					g.windows[chosen].focus_next = true;
					im::CloseCurrentPopup();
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
					im::SetNextWindowFocus();
					w.focus_next = false;
				}
				ImGuiWindowFlags flags = 0;
				if(w.fullscreen) {
					var vp = im::GetMainViewport();
					im::SetNextWindowPos(vp->Pos);
					im::SetNextWindowSize(vp->Size);
					flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings;
				}
				if(w.toggle_fullscreen) {
					w.toggle_fullscreen = false;
					if(w.fullscreen) {
						w.fullscreen = false;
						im::SetNextWindowPos(w.pos);
						im::SetNextWindowSize(w.size);
						flags = 0;
					} else {
						w.fullscreen = true;
					}
				}
				im::SetNextWindowBgAlpha(0.8f);
				ImBegin(w.name, (bool*)&w.open, flags) {
					if(!w.fullscreen) {
						w.pos = im::GetWindowPos();
						w.size = im::GetWindowSize();
					}
					if(im::IsWindowFocused() && im::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_0)) w.open = false;
					if(im::IsWindowFocused() && im::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_9)) w.toggle_fullscreen = true;
					switch(w.op) {
						case WindowOp_Game: {
							// if(im::Button("save state")) {
							// 	save_game_state();
							// }
							// if(im::Button("load state")) {
							// 	load_game_state();
							// }
							im::DragFloat3("cam pos", g.cam.pos.v);
							im::Text("cam rot x:%f y:%f z:%f yaw: %f pitch: %f", g.cam.dir.x, g.cam.dir.y, g.cam.dir.z, g.cam.yaw, g.cam.pitch);
							im::DragFloat("cam vel fric", &g.cam.vel_friction, 0.1, 0, 100);

							imgui_image({Texture_Dummy}, v2(100));
							
							var& l = pool_get(g.lights, g.light);
							imgui_color_edit("light col", &l.color);
							local_persist V4 c;
							im::ColorEdit3("local col", c.v);

							im::DragFloat3("light pos", l.pos.v, 0.1);
							im::DragFloat("light range", &l.rad);
							im::Text("lights count %u", g.lights_count);
							im::DragInt("add lights count", &g.add_lights_count);
							im::DragFloat("min rad light", &light_rad_min);
							im::DragFloat("max rad light", &light_rad_max);
							if(im::Button("make lights")) {
								make_lights(g.add_lights_count, V2{light_rad_min, light_rad_max});
							}
							if(im::Button("clear lights")) {
								pool_clear(g.lights);
								g.lights_count = 0;
								mem_zero_array(g.lights.pool.data, MAX_LIGHTS-1);
							}
							im::DragFloat("ambient", &g.ambient, 0.01, 0, 1);
							im::Checkbox("light is off", (bool*)&g.lit_on);
						}break;
						case WindowOp_Profiler: {
							var& prof = prof_st;
							u64 tsc_sum = 0;
							u64 tsc_min = U64_MAX;
							u64 tsc_max = 0;
							Loop(i, PROF_HISTORY_COUNT) {
								var frame_tsc = prof.frames_tsc[i];
								u64 elapsed = rng1u64_dim(frame_tsc);
								tsc_sum += elapsed;
								tsc_max = Max(tsc_max, elapsed);
								tsc_min = Min(tsc_min, elapsed);
							}
							f32 avg_time = ms_from_tsc(tsc_sum / PROF_HISTORY_COUNT);
							f32 min_time = ms_from_tsc(tsc_min);
							f32 max_time = ms_from_tsc(tsc_max);
							im::Text("%.1f fps %.1fms min %.1f, max %.1f, CPU %.1fGhz", 1000/avg_time, avg_time, min_time, max_time, f64(cpu_frequency) / Billion);
							im::SameLine();
							if(im::Button(prof.paused ? "unpause" : "pause")) prof.pause_toggle = true;
							
							u32 bg_text_col = u32_from_rgba({0.5f,0.5f,0.5f,1.0f});
							u32 fg_text_col = u32_from_rgba({0.9f,0.9f,0.9f,1.0f});
							f32 timeline_max_time = 200;
							f32 bar_pad = 2;
							local_persist f32 timeline_scale = 5;
							local_persist V2 timeline_off;

							u32 history_count = Min(prof.cur_frame, PROF_HISTORY_COUNT);
							u32 history_start = prof.cur_frame - history_count;
							u32 first_tsc_idx = history_start % PROF_HISTORY_COUNT;
							f32 frames_ms[PROF_HISTORY_COUNT] = {};

							Loop(i, history_count) frames_ms[i] = ms_from_tsc(rng1u64_dim(prof.frames_tsc[i]));
							im::PlotHistogram("##plot", frames_ms, history_count, first_tsc_idx, 0, 12, 20, {im::GetContentRegionAvail().x,30});

							Rng2 timeline_rect = rng2_size(im::GetCursorScreenPos(), im::GetContentRegionAvail());

							V2 cursor = timeline_rect.min + timeline_off;
							V2 size_actual = rng2_dim(timeline_rect);
							f64 timeline_width = size_actual.x * timeline_scale;
							f64 ms_to_ticks = f64(cpu_frequency) / Thousand;
							f64 ticks_to_pixels = timeline_width / (ms_to_ticks * timeline_max_time);
							var first_tsc = prof.frames_tsc[first_tsc_idx];
							var draw = im::GetWindowDrawList();
							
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
								draw->AddText(tick_pos+V2{0.5,0}, bg_text_col, strf(scratch, "%.1f ms", interval_time));
								if(marker_idx % 2 == 0) {
									imgui_draw_rect_filled(draw, {tick_pos, tick_pos + V2{interval_size*ms_width, timeline_rect.max.y}}, u32_from_rgba({1,1,1,0.02f}));
								}
							}

							cursor.y += bar_height;

							b32 first_time = true;
							ImPushClipRect(timeline_rect) Loop(k, ArrayCount(prof.tracks)) {
								String name = {};
								switch(k) {
									default: name = strf(scratch, "Worker %i", k-Prof_TrackWorkers); break;
									case Prof_TrackGpu: name = "Gpu Frame"; break;
									case Prof_TrackMainThread: name = "Main Thread"; break;
								}
								imgui_draw_rect_filled(draw, {V2{timeline_rect.min.x, cursor.y}, V2{timeline_rect.max.x, cursor.y+bar_height}}, u32_from_rgba(v4(v3(0.3f),0.3f)));
								draw->AddText(V2{timeline_rect.min.x, cursor.y}, bg_text_col, name);
								cursor.y += bar_height;
								var& track = prof.tracks[k];
								u32 track_depth = 0;
								Loop(i, history_count) {
									u32 frame_idx = (history_start + i) % PROF_HISTORY_COUNT;
									var range = track.events_ranges[frame_idx];
									var frame_tsc = prof.frames_tsc[frame_idx];
									Rng2 rect = rng2_shift({V2{f32((frame_tsc.min - first_tsc.min) * ticks_to_pixels), timeline_rect.min.y}, V2{f32((frame_tsc.max - first_tsc.min) * ticks_to_pixels), timeline_rect.max.y}}, V2{cursor.x});
									// if(!rng2_intersect(timeline_rect, rect)) continue;
									if((i % 2 == 0) && first_time) {
										imgui_draw_rect_filled(draw, rect, u32_from_rgba(v4(0.3)));
									}
									LoopRange(j, range) {
										var event = track.events.data[j % PROF_EVENT_COUNT];
										track_depth = Max(track_depth, event.depth+1);
										f32 start = (event.start_tsc - first_tsc.min) * ticks_to_pixels;
										f32 end = (event.end_tsc - first_tsc.min) * ticks_to_pixels;
										f32 bar_h = 20;
										f32 y = event.depth * bar_h;
										Rng2 rect = rng2_shift({V2{start, y}, V2{end, y+bar_h}}, cursor);
										if(rng2_intersect(timeline_rect, rect)) {
											V4 col = rgba_from_hsva({f32(hash(event.name))/U64_MAX, 0.6f, 0.5f, 1});
											V4 col_bottom = v4_hadamard(col, {0.8f, 0.8f, 0.8f, 1.0f});

											f32 max_pad_x = Max(rng2_width(rect) / 2 - 1, 0);
											V2 pad = {Min(max_pad_x, bar_pad), bar_pad};
											imgui_draw_rect_filled_multi_color(draw, rng2_pad(rect, -pad), u32_from_rgba(col), u32_from_rgba(col), u32_from_rgba(col_bottom), u32_from_rgba(col_bottom));
											
											f64 ms = ms_from_tsc(event.end_tsc - event.start_tsc);
											if(rng2_width(rect) > 20.0f) {
												String bar_text = event.name;
												V2 text_size = im::CalcTextSize(bar_text);
												V2 text_pos = rect.min;
												if(text_size.x * 2 < rng2_width(rect)) {
													bar_text = strf(scratch, "%s (%.2f ms)", event.name, ms);
													text_size = im::CalcTextSize(bar_text);
													text_pos = rng2_align_dim(rect, text_size).min;
												}
												rect = rng2_pad(rect, {-2,0});
												ImPushClipRect(rect) draw->AddText(text_pos, fg_text_col, bar_text);
											}
										}
									}
								}
								first_time = false;
								cursor.y += bar_height * track_depth;
							}

							if(im::IsWindowHovered()) {
								f32 zoom_dt = 0;
								if(im::IsKeyDown(ImGuiKey_LeftCtrl)) {
									zoom_dt += im::GetIO().MouseWheel / 5;
								}
								if(zoom_dt != 0) {
									f32 log_scale = Loge(timeline_scale) + zoom_dt;
									f32 new_scale = Clamp(Exp(log_scale), 0.02f, 10000);
									f32 scale_factor = new_scale / timeline_scale;
									timeline_scale = new_scale;
									V2 mouse_pos = im::GetMousePos() - timeline_rect.min;
									timeline_off.x = mouse_pos.x - (mouse_pos.x - timeline_off.x) * scale_factor;
								} else {
									timeline_off += V2{im::GetIO().MouseWheelH, im::GetIO().MouseWheel} * 10;
								}
							}
						}break;
						case WindowOp_Memory: {
							im::Text("%.2fmb commited", MB_from_bytes(os_commited_size()));
							var entries = alloca_slice(SortEntry32, MAX_ARENAS);
							Loop(i, MAX_ARENAS) entries[i] = {~u32(g_arena_track[i].pos), u32(i)};
							sort_radix32(entries);
							Loop(i, MAX_ARENAS) {
								ArenaTrack& track = g_arena_track[entries[i].idx];
								if(track.active) {
									im::Text("%*s pos: %.2fmb, cmt: %.2fmb", str_varg(track.name), MB_from_bytes(track.pos), MB_from_bytes(track.cmt));
									im::ProgressBar(f32(track.pos) / (track.cmt ? track.cmt : 1));
								}
							}
						}break;
						case WindowOp_Gpu: {
							Loop(i, g.stats_names.count) {
								im::Text("%*s invocations vert: %.3fm, frag: %.3fm", str_varg(g.stats_names[i]), f32(g.stats[i].vert_invocations) / Million, f32(g.stats[i].frag_invocations) / Million);
							}
						}break;
					}
					w.focused = im::IsWindowFocused(ImGuiFocusedFlags_ChildWindows);
				}
			}
		}
	}
	
	if(g.show_dear_demo) im::ShowDemoWindow((bool*)&g.show_dear_demo);
}

// MeshDesc load_obj(Allocator arena, String name) {
// 	Scratch scratch(arena);
// 	var positions = array_make<V3>(scratch);
// 	var normals = array_make<V3>(scratch);
// 	var uvs = array_make<V2>(scratch);
// 	var indexes = array_make<V3u>(scratch);

// 	// String str = R"(
// 	//   v  -4.4   14 4.1
// 	//   v   1.4  -14 4.1
// 	//   vt -4.4   14
// 	//   vt  1.4  -14
// 	//   vn -4.4   14 4.1
// 	//   vn  1.4  -14 4.1
// 	//   f 10/4/1 1/2/3 11/22/33
// 	//   f 20/2/2 91/42/13 141/22/33
// 	// )";

// 	struct WordLexer {
// 		String str;
// 		u32 cursor;
// 	};
// 	var word_lexer_next = [](WordLexer& l) {
// 		while(l.cursor < l.str.size && char_is_ws(l.str.str[l.cursor])) {
// 			l.cursor++;
// 		}
// 		u32 word_base = l.cursor;
// 		while(l.cursor < l.str.size && !char_is_ws(l.str.str[l.cursor])) {
// 			l.cursor++;
// 		}
// 		String res = {l.str.str + word_base, l.cursor - word_base};
// 		return res;
// 	};
// 	WordLexer l = {os_file_path_read_all_str(scratch, name)};
// 	for(String word = {}; (word = word_lexer_next(l)).size;) {
// 		// log_info("%s", word);
// 		if(word.str[0] == 'v' && word.str[1] == ' ') {
// 			V3 pos = {
// 			 f32_from_str(word_lexer_next(l)),
// 			 f32_from_str(word_lexer_next(l)),
// 			 f32_from_str(word_lexer_next(l)),
// 			};
// 			array_push(positions, pos);
// 			// log_info("%f %f %f", pos.x, pos.y, pos.z);
// 		} else if(word.str[0] == 'v' && word.str[1] == 'n') {
// 			V3 norm = {
// 				f32_from_str(word_lexer_next(l)),
// 				f32_from_str(word_lexer_next(l)),
// 				f32_from_str(word_lexer_next(l)),
// 			};
// 			array_push(normals, norm);
// 			// log_info("%f %f %f", norm.x, norm.y, norm.z);
// 		} else if(word.str[0] == 'v' && word.str[1] == 't') {
// 			V2 uv = {
// 				f32_from_str(word_lexer_next(l)),
// 				f32_from_str(word_lexer_next(l)),
// 			};
// 			array_push(uvs, uv);
// 			// log_info("%f %f", uv.x, uv.y);
// 		} else if(word.str[0] == 'f' && word.str[1] == ' ') {
// 			Loop(i, 3) {
// 				V3u raw = {};
// 				String word = word_lexer_next(l);
// 				u32 cursor = 0;
// 				String r = {};
// 				Loop(i, 3) {
// 					u32 num_base = cursor;
// 					while(cursor < word.size && char_is_digit(word.str[cursor])) {
// 						cursor++;
// 					}
// 					r = {word.str+num_base, cursor - num_base};
// 					raw.v[i] = u64_from_str(r) - 1;
// 					cursor++;
// 				}
// 				// log_info("%u %u %u", raw.x, raw.y, raw.z);
// 				V3u v = {raw.x, raw.z, raw.y};
// 				array_push(indexes, v);
// 			}
// 		}
// 	}

// 	var vertices = array_make<Vertex>(arena);
// 	var final_indices = array_make<u16>(arena);
// 	var map = map_make<u16>(scratch);
// 	Loop(i, indexes.count) {
// 		V3u idx = indexes[i];
// 		u64 h = hash_bytes(bytes_from(&idx));
// 		u16 value = 0;
// 		if(map_get(map, h, &value)) {
// 			array_push(final_indices, value);
// 		} else {
// 			Vertex v = {
// 			 .pos = v3f16(positions[idx.x]),
// 			 // .norm = normals[idx.y],
// 			 // .uv = v2_to_V2u16(uvs[idx.z]),
// 			 // .uv = v2_to_V2i8(uvs[idx.z]),
// 			 // .uv = uvs[idx.z],
// 			};
// 			u16 new_index = vertices.count;
// 			array_push(vertices, v);
// 			array_push(final_indices, new_index);
// 			map_set(map, h, new_index);
// 		} 
// 	}
// 	MeshDesc mesh = {
// 		.vertices = slice(vertices),
// 		// .indices = slice(final_indices),
// 	};
// 	return mesh;
// }

#define Gltf_i8  5120
#define Gltf_u8  5121
#define Gltf_i16 5122
#define Gltf_u16 5123
#define Gltf_u32 5125
#define Gltf_f32 5126

GltfInfo2 load_gltf2(Allocator arena, String name, b32 is_glb) {
	Scratch scratch(arena);
	String path = strf(scratch, "%s/%s", st->model_dir, name);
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
		cursor = os_file_path_read_all(arena, path);

		FileHeader* header = (FileHeader*)cursor.data;
		NoOp(header);
		Assert(str_match(String{(u8*)&header->magic, 4}, "glTF"));
		cursor = slice_skip(cursor, sizeof(FileHeader));

		ChunkHeader* json_chunk = (ChunkHeader*)cursor.data;
		Assert(str_match(String{(u8*)&json_chunk->chunk_type, 4}, "JSON"));
		cursor = slice_skip(cursor, sizeof(ChunkHeader));
		json = str_make(slice_prefix(cursor, json_chunk->chunk_length));
		cursor = slice_skip(cursor, json_chunk->chunk_length);

		ChunkHeader* bin_chunk = (ChunkHeader*)cursor.data;
		NoOp(bin_chunk);
		Assert(str_match(String{(u8*)&bin_chunk->chunk_type, 3}, "BIN"));
		cursor = slice_skip(cursor, sizeof(ChunkHeader));
	} else {
		json = os_file_path_read_all_str(scratch, path);
	}

	String bin_path = strf(scratch, "%s.bin", str_chop_last_dot(path));
	Slice bin = is_glb ? cursor : os_file_path_read_all(arena, bin_path);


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
			u64 size; AssertOk(js_u64(buffer_view_obj, "byteLength", &size));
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
						res.texture = str_copy(arena, name);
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
			var matrices = slice_cast<M4x4>(slice_off(bin, off, size));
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
					.rot = QUAT_IDENTITY,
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
					var timestamps = slice_cast<f32>(slice_off(bin, input_off, input_size));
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
						var values = slice_cast<V3>(slice_off(bin, output_off, output_size));
						samplers[i].values = slice_clone(arena, values).data;
					} else if(str_match(output_type, "VEC4")) {
						var values = slice_cast<V4>(slice_off(bin, output_off, output_size));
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
				//   case JsType_Null:log_info("nil"); break;
				//   case JsType_Bool:log_info("bool: %u", val->boolean); break;
				//   case JsType_Number: log_info("num: %f", val->number); break;
				//   case JsType_Str: log_info("str: %s", val->str); break;
				//   case JsType_Array: log_info("array"); break;
				//   case JsType_Obj: log_info("obj"); break;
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
				//   case JsType_Null: log_info("nil"); break;
				//   case JsType_Bool: log_info("bool: %u", val->boolean); break;
				//   case JsType_Number: log_info("num: %f", val->number); break;
				//   case JsType_Str: log_info("str: %s", val->str); break;
				//   case JsType_Array: log_info("array"); break;
				//   case JsType_Obj:  log_info("obj"); break;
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
	c.zoom = ClampBot(c.zoom, 0.02f);
	c.zoom2.y = Clamp(c.zoom, 0.01f, 3);
	f32 t = Pow(c.zoom + 1, 2);
	f32 ratio = t * 0.3f;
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
				case WatchOp_ReloadUberShader: {
					// String shader_filepath = strf(scratch, "%s/%s", g.shader_dir, S("uber.slang"));
					// String shader_compiled_filepath = strf(scratch, "%s/%s", g.shader_compiled_dir, name);
					// os_file_path_copy_mtime(shader_filepath, shader_compiled_filepath);
					// reload_shader(shader_name);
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
					String shader_compiled_filepath = strf(scratch, "%s/%s%s", g.shader_compiled_dir, str_chop_last_dot(name), S(".spv"));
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

EntDesc default_thing_desc() {
	EntDesc res = {
		.scale = 1,
		.rot = QUAT_IDENTITY,
		.color = WHITE,
		.mesh_id = {Mesh_Cube},
	};
	return res;
}

Ent& get_thing(EntId id) { return pool_get(st->things, id); }

void push_child_thing(EntId parent, EntId child) {
	var& g = *st;
	var& p = get_thing(parent);
	var& c = get_thing(child);
	c.parent = parent.idx;
	var& things = g.things.pool.data;
	if(p.first) {
		cdll_insert_before(things, p.first, child.idx);
	} else {
		p.first = child.idx;
		cdll_init(things, child.idx);
	}
}

void remove_child_thing(EntId id) {
	var& g = *st;
	var& things = g.things.pool.data;
	var& n = things[id.idx];
	u32 parent = n.parent;
	u32 next = n.next;
	if(next == id.idx) {
		things[parent].first = 0;
	} else {
		if(things[parent].first == id.idx) {
			things[parent].first = next;
		}
		cdll_remove(things, id.idx);
	}
	n.parent = 0;
	n.next = 0;
	n.prev = 0;
}

String dumb_struct(Allocator arena, Slice<MemberDefinition> members, void* ptr) {
	Scratch scratch(arena);
	var res = dstr_make(arena);
	for(var member : members) {
		u8* member_ptr = (u8*)ptr + member.offset;
		switch(member.type) {
			default:break;
			case MetaType_u32: {
				dstr_pushf(res, "%s %u\n", member.name, *(u32*)member_ptr);
			}break;
			case MetaType_i32: {
				dstr_pushf(res, "%s %u\n", member.name, *(i32*)member_ptr);
			}break;
			case MetaType_b32: {
				dstr_pushf(res, "%s %u\n", member.name, *(b32*)member_ptr);
			}break;
			case MetaType_f32: {
				dstr_pushf(res, "%s %f\n", member.name, *(f32*)member_ptr);
			}break;
			case MetaType_v2: {
				V2 v = *(V2*)member_ptr;
				dstr_pushf(res, "%s %f %f\n", member.name, v.x, v.y);
			}break;
			case MetaType_v3: {
				V3 v = *(V3*)member_ptr;
				dstr_pushf(res, "%s %f %f %f\n", member.name, v.x, v.y, v.z);
			}break;
			case MetaType_v4: {
				V4 v = *(V4*)member_ptr;
				dstr_pushf(res, "%s %f %f %f %f\n", member.name, v.x, v.y, v.z, v.w);
			}break;
			case MetaType_Rng3: {
				Rng3 v = *(Rng3*)member_ptr;
				dstr_pushf(res, "%s %f %f %f %f %f %f\n", member.name, v.min.x,v.min.y,v.min.z, v.max.x,v.max.y,v.max.z);
			}break;
			case MetaType_String: {
				String v = *(String*)member_ptr;
				dstr_pushf(res, "%s \"%s\"\n", member.name, v);
			}break;
			// case MetaType_MeshId: {
			// 	// MeshId v = *(MeshId*)member_ptr;
			// 	// dstr_pushf(res, "%s \"%s\"\n", member.name, st->str_from_mesh_id[v.idx]);
			// }break;
			// case MetaType_MaterialId: {
			// 	// MaterialId v = *(MaterialId*)member_ptr;
			// 	// dstr_pushf(res, "%s \"%s\"\n", member.name, st->str_from_material_id[v.idx]);
			// }break;
		}
	}
	return res;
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
		u8* mem = (u8*)ptr + member.offset;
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
	EntId observer;
	EntId observed;
	u32 next_observed, prev_observed;
	u32 next_observer, prev_observer;
};

Pool<Observation, 1*KB> observations;
Map<u32, 1*KB> first_observed;
Map<u32, 1*KB> first_observer;

Slice<EntId> find_observed(Allocator arena, EntId observer) {
	var res = array_make<EntId>(arena);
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

Slice<EntId> find_observers(Allocator arena, EntId observed) {
	var res = array_make<EntId>(arena);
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

u32 add_observation(EntId observer, EntId observed) {
	u32 idx = pool_push(observations, {.observed = observed, .observer = observer});
	{
		u64 key = observer.idx;
		u32 first = 0;
		if(map_get(first_observed, key, &first)) {
			cdll_insert_before_ex(observations.data, first, idx, next_observed, prev_observed);
		} else {
			cdll_list_init_ex(observations.data, idx, next_observed, prev_observed);
			map_set(first_observed, key, idx);
		}
	}
	{
		u64 key = observed.idx;
		u32 first = 0;
		if(map_get(first_observer, key, &first)) {
			cdll_insert_before_ex(observations.data, first, idx, next_observer, prev_observer);
		} else {
			cdll_list_init_ex(observations.data, idx, next_observer, prev_observer);
			map_set(first_observer, key, idx);
		}
	}
	return idx;
}

void remove_observation(u32 idx) {
	var o = observations.data[idx];
	{
		cdll_remove_ex(observations.data, idx, next_observed, prev_observed);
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
		cdll_remove_ex(observations.data, idx, next_observer, prev_observer);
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

void print_observed(EntId id) {
	Scratch scratch;
	var s = find_observed(scratch, id);
	print("Thing %i is observed by: ", id.idx);
	for(var idx : s) {
		print("%i ", idx);
	}
	println("");
}

void print_observers(EntId id) {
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

	log_info("-- before removal --");
	print_observers({1}); /* expect: 2 3 4 (some order) */
	print_observed({2});	 /* expect: 1 5 */
	print_observed({3});	 /* expect: 1 */
	print_observers({5}); /* expect: 2 */

	/* Enemy B stops observing Player */
	remove_observation(enemyB_watches_player);

	log_info("\n-- after Enemy B stops observing Player --");
	print_observers({1}); /* expect: 2 4 only, no 3 */
	print_observed({3});	 /* expect: (nothing) - B's chain is now empty */
}

void init() {
	Scratch scratch;
	var& g = *st;
	
	g.asset_dir = strf(g.arena, "%s/%s", os_cur_directory(), S("../assets"));
	g.shader_dir = str_cat(g.arena, g.asset_dir, "/shaders");
	g.shader_compiled_dir = str_cat(g.arena, g.shader_dir, "/compiled");
	g.model_dir = str_cat(g.arena, g.asset_dir, "/models");
	g.texture_dir = str_cat(g.arena, g.asset_dir, "/textures");
	g.font_dir = str_cat(g.arena, g.asset_dir, "/fonts");

	for(var s : os_args()) {
		if(str_match(s, "compile_shaders")) {
			u64 s = os_now_ns();
			shaders_compile(scratch);
			shaders_compile_join();
			log_info("took: %fms", f64(os_now_ns()-s) / Million);
			os_exit(0);
		}
	}

	g.frame_arena = arena_make();
	shaders_compile(scratch);
	cpu_find_frequency();
	ProfScope("init") {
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

extern "C" void update(HotReloadData* data) {
	Scratch scratch;
if(data->ctx == nil) {
		Arena arena = arena_make(.name = "common arena");
		data->ctx = st = push_struct_zero(arena, GlobalState);
		st->arena = arena;
		u64 start = cpu_now();
		init();
		log_debug("init time: %fms", ms_from_tsc(cpu_now() - start));
#if BUILD_HOTRELOAD
		watch_add(data->lib_path, WatchOp_NotifyHotreload);
		watch_add(strf(st->arena, "%s/../src/shared_header.h", os_cur_directory()), WatchOp_ReloadUberShader);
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
		if(st->hotreload) goto hotreload;
		u64 target_fps = Billion / g.fps;
		prof_begin_frame();
		ProfScope("frame") {
			os_pump_messages();
			u64 now_ns = os_now_ns();
			time_dt = f64(now_ns - prev_ns) / Billion;
			time_now += time_dt;
			prev_ns = now_ns;
			imgui_impl_new_frame();
			update_game();
			r_end();
			watch_update();

			u64 frame_duration = os_now_ns() - now_ns;
			if(frame_duration < target_fps) {
				u64 sleep_time = target_fps - frame_duration;
				ProfScope2("main sleep");
				os_sleep_ms(sleep_time / Million);
			}
		}
		prof_end_frame();
		current_frame++;
		arena_clear(st->frame_arena);
	}

	// vk_shutdown();
	// os_gfx_shutdown();
	os_exit(0);

	hotreload:
	// thread_wait_remanings();
	thread_wait_all();

	prof_st = {};
	g.stats.count = 0;

}

b32 input_key_down(Key key)     { return bitset_get(st->prev_input, key) == true; }
b32 input_key_up(Key key)       { return bitset_get(st->prev_input, key) == false; }
b32 input_key_was_down(Key key) { return bitset_get(st->cur_input, key) == true; }
b32 input_key_was_up(Key key)   { return bitset_get(st->cur_input, key) == false; }
b32 input_key_pressed(Key key)  { return input_key_down(key) && input_key_was_up(key); }
b32 input_key_released(Key key) { return input_key_up(key) && input_key_was_down(key); }

EntId make_thing(EntDesc desc) {
	var& g = *st;
	Ent e = {
		.pos = desc.pos,
		.rot = desc.rot,
		.scale = desc.scale,
		.mesh = desc.mesh_id,
		.mat = desc.mat_id,
		.aabb = desc.aabb,
		.color = desc.color,
		.vel = desc.vel,
	};
	EntId id = pool_push(g.things, e);
	return id;
}

void destroy_thing(EntId id) {
	var& g = *st;
	pool_remove(g.things, id);
}

void select_obj() {
	var& g = *st;
	Ray r = screen_to_ray(g.inv_view_proj, g.cam.pos, os_mouse_pos());
	var desc = default_thing_desc();
	desc.pos = g.cam.pos;
	desc.scale = 0.3f;
	desc.vel = v3_norm(r.dir) * 30;
	make_thing(desc);
	r.dir *= 10;
	array_push(g.persistent_lines, r.pos);
	array_push(g.persistent_lines, r.pos + r.dir);
}

// void save_game_state() {
// 	Scratch scratch;
// 	var& g = *st;
// 	DString data = dstr_make(scratch);

// 	{
// 		dstr_push(data, "Camera {\n");
// 		dstr_pushf(data, "pos %s\n", write_v3(scratch, g.cam.pos));
// 		dstr_pushf(data, "dir %f %f %f\n", write_v3(scratch, g.cam.dir));
// 		dstr_pushf(data, "yaw %f\n", g.cam.yaw);
// 		dstr_pushf(data, "pitch %f\n", g.cam.pitch);
// 		dstr_pushf(data, "fov %f\n", g.cam.fov);
// 		dstr_pushf(data, "accel %f\n", g.cam.accel);
// 		dstr_pushf(data, "vel %s\n", write_v3(scratch, g.cam.vel));
// 		dstr_pushf(data, "vel_friction %f\n", g.cam.vel_friction);
// 		dstr_push(data, "}\n");
// 	}

// 	{
// 		dstr_push(data, "Things {\n");
// 		u32 idx = 0;
// 		LoopOff(i, 1, MAX_ENTS) {
// 			var& e = g.things.pool.data[i];
// 			if(!e.active) continue;
// 			e.serialized_idx = idx;
// 			dstr_push(data, "{\n");
// 			dstr_pushf(data, "pos %s\n", write_v3(scratch, e.pos));
// 			dstr_pushf(data, "rot %s\n", write_v4(scratch, e.rot));
// 			dstr_pushf(data, "scale %f\n", e.scale);
// 			// dstr_pushf(data, "mesh \"%s\"\n", g.str_from_mesh_id[e.mesh.idx]);
// 			// dstr_pushf(data, "mat \"%s\"\n", g.str_from_material_id[e.mat.idx]);
// 			dstr_push(data, "}\n");
// 			idx++;
// 		}
// 		dstr_push(data, "}\n");
// 		dstr_push(data, "ThingEnum {\n");
// 		dstr_push(data, "}\n");
// 	}

// 	// {
// 	// 	dstr_push(data, "Camera {\n");
// 	// 	dstr_push(data, dumb_struct(scratch, slice(members_of_Camera), &g.cam));
// 	// 	dstr_push(data, "}\n");
// 	// }

// 	// // Things
// 	// dstr_push(data, "Things {\n");
// 	// {
// 	// 	Thing e = get_thing(g.cube1);
// 	// 	dstr_push(data, "cube1 {\n");
// 	// 	dstr_push(data, dumb_struct(scratch, slice(members_of_Thing), &e));
// 	// 	dstr_push(data, "}\n");
// 	// }
// 	// dstr_push(data, "}\n");

// 	// {
// 	// 	LoopIter(it, things_begin()) {
// 	// 		Thing& e = *it;
// 	// 		dstr_push(data, "Thing {\n");
// 	// 		dstr_push(data, dumb_struct(scratch, slice(members_of_Thing), &e, e.flags));
// 	// 		dstr_push(data, "}\n");
// 	// 	}
// 	// }
// 	os_file_path_write_all(strf(scratch, "%s/saved", os_cur_directory(), S("saved")), dstr_slice(data));
// }

// void load_game_state() {
// 	var& g = *st;
// 	Scratch scratch;
// 	LoopOff(i, 1, MAX_ENTS) {
// 		if(!g.things.pool.data[i].active) continue;
// 		destroy_thing(pool_get_handle(g.things, i));
// 	}
// 	pool_clear(g.things);
// 	g.things_count = 0;
// 	String str = os_file_path_read_all_str(scratch, strf(scratch, "%s/saved", os_cur_directory(), S("saved")));
// 	Slice tokens = tokens_from_str(scratch, str);
// 	Parser p = parser_make(tokens);
// 	while(p.cur < p.tokens.count) {
// 		Token tok = tok_advance(p);
// 		if(tok.type == TokenType_Identifier) {
// 			if(str_match(tok.str, "Camera")) {
// 				tok_expect(p, TokenType_OpenBrace);
// 				tok_expect(p, TokenType_Identifier); g.cam.pos = parse_v3(p);
// 				tok_expect(p, TokenType_Identifier); g.cam.dir = parse_v3(p);
// 				tok_expect(p, TokenType_Identifier); g.cam.yaw = parse_f32(p);
// 				tok_expect(p, TokenType_Identifier); g.cam.pitch = parse_f32(p);
// 				tok_expect(p, TokenType_Identifier); g.cam.fov = parse_f32(p);
// 				tok_expect(p, TokenType_Identifier); g.cam.accel = parse_f32(p);
// 				tok_expect(p, TokenType_Identifier); g.cam.vel = parse_v3(p);
// 				tok_expect(p, TokenType_Identifier); g.cam.vel_friction = parse_f32(p);
// 				tok_expect(p, TokenType_CloseBrace);
// 			} else if(str_match(tok.str, "Things")) {
// 				tok_expect(p, TokenType_OpenBrace);
// 				while(tok_match(p, TokenType_OpenBrace)) {
// 					ThingDesc desc = {};
// 					tok_expect(p, TokenType_Identifier); desc.pos = parse_v3(p);
// 					tok_expect(p, TokenType_Identifier); desc.rot = parse_v4(p);
// 					tok_expect(p, TokenType_Identifier); desc.scale = parse_f32(p);
// 					// tok_expect(p, TokenType_Identifier); map_get(g.mesh_id_from_str, hash(tok_advance(p).str), &desc.mesh_id);
// 					// tok_expect(p, TokenType_Identifier); map_get(g.material_id_from_str, hash(tok_advance(p).str), &desc.mat_id);
// 					make_thing(desc);
// 					tok_expect(p, TokenType_CloseBrace);
// 				}
// 				tok_expect(p, TokenType_CloseBrace);
// 			} else if(str_match(tok.str, "ThingEnum")) {
// 				tok_expect(p, TokenType_OpenBrace);
// 				while(!tok_match(p, TokenType_CloseBrace)) {
// 					// var t = tok_expect(p, TokenType_Identifier);
// 					// u32 thing_idx = parse_u32(p) + 1;
// 					// u32 enum_idx = map_get(g.str_to_thing_enum, hash(t.str)).value;
// 					// g.thing_enums[enum_idx] = pool_get_handle(g.things.pool, thing_idx);
// 				}
// 			}
// 		}
// 	}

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
// }

void make_lights(u32 count, V2 rng) {
	var& g = *st;
	Loop(i, count) {
		Light light = {
			.pos = v3_rand_range(V3{-1300, 0, -600}, V3{1200, 800, 500}),
			.intensity = rand_f32_range(0.3f, 1),
			.color = u32_from_rgb(v3_rand_range(V3{}, v3(1))),
			.rad = rand_f32_range(rng.x, rng.y),
			.active = true,
		};
		pool_push(g.lights, light);
		g.lights_count++;
	}
}

struct Header {
	u32 vert_count;
	u32 vert_off;
	u32 index_count;
	u32 index_off;
	u32 img_size;
	u32 img_off;
};

// struct MeshData {
// 	u32 vert_count;
// 	u32 vert_off;
// 	u32 index_count;
// 	u32 index_off;
// };
// struct Header2 {
// 	u32 mesh_data_count;
// };

void init_game() {
	ProfFunc;
	Scratch scratch;
	var& g = *st;
	g.lit_on = false;
	
	///////////////////////////////////
	// Assets
	{
		g.cur_cubemap = make_texture_async({.name = "night_cubemap", .is_cube = true});
		
		{
			// Bytes data = os_file_path_read_all(scratch, "/home/Mok/Blender/tmp/cube.bin");
			Bytes data = os_file_path_read_all(scratch, "/home/Mok/dev/Engine/assets/models/tmp/Cube.001.bin");
			// Bytes data = os_file_path_read_all(scratch, "/home/Mok/dev/Engine/assets/models/tmp/1_body.bin");
			Header* h = (Header*)data.data;
			struct Vertex2 {
				V3 pos;
				V3 norm;
				V2 uv;
			};
			var loaded_vert = slice_cast<Vertex2>(slice_off(data, h->vert_off, h->vert_count*sizeof(Vertex2)));
			var indices = slice_cast<u32>(slice_off(data, h->index_off, h->index_count*sizeof(u32)));
			var vertices = push_slice(scratch, Vertex, loaded_vert.count);
			Rng3 aabb = rng3_empty();
			Loop(i, vertices.count) {
				vertices[i].pos = v3f16(loaded_vert[i].pos);
				vertices[i].norm = pack_v3_snorm8(loaded_vert[i].norm);
				vertices[i].uv = v2f16(loaded_vert[i].uv);
				rng3_push(aabb, loaded_vert[i].pos);
			}
			make_mesh_blocking_at({Mesh_Tmp}, {.vertices = vertices, .indices = indices, .aabb = aabb});
			
			if(h->img_size) {
				var img = slice_off(data, h->img_off, h->img_size);
				make_texture_blocking_at({Texture_Tmp}, decode_image(img));
			}
		}

		Rng3 triangle_aabb = rng3_empty();
		for(var v : g_triangle_vertices) rng3_push(triangle_aabb, v3(v.pos));
		make_mesh_async_at({Mesh_Triangle}, {.vertices = slice(g_triangle_vertices), .aabb = triangle_aabb});
		Rng3 axis_aabb = rng3_empty();
		for(var v : g_axis_vertices) rng3_push(axis_aabb, v3(v.pos));
		make_mesh_async_at({Mesh_Axis}, {.vertices = slice(g_axis_vertices), .aabb = axis_aabb});

		make_mesh_async_at({Mesh_Cube}, {.name = "cube_ok_uv.glb"});
		make_mesh_async_at({Mesh_MonkeyGlb}, {.name = "monkey.glb"});
		make_mesh_async_at({Mesh_CubeGlft}, {.name = "cube.gltf"});
		make_mesh_async_at({Mesh_Barrack}, {.name = "castle.gltf"});
		make_mesh_async_at({Mesh_CubeTest}, {.name = "test_cube.glb"});
		{
			var info = load_gltf2(g.arena, "t1.gltf", false);
			make_mesh_async_at({Mesh_T}, gltf_mesh_descs(g.arena, info)[0]);
			array_push_elems(g.bones, info.bones);
			array_push_elems(g.inv_matrices, info.inv_matrices);
			g.anim = info.anim;
		}
		{
			// var info = load_gltf(g.arena, "Sponza.gltf", false);
			// g.model.meshes = push_slice(g.arena, MeshId, info.meshes.count);

			// var info2 = load_gltf2(g.arena, "Sponza.gltf", false);
			// var meshes_desc = gltf_mesh_descs(g.arena, info2);
			// g.model.meshes = push_slice(g.arena, MeshId, meshes_desc.count);
			// g.model.materials = push_slice(g.arena, MaterialId, meshes_desc.count);
			// Loop(i, g.model.meshes.count) {
			// 	g.model.meshes[i] = make_mesh_async(meshes_desc[i]);
			// 	g.model.materials[i] = make_material({
			// 	 .type = Shader_Texture,
			// 	 .pip_state = pip_state,
			// 	 .base_color = make_texture_async({.name = strf(g.arena, "sponza/%s", info2.attributes[i].texture)}),
			// 	});
			// }
		}

		make_texture_async_at({Texture_Orange}, {.name = "orange_lines_512.png", .mipmaps = true});
		make_texture_async_at({Texture_Container}, {.name = "container.jpg", .mipmaps = true});
		make_texture_async_at({Texture_Barrack}, {.name = "castle_diffuse.png", .mipmaps = true});
		make_texture_async_at({Texture_Bricks}, {.name = "bricks.png", .mipmaps = true});
	}

	{
		g.cam.pos = {0,0,5};
		g.cam.yaw = 180;
		g.cam.fov = 45;
		g.cam.vel_friction = 7.7f;
		g.cam.accel = 300;
		g.cam.dir = spherical_coord(1, g.cam.yaw, g.cam.pitch);
		g.view = m4x4_look_at(g.cam.pos, g.cam.dir, V3_UP);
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
		ArrayCopy(&g.cur_input, os_get_keys());
		ArrayCopy(&g.prev_input, &g.cur_input);
	}
	dev_update();

	array_clear(g.runtime_bones);
	array_push_elems(g.runtime_bones, slice(g.bones));
	update_animation(g.anim, {slice(g.runtime_bones)}, fract(time_now));

	// Test jobs
	#if 0
	ProfScope("push jobs") {
		Loop(i, 4) {
			// thread_push({.fn = [](void* ctx) {os_sleep_ms(rand_u32()%6);}, .priority = TaskPriority_Low});
			thread_push(0, TaskPriority_High, [=]() { ProfScope2("sleep work");os_sleep_ms(rand_u32_rng(4, 8)); });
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
	
	Loop(i, MAX_ENTS) {
		var& t = g.things.pool.data[i];
		if(!t.active) continue;
		t.pos += t.vel * time_dt;
		// draw_thing(pool_get_handle(g.things, i));
	}
	for(u32 i = 0; i < g.persistent_lines.count; i += 2) {
		draw_line(g.persistent_lines[i], g.persistent_lines[i+1], WHITE);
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
		V4 yaw = quat_axis_angle(V3_UP, (g.cam.yaw+180)*DEG2RAD);
		V4 pitch = quat_axis_angle(V3_RIGHT, g.cam.pitch*DEG2RAD);
		V4 quat = quat_mul(yaw, pitch);
		g.cam.dir = quat_back(quat);
		g.view = m4x4_look_at(g.cam.pos, g.cam.pos + g.cam.dir, quat_up(quat));
		g.proj = m4x4_perspective(g.cam.fov*DEG2RAD, f32(os_win_width()) / os_win_height(), 0.1f, 5000.0f);
		g.view_proj = g.proj * g.view;
		g.inv_view = m4x4_look_at_inverse(g.cam.pos, g.cam.pos + g.cam.dir);
		g.inv_proj = m4x4_perspective_inverse(g.cam.fov*DEG2RAD, f32(os_win_width()) / os_win_height(), 0.1f, 1000.0f);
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
		draw_line(pos, line_len * V3_RIGHT, RED);
		draw_line(pos, line_len * V3_UP, GREEN);
		draw_line(pos, line_len * V3_FORWARD, BLUE);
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
		draw_mesh({.mesh = Mesh_Axis, .pip = PipState_Line, .flags = DrawFlag_VertColor, .pos = pos, .scale = 0.1f});
	}
	draw_mesh({.mesh = Mesh_Barrack, .pos = {0,0,-40}, .tex = Texture_Barrack, .flags = DrawFlag_Texture});
	draw_mesh({.mesh = Mesh_Barrack, .pos = {40,0,-40}, .tex = Texture_Barrack, .color = u32_from_rgba({180,12,41, 128}), .pip = PipState_Blend, .flags = DrawFlag_Texture});
	draw_grid(v3(0), 40, 2, u32_from_rgba(v4(0.7)));

	draw_mesh({.mesh = Mesh_T, .tex = Texture_Container, .flags = DrawFlag_Skinned | DrawFlag_Texture});
	// Loop(i, g.model.meshes.count) {
	// 	// draw_mesh(g.model.meshes[i], g.materials_ids[Material_Orange], V3());
	// 	draw_mesh(g.model.meshes[i], g.model.materials[i], V3());
	// }
	// draw_mesh(g.mesh, g.materials_ids[Material_Orange], V3());

	draw_mesh({.mesh = Mesh_Cube, .color = GREEN, .pos = pool_get(g.lights, g.light).pos});
	LoopOff(i, 1, MAX_LIGHTS) {
		var& light = g.lights.pool.data[i];
		if(!light.active) continue;
		// light.rad = 1000;
		// draw_mesh({.mesh = Mesh_Cube, .type = Shader_Color, .color = light.color, .pos = light.pos});
	}

	// V3 pos = v3(0);
	// M4x4 move = m4x4_translate(V3{Cos(time_now)*8, 0, 0});
	// M4x4 rot = m4x4_rotate_z(Cos(time_now)*4);
	// draw_mesh(Mesh_Cube, Material_Orange, pos);

	// Loop(i, MAX_LIGHTS) {
	// 	var& light = g.lights.pool.data[i];
	// 	if(!light.active) continue;
	// 	V4 q = quat_axis_angle(V3_UP, time_dt);
	// 	light.pos = quat_rotate(q, light.pos);
	// }
	u32 size = 10;
	Loop(x, size) {
		Loop(y, size) {
			Loop(z, size) {
				V3 pos = V3{f32(x),f32(y),f32(z)} * 3;
				draw_mesh({.mesh = Mesh_Cube, .tex = Texture_Container, .pos = pos, .color = u32_from_rgba({0.8,0.4,0.2,0.1}), .pip = PipState_Blend, .transparent = true, .flags = DrawFlag_Texture});
			}
		}
	}
	
	draw_rect(rng2_size(v2(100), v2(100)), 0, WHITE);
	draw_rect(rng2_size(v2(200), v2(100)), g.textures[Texture_Orange].descriptor_idx, WHITE);

	// draw_mesh(This_Mesh, This_Shader, pip_state, Material{}, pos, scale, rot)
	// draw_mesh({.mesh = {Mesh_Tmp}, .tex = {Texture_Tmp}, .color = RED, .pos = {8,0,0}});
	draw_mesh({.mesh = Mesh_Tmp, .tex = Texture_Container, .color = RED, .pos = {8,0,0}, .flags = DrawFlag_Texture});
	// draw_mesh2({.mesh = Mesh_Cube, .pos = {2,0,0}});
	// draw_mesh2({.mesh = Mesh_Barrack, .pos = {2,0,0}});
	// draw_mesh2({.mesh = Mesh_Tmp, .pos = {2,0,0}, .pip = PipState_Line});
	// draw_mesh({.mesh = Mesh_Cube, .flags = DrawFlag_Sky | DrawFlag_CubeMap});
	draw_mesh({.mesh = Mesh_Cube, .tex = g.cur_cubemap.idx, .flags = DrawFlag_Sky | DrawFlag_CubeMap, .pip = PipState_Sky, .layer = Layer_Sky});
}



