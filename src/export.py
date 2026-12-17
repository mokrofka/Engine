import bpy
import struct

from dataclasses import dataclass
mesh_dir = "/home/Mok/dev/Engine/assets/models/"
image_dir = "/home/Mok/dev/Engine/assets/textures/"

@dataclass
class V2:
	x: float
	y: float

@dataclass
class V3:
	x: float
	y: float
	z: float

@dataclass
class Vertex:
	pos: V3
	norm: V3
	uv: V2
	
HEADER_FORMAT = "<6I"
HEADER_SIZE = struct.calcsize(HEADER_FORMAT)

def make_mesh(obj):
	mesh =	obj.data
	mesh.calc_loop_triangles()
	uv_layer = mesh.uv_layers.active

	vertices = []
	indices = []
	vertex_map = {}

	# print("Vertices:", len(mesh.vertices))
	# print("Loops:", len(mesh.loops))
	# print("Triangles:", len(mesh.loop_triangles))
	# print("UV layers:", len(mesh.uv_layers))
	# if uv_layer:
	# print("Active UV:", uv_layer.name)
	# print("UV data:", len(uv_layer.data))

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
	return vertices, indices

def export_mesh():
	obj = bpy.context.active_object
	if obj is None or obj.type != 'MESH':
		raise RuntimeError("Select a mesh object first")
	vertices, indices = make_mesh(obj)
	obj = bpy.context.active_object
	f = open(mesh_dir + "tmp/" + obj.name + ".bin", "wb")
	f.write(bytes(HEADER_SIZE))
	vert_off = f.tell()
	for vert in vertices:
		f.write(struct.pack("<8f", *vert))
	index_off = f.tell()
	for index in indices:
		f.write(struct.pack("<I", index))
	f.seek(0)
	f.write(struct.pack(HEADER_FORMAT, len(vertices), vert_off, len(indices), index_off, 0, 0))
	print("Exported", len(vertices), "vertices")
	print("Exported", len(indices), "indices")
	
def export_image():
	obj = bpy.context.active_object
	if obj is None or obj.type != 'MESH':
		raise RuntimeError("Select a mesh object first")
	mesh =	obj.data
	for material in mesh.materials:
		if not material or not material.node_tree: continue
		for node in material.node_tree.nodes:
			if node.type == 'TEX_IMAGE' and node.image:
				image = node.image
				filepath = image_dir + "tmp/" + image.name + ".png"
				image.file_format = 'PNG'
				image.save(filepath=filepath)
				print("Texture:", image.name)
				print("Size:", image.size[:])
				print("Saved texture:", filepath)

def export_mesh_and_image():
	obj = bpy.context.active_object
	if obj is None or obj.type != 'MESH':
		raise RuntimeError("Select a mesh object first")
	vertices, indices = make_mesh(obj)
	f = open(mesh_dir + "tmp/cube.bin", "wb")
	f.write(bytes(HEADER_SIZE))
	vert_off = f.tell()
	for vert in vertices:
		f.write(struct.pack("<8f", *vert))
	index_off = f.tell()
	for index in indices:
		f.write(struct.pack("<I", index))
		
	mesh =	obj.data
	image = None
	for material in mesh.materials:
		if not material or not material.node_tree: continue
		for node in material.node_tree.nodes:
			if node.type == 'TEX_IMAGE' and node.image:
				image = node.image

	image_size = 0
	image_off = 0
	if image:
		filepath = image_dir + "tmp/" + image.name + ".png"
		image.file_format = 'PNG'
		image.save(filepath=filepath)
		image_f = open(filepath, "rb")
		image_data = image_f.read()
		image_off = f.tell()
		image_size = len(image_data)
		f.write(image_data)

	f.seek(0)
	f.write(struct.pack(HEADER_FORMAT, len(vertices), vert_off, len(indices), index_off, image_size, image_off))

	print("Exported", len(vertices), "vertices")
	print("Exported", len(indices), "indices")
	print("Exported image size", image_size)
	
# def export_meshes()
# 	meshes = []
# 	for obj in bpy

class MY_OT_ExportMesh(bpy.types.Operator):
	bl_idname = "my.export_mesh"
	bl_label = "export mesh"
	def execute(self, ctx):
		export_mesh()
		print("export mesh")
		return {'FINISHED'}

class MY_OT_ExportImage(bpy.types.Operator):
	bl_idname = "my.export_image"
	bl_label = "export texture"
	def execute(self, context):
		export_image()
		print("export texture!")
		return {'FINISHED'}
		
class MY_OT_ExportMeshAndImage(bpy.types.Operator):
	bl_idname = "my.export_mesh_and_image"
	bl_label = "export mesh and image"
	def execute(self, context):
		export_mesh_and_image()
		print("export mesh and texture")
		return {'FINISHED'}

class MY_PT_hello(bpy.types.Panel):
	bl_label = "My Panel"
	bl_idname = "MY_PT_hello"
	bl_space_type = 'VIEW_3D'
	bl_region_type = 'UI'
	bl_category = "My Tools"
	def draw(self, context):
		self.layout.operator("my.export_mesh")
		self.layout.operator("my.export_image")
		self.layout.operator("my.export_mesh_and_image")
	
classes = (
	MY_OT_ExportMesh,
	MY_OT_ExportImage,
	MY_OT_ExportMeshAndImage,
	MY_PT_hello,
)

def register():
	unregister()
	for cls in classes:
		bpy.utils.register_class(cls)

def unregister():
	for cls in reversed(classes):
		try: bpy.utils.unregister_class(cls)
		except RuntimeError: pass


register()
