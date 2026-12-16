import bpy
import struct

obj = bpy.context.active_object

if obj is None or obj.type != 'MESH':
	raise RuntimeError("Select a mesh object first")

mesh =	obj.data
mesh.calc_loop_triangles()
uv_layer = mesh.uv_layers.active

vertices = []
indices = []
vertex_map = {}

for triangle in mesh.loop_triangles:
	for loop_index in triangle.loops:
		loop = mesh.loops[loop_index]

		pos = mesh.vertices[loop.vertex_index].co
		norm = loop.normal
		uv = uv_layer.data[loop_index].uv if uv_layer else (0.0, 0.0)

		px, py, pz = pos.x, pos.z, -pos.y
		nx, ny, nz = norm.x, norm.z, -norm.y
		key = (
			px, py, pz,
			nx, ny, nz,
			uv.x, uv.y
		)
		index = vertex_map.get(key)


		if index is None:
			index = len(vertices)
			vertex_map[key] = index
			vertices.append(key)

		indices.append(index)

HEADER_FORMAT = "<IIII"
HEADER_SIZE = struct.calcsize(HEADER_FORMAT)

f = open("tmp/cube.bin", "wb")
f.write(bytes(HEADER_SIZE))

vert_off = f.tell()
for vert in vertices:
	f.write(struct.pack("<8f", *vert))

index_off = f.tell()
for index in indices:
	f.write(struct.pack("<I", index))
	
f.seek(0)

f.write(struct.pack(HEADER_FORMAT, len(vertices), vert_off, len(indices), index_off))

print("Exported", len(vertices), "vertices")
print("Exported", len(indices), "indices")

for material in mesh.materials:
	if not material or not material.node_tree: continue
	for node in material.node_tree.nodes:
		if node.type == 'TEX_IMAGE' and node.image:
			image = node.image
			filepath = "tmp/" + image.name + ".png"
			image.file_format = 'PNG'
			image.save(filepath=filepath)
			print("Texture:", image.name)
			print("Size:", image.size[:])
			print("Saved texture:", filepath)


	# for node in material.node_tree.nodes:
	# 	if node.type == 'TEX_IMAGE':
	# 		image = node.image

	# 		if image:
	# 			print("Texture:", image.name)
	# 			print("Size:", image.size[:])
