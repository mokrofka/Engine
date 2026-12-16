#include "com.slang"
// printf("hello %v4f", in.pos);
// VS_Entry VSOutput vs_main(Vertex in, u32 vert_id: SV_VertexID, u32 draw_id: SV_DrawIndex, u32 inst_id: SV_InstanceID) {

V2 make_screen_uv(u32 vert_id) { return V2(vert_id & 2, (vert_id << 1) & 2); }
V4 make_screen_pos(V2 uv) { return V4(uv * 2.0 - 1.0, 0, 1); }

VS_Entry VSOutput vs_uber(u32 vert_id: SV_VertexID, u32 draw_id: SV_DrawIndex, u32 inst_id: SV_InstanceID) {
	u32 drawcall_idx = push.idx + draw_id;
	DrawCall draw = drawcalls[drawcall_idx];
	VSOutput o;
	Vertex in;
	if(flag_any(draw.flags, DrawCallFlag_Indexed)) {
		in = vertices[draw.mesh.vert_off + indices[draw.mesh.base + vert_id]];
	} else {
		if(flag_any(draw.flags, DrawCallFlag_CpuVertices)) {
			in = cpu_vertices[vert_id];
		} else {
			in = vertices[draw.mesh.base + vert_id];
		}
	}

	switch(draw.type) {
		case ShaderType_Cube: {
			M4x4 view = st.view;
			view[0][3] = 0;
			view[1][3] = 0;
			view[2][3] = 0;
			V4 pos = st.projection * (view * V4(in.pos, 1));
			o.pos = V4(pos.xy, pos.w, pos.w);
			o.norm = in.pos;
		}break;
		case ShaderType_E_Color: {
			o.pos = st.projection_view * (draw.model * V4(in.pos, 1.0));
		}break;
		case ShaderType_Texture: {
			V4 pos = V4(in.pos, 1);
			V3 norm = unpack_v3_snorm8(in.norm);

			if(flag_any(draw.flags, DrawCallFlag_Skeleton)) {
				M4x4 skin =
					unpack_unorm8(in.weights.x) * skin_matrices[in.joints.x] +
					unpack_unorm8(in.weights.y) * skin_matrices[in.joints.y] +
					unpack_unorm8(in.weights.z) * skin_matrices[in.joints.z] +
					unpack_unorm8(in.weights.w) * skin_matrices[in.joints.w];
				pos = skin * pos;
				norm = M3x3(skin) * norm;
				// printf("%i %i %i %i", in.joints.x, in.joints.y,in.joints.z,in.joints.w);
			}
			pos = draw.model * pos;
			o.pos = st.projection_view * pos;
			o.uv = in.uv;
			o.pos_ws = pos.xyz;
			o.norm_ws = M3x3(draw.model) * norm;
		}break;
		case ShaderType_VertColor: {
			o.pos = st.projection_view * (draw.model * V4(in.pos, 1.0));
			o.color = rgba_from_u32(in.color);
		}break;
		case ShaderType_Line: {
			o.pos = st.projection_view * V4(in.pos, 1);
			// o.color = rgba_from_u32(in.color);
			V4 col = rgba_from_u32(in.color);
			o.color = col;
		}break;
		case ShaderType_Screen: {
			o.uv = make_screen_uv(vert_id);
			o.pos = make_screen_pos(o.uv);
		}break;
		case ShaderType_SoftwareRender: {
			o.uv = make_screen_uv(vert_id);
			o.pos = make_screen_pos(o.uv);
		}break;
	}
	o.id = drawcall_idx;
	return o;
}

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
	Loop(i, st.lights_count) {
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

FS_Entry V4 fs_uber(VSOutput in) {
	V4 o = {};
	DrawCall draw = drawcalls[in.id];
	switch(draw.type) {
		case ShaderType_Cube: {
			o = sample_cube(st.cubemap, in.norm);
			// sample = sample_texture(in.texture, in.uv);
		}break;
		case ShaderType_E_Color: {
			o = drawcalls[in.id].color;
		}break;
		case ShaderType_Texture: {
			u32 tex = materials[draw.mat].tex;
			if(tex != 0) {
				o = sample_texture(tex, in.uv);
			} else {
				o = rgba_from_u32(drawcalls[in.id].color);
				break;
			}
			// Light light = lights[0];
			// V3 n = normalize(in.norm_ws);
			// V3 p = in.pos_ws;
			// V3 delta = light.pos - p;
			// f32 dist = length(delta);
			// V3 L = delta / dist;
			// f32 diffuse = max(dot(n, L), 0);
			// f32 attenuation = max(1 - dist / light.rad, 0.0);
			// V3 light_contribution = rgba_from_u32(light.color).xyz * light.intensity * diffuse * attenuation;
			// o.rgb *= light_contribution;

			V3 res = do_light(10, in.pos_ws, normalize(in.norm_ws));
			o.rgb *= res;
		}break;
		case ShaderType_VertColor: {
			o = in.color;
		}break;
		case ShaderType_Line: {
			o = in.color;
		}break;
		case ShaderType_Screen: {
			o = sample_texture(draw.cur_resolve_idx, in.uv);
		}break;
		// case ShaderType_SoftwareRender: {
		// 	u32 x = (u32)in.pos.x;
		// 	u32 y = (u32)in.pos.y;
		// 	o = rgba_from_u32(software_render[(u32)(y * st.res.x + x)]);
			// if(o.w < 0.1) discard;
		// }break;
	}
	return o;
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
	o.vert = V4(2 * dst_pos.x / st.res.x - 1, 2 * dst_pos.y / st.res.y - 1, 0, 1);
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

f32 rounded_rect_sdf(V2 sample_pos, V2 rect_center, V2 rect_half_size, f32 r) {
	V2 d2 = abs(rect_center - sample_pos) - rect_half_size + V2(r, r);
	return min(max(d2.x, d2.y), 0.0) + length(max(d2, 0.0)) - r;
}

FS_Entry V4 fs_ui(UI_VSOutput in) {
	V4 sample = V4(1);
	// Font?
	if(flag_has(in.flags, GpuUI_RectFlag_IsFont)) {
		f32 r = sample_texture(in.texture, in.uv).r;
		sample = r;
	}
	// Texture?
	else if(in.texture > 0) {
		sample = sample_texture(in.texture, in.uv);
	}

	f32 softness = in.edge_softness;
	V2 softness_padding = V2(max(0, softness*2-1));
	f32 dist = rounded_rect_sdf(in.dst_pos, in.dst_center, in.dst_half_size-softness_padding, in.corner_radius);
	f32 sdf_factor = 1.f - smoothstep(0, 2*softness, dist);

	f32 border_factor = 1;
	if(in.border_thickness != 0) {
		V2 interior_half_size = in.dst_half_size - V2(in.border_thickness);
		f32 interior_radius_reduce_f = min(interior_half_size.x/in.dst_half_size.x, interior_half_size.y/in.dst_half_size.y);
		f32 interior_corner_radius = in.corner_radius * square(interior_radius_reduce_f);
		f32 inside_d = rounded_rect_sdf(in.dst_pos, in.dst_center, interior_half_size-softness_padding, interior_corner_radius);
		f32 inside_f = smoothstep(0, 2*softness, inside_d);
		border_factor = inside_f;
	}

	V4 color = in.color * sample * sdf_factor * border_factor;
	return color;
}




