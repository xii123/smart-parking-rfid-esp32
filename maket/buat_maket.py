# Model 3D maket Smart Parking (satuan: 1 unit = 1 cm).
# Jalankan: blender --background --python maket/buat_maket.py
import math
import os
import bpy
from mathutils import Vector

OUT = os.path.dirname(os.path.abspath(__file__))
W, D, H, T = 55.0, 30.0, 5.0, 0.4          # lebar, dalam, tinggi rongga, tebal kardus
TOP = H + T                                # permukaan atas
STIK = (11.4, 1.0, 0.2)                    # stik es krim standar
SLOT_X = [17.0, 24.0, 31.0, 38.0]          # titik tengah slot (lebar 7)
SLOT_Y = 22.5                              # titik tengah slot (panjang 11)

bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
upper = []   # objek di atas tutup, diangkat pada tampilan urai


def mat(name, rgb, rough=0.8, emit=0.0, metal=0.0):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    b = m.node_tree.nodes["Principled BSDF"]
    lin = [c ** 2.2 for c in rgb]
    b.inputs["Base Color"].default_value = (*lin, 1)
    b.inputs["Roughness"].default_value = rough
    b.inputs["Metallic"].default_value = metal
    if emit:
        b.inputs["Emission Color"].default_value = (*lin, 1)
        b.inputs["Emission Strength"].default_value = emit
    return m


KARDUS = mat("kardus", (0.72, 0.55, 0.36))
KARDUS2 = mat("kardus_tepi", (0.60, 0.44, 0.27))
STIKM = mat("stik", (0.93, 0.80, 0.56), 0.65)
ASPAL = mat("aspal", (0.24, 0.25, 0.27))
PUTIH = mat("putih", (0.95, 0.95, 0.93))
HITAM = mat("hitam", (0.06, 0.06, 0.07), 0.5)
MERAH = mat("cat_merah", (0.82, 0.14, 0.12), 0.45)
BIRU = mat("servo_biru", (0.10, 0.35, 0.80), 0.35)
PCB_B = mat("pcb_biru", (0.05, 0.22, 0.55), 0.4)
PCB_H = mat("pcb_hijau", (0.05, 0.35, 0.20), 0.4)
LOGAM = mat("logam", (0.75, 0.76, 0.78), 0.3, metal=0.9)
LED_H = mat("led_hijau", (0.1, 1.0, 0.25), 0.2, emit=2.5)
LED_M = mat("led_merah", (1.0, 0.08, 0.05), 0.2, emit=2.5)
LED_H0 = mat("led_hijau_mati", (0.10, 0.35, 0.15), 0.2)
LED_M0 = mat("led_merah_mati", (0.40, 0.08, 0.08), 0.2)
MOBIL1 = mat("mobil_kuning", (0.98, 0.72, 0.05), 0.25)
MOBIL2 = mat("mobil_biru", (0.10, 0.45, 0.85), 0.25)
MOBIL3 = mat("mobil_merah", (0.85, 0.12, 0.10), 0.25)
KACA = mat("kaca", (0.15, 0.22, 0.30), 0.08)
KABEL = [mat("kabel%d" % i, c, 0.45) for i, c in enumerate(
    [(0.85, 0.1, 0.1), (0.1, 0.1, 0.1), (0.95, 0.75, 0.05), (0.1, 0.6, 0.2), (0.15, 0.3, 0.8)])]


def link(o, m, up):
    if m:
        o.data.materials.clear()
        o.data.materials.append(m)
    if up:
        upper.append(o)
    return o


def box(name, size, loc, m, up=True, rot=(0, 0, 0), bevel=0.06):
    bpy.ops.mesh.primitive_cube_add(size=1, location=loc)
    o = bpy.context.object
    o.name = name
    o.scale = size
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    o.rotation_euler = rot
    if bevel:
        b = o.modifiers.new("b", "BEVEL")
        b.width = min(bevel, min(size) * 0.3)
        b.segments = 2
    return link(o, m, up)


def cyl(name, r, h, loc, m, up=True, rot=(0, 0, 0)):
    bpy.ops.mesh.primitive_cylinder_add(radius=r, depth=h, location=loc, vertices=40, rotation=rot)
    o = bpy.context.object
    o.name = name
    return link(o, m, up)


def ball(name, r, loc, m, up=True):
    bpy.ops.mesh.primitive_uv_sphere_add(radius=r, location=loc)
    o = bpy.context.object
    o.name = name
    bpy.ops.object.shade_smooth()
    return link(o, m, up)


def stik(name, loc, rot=(0, 0, 0), length=STIK[0], m=STIKM, up=True):
    """Stik es krim: panjang di sumbu X lokal, ujung membulat."""
    r, t = STIK[1] / 2, STIK[2]
    n = 10
    pts = []
    for i in range(n + 1):
        a = -math.pi / 2 + math.pi * i / n
        pts.append((length / 2 - r + r * math.cos(a), r * math.sin(a)))
    for i in range(n + 1):
        a = math.pi / 2 + math.pi * i / n
        pts.append((-length / 2 + r + r * math.cos(a), r * math.sin(a)))
    k = len(pts)
    verts = [(x, y, z) for z in (-t / 2, t / 2) for x, y in pts]
    faces = [list(range(k))[::-1], [i + k for i in range(k)]]
    faces += [[i, (i + 1) % k, (i + 1) % k + k, i + k] for i in range(k)]
    me = bpy.data.meshes.new(name)
    me.from_pydata(verts, [], faces)
    o = bpy.data.objects.new(name, me)
    scene.collection.objects.link(o)
    o.location = loc
    o.rotation_euler = rot
    return link(o, m, up)


def text(body, loc, size, m=PUTIH, up=True, rot=(0, 0, 0)):
    c = bpy.data.curves.new(body, "FONT")
    c.body = body
    c.size = size
    c.align_x = c.align_y = "CENTER"
    c.extrude = 0.03
    c.offset = size * 0.015
    o = bpy.data.objects.new(body, c)
    scene.collection.objects.link(o)
    o.location = loc
    o.rotation_euler = rot
    return link(o, m, up)


def wire(pts, m, up=False, r=0.09):
    c = bpy.data.curves.new("kabel", "CURVE")
    c.dimensions = "3D"
    c.bevel_depth = r
    s = c.splines.new("BEZIER")
    s.bezier_points.add(len(pts) - 1)
    for p, co in zip(s.bezier_points, pts):
        p.co = co
        p.handle_left_type = p.handle_right_type = "AUTO"
    o = bpy.data.objects.new("kabel", c)
    scene.collection.objects.link(o)
    return link(o, m, up)


# ---------- Kotak kardus (alas + rongga elektronik) ----------
box("dasar", (W, D, T), (W / 2, D / 2, T / 2), KARDUS2, up=False)
for name, size, loc in [("dinding_kiri", (T, D, H - T), (T / 2, D / 2, (H + T) / 2)),
                        ("dinding_kanan", (T, D, H - T), (W - T / 2, D / 2, (H + T) / 2)),
                        ("dinding_depan", (W - 2 * T, T, H - T), (W / 2, T / 2, (H + T) / 2))]:
    box(name, size, loc, KARDUS, up=False)
# sisi belakang: pintu servis (tertutup; dibuka di tampilan urai)
pintu = box("pintu_servis", (W - 2 * T, T, H - T), (W / 2, D - T / 2, (H + T) / 2), KARDUS, up=False)

tutup = box("tutup_atas", (W, D, T), (W / 2, D / 2, H + T / 2), KARDUS, bevel=0)
for x in SLOT_X:  # lubang intip TCRT5000
    cut = box("lubang", (1.3, 1.0, 2), (x, SLOT_Y, H + T / 2), None, up=False, bevel=0)
    mod = tutup.modifiers.new("lubang", "BOOLEAN")
    mod.operation = "DIFFERENCE"
    mod.object = cut
    cut.hide_render = cut.hide_viewport = True

# ---------- Jalan dan slot ----------
box("jalan", (W - 1, 12, 0.08), (W / 2, 11, TOP + 0.04), ASPAL, bevel=0)
x = 2.0
while x < W - 2:
    box("marka", (2.0, 0.3, 0.04), (x + 1, 11, TOP + 0.1), PUTIH, bevel=0)
    x += 4
for i in range(5):  # pembatas slot dari stik es krim
    stik("pembatas%d" % i, (13.5 + 7 * i, SLOT_Y, TOP + 0.1), rot=(0, 0, math.pi / 2), length=11)
for i, x in enumerate(SLOT_X):
    text("P%d" % (i + 1), (x, 18.6, TOP + 0.06), 1.8)
    # kepala TCRT5000 rata dengan permukaan
    box("tcrt_kepala", (1.02, 0.6, 0.7), (x, SLOT_Y, TOP - 0.36), HITAM, up=False, bevel=0.03)
    cyl("tcrt_tx", 0.17, 0.05, (x - 0.24, SLOT_Y, TOP + 0.0), mat("tx%d" % i, (0.55, 0.65, 0.9), 0.1), up=False)
    cyl("tcrt_rx", 0.17, 0.05, (x + 0.24, SLOT_Y, TOP + 0.0), HITAM, up=False)

# ---------- Tiang LED dari stik es krim ----------
OCC = [True, False, True, False]
for i, x in enumerate(SLOT_X):
    y = 28.8
    box("kaki_tiang", (2.0, 1.4, 0.8), (x, y, TOP + 0.4), KARDUS2)
    stik("tiang%d" % i, (x, y, TOP + 3.9), rot=(math.pi / 2, -math.pi / 2, 0), length=7)
    box("kepala_led", (2.6, 0.5, 1.5), (x, y - 0.2, TOP + 7.3), KARDUS2)
    for dx, on, a, b in [(-0.6, not OCC[i], LED_H, LED_H0), (0.6, OCC[i], LED_M, LED_M0)]:
        cyl("badan_led", 0.3, 0.45, (x + dx, y - 0.65, TOP + 7.3), a if on else b, rot=(math.pi / 2, 0, 0))
        ball("led", 0.3, (x + dx, y - 0.88, TOP + 7.3), a if on else b)
    wire([(x - 0.15, y + 0.2, TOP + 6.8), (x - 0.15, y + 0.2, TOP + 3), (x, y + 0.6, TOP)], KABEL[3], up=True, r=0.06)
    wire([(x + 0.15, y + 0.2, TOP + 6.8), (x + 0.15, y + 0.2, TOP + 3), (x, y + 0.6, TOP)], KABEL[0], up=True, r=0.06)


# ---------- Palang: servo SG90 + stik es krim ----------
def gate(x, angle, label):
    y = 17.6
    box("dudukan_servo", (2.6, 2.0, 1.4), (x, y, TOP + 0.7), KARDUS2)
    box("servo", (1.2, 2.3, 2.2), (x, y, TOP + 2.5), BIRU, bevel=0.12)
    box("servo_telinga", (1.2, 3.2, 0.25), (x, y, TOP + 2.9), BIRU)
    cyl("poros", 0.35, 0.8, (x - 0.9, y - 0.5, TOP + 3.0), PUTIH, rot=(0, math.pi / 2, 0))
    pivot = Vector((x - 1.35, y - 0.5, TOP + 3.0))
    a = math.radians(angle)
    d = Vector((0, -math.cos(a), math.sin(a)))  # arah lengan
    length, rot = STIK[0], (-a, 0, -math.pi / 2)

    def at(s):
        return pivot + d * s

    arm_rot = (0, -a, -math.pi / 2)
    o = stik("palang_" + label, at(length / 2 - 0.8), length=length)
    # sumbu lokal X = arah lengan, lebar stik menghadap samping jalan
    o.rotation_euler = d.to_track_quat("X", "Y").to_euler()
    o.rotation_euler.rotate_axis("X", math.pi / 2)
    for s in (2.6, 5.4, 8.2):  # belang merah
        band = box("belang", (1.2, 1.02, 0.23), at(s), MERAH, bevel=0)
        band.rotation_euler = o.rotation_euler
    cyl("sekrup", 0.2, 0.15, pivot + Vector((-0.15, 0, 0)), LOGAM, rot=(0, math.pi / 2, 0))


gate(11.0, 72, "masuk")   # terbuka
gate(44.0, 0, "keluar")   # tertutup

# ---------- RC522 (sebelum palang masuk) ----------
box("meja_rfid", (6.4, 4.4, 2.2), (6, 2.8, TOP + 1.1), KARDUS2)
box("rc522", (6.0, 4.0, 0.16), (6, 2.8, TOP + 2.3), PCB_B)
for k in range(3):
    s = 1.0 - k * 0.22
    for size, loc in [((3.0 * s, 0.1, 0.02), (6.5, 2.8 + 1.4 * s)), ((3.0 * s, 0.1, 0.02), (6.5, 2.8 - 1.4 * s)),
                      ((0.1, 2.8 * s, 0.02), (6.5 - 1.5 * s, 2.8)), ((0.1, 2.8 * s, 0.02), (6.5 + 1.5 * s, 2.8))]:
        box("antena", size, (*loc, TOP + 2.39), LOGAM, bevel=0)
box("chip", (0.9, 0.9, 0.2), (4.0, 2.8, TOP + 2.45), HITAM)
box("kartu", (4.3, 2.7, 0.1), (7.2, 3.4, TOP + 4.6), PUTIH, rot=(math.radians(14), math.radians(-10), 0.25))
text("RFID", (7.2, 3.4, TOP + 4.72), 0.9, MERAH, rot=(math.radians(14), math.radians(-10), 0.25))

# ---------- FC-51 (sebelum palang keluar) ----------
box("tiang_fc51", (3.4, 1.0, 0.9), (40.3, 3.4, TOP + 0.45), KARDUS2)
box("fc51", (3.2, 1.6, 0.16), (40.3, 3.6, TOP + 1.0), PCB_H)
for dx, m in [(-0.55, PUTIH), (0.55, HITAM)]:
    cyl("fc51_led", 0.27, 0.8, (40.3 + dx, 4.7, TOP + 1.35), m, rot=(math.pi / 2, 0, 0))
box("trimpot", (0.7, 0.7, 0.5), (40.3, 3.2, TOP + 1.3), BIRU)

# ---------- Papan nama (stik es krim) ----------
for x, label in [(11.0, "MASUK"), (47.5, "KELUAR")]:
    for dx in (-2.2, 2.2):
        stik("kaki_papan", (x + dx, 1.4, TOP + 1.6), rot=(math.pi / 2, -math.pi / 2, 0), length=3.2)
    for k in range(2):
        stik("papan", (x, 1.25, TOP + 2.5 + k * 1.02), rot=(math.pi / 2, 0, 0), length=7)
    text(label, (x, 1.1, TOP + 3.0), 1.45, HITAM, rot=(math.pi / 2, 0, 0))
# pagar belakang dan samping
for k in range(int((W - 2) // 3.2) + 1):
    stik("pagar", (1.3 + k * 3.28, D - 0.3, TOP + 1.3), rot=(math.pi / 2, -math.pi / 2, 0), length=2.6)
stik_len = (W - 1) / 5
for k in range(5):
    stik("rel", (0.5 + stik_len * (k + 0.5), D - 0.45, TOP + 1.7), rot=(math.pi / 2, 0, 0), length=stik_len)
text("SMART PARKING", (27.5, 0, H / 2 + 0.2), 2.6, HITAM, up=False, rot=(math.pi / 2, 0, 0))
for o in scene.collection.objects:
    if o.name == "SMART PARKING":
        o.location.y = -0.05


# ---------- Mobil mainan ----------
def car(x, y, m, heading):
    c, s = math.cos(heading), math.sin(heading)

    def p(lx, ly, lz):
        return (x + lx * c - ly * s, y + lx * s + ly * c, TOP + lz)

    r = (0, 0, heading)
    box("bodi", (7.5, 3.0, 1.1), p(0, 0, 1.1), m, rot=r, bevel=0.45)
    box("kabin", (3.9, 2.7, 1.1), p(-0.5, 0, 2.1), m, rot=r, bevel=0.5)
    box("jendela", (3.2, 2.76, 0.6), p(-0.5, 0, 2.2), KACA, rot=r, bevel=0.2)
    box("kaca_depan", (3.96, 2.2, 0.6), p(-0.5, 0, 2.2), KACA, rot=r, bevel=0.2)
    for lx in (-2.4, 2.4):
        for ly in (-1.5, 1.5):
            cyl("roda", 0.7, 0.5, p(lx, ly, 0.75), HITAM, rot=(math.pi / 2, 0, heading))
            cyl("velg", 0.3, 0.54, p(lx, ly, 0.75), LOGAM, rot=(math.pi / 2, 0, heading))
    for ly in (-0.9, 0.9):
        box("lampu", (0.1, 0.55, 0.3), p(3.76, ly, 1.25), PUTIH, rot=r)


car(SLOT_X[0], 23.0, MOBIL2, math.pi / 2)
car(SLOT_X[2], 23.0, MOBIL3, math.pi / 2)
car(6.0, 9.0, MOBIL1, 0)

# ---------- Elektronik di dalam rongga ----------
for i, x in enumerate(SLOT_X):
    box("tcrt_pcb", (1.4, 3.2, 0.16), (x, SLOT_Y - 1.0, TOP - 0.8), PCB_B, up=False)
    box("tcrt_trimpot", (0.7, 0.7, 0.5), (x, SLOT_Y - 1.6, TOP - 1.1), BIRU, up=False)


def breadboard(x, y):
    box("breadboard", (16.5, 5.5, 0.9), (x, y, T + 0.45), PUTIH, up=False, bevel=0.2)
    box("celah", (15.5, 0.35, 0.05), (x, y, T + 0.93), ASPAL, up=False, bevel=0)
    for dy, m in [(2.4, KABEL[0]), (-2.4, KABEL[4])]:
        box("rail", (15.5, 0.15, 0.05), (x, y + dy, T + 0.93), m, up=False, bevel=0)


breadboard(20, 10)
breadboard(37, 10)
box("esp32", (5.2, 2.8, 0.2), (16, 10, T + 1.6), HITAM, up=False)
box("esp_modul", (1.8, 2.0, 0.35), (17.4, 10, T + 1.85), LOGAM, up=False)
box("esp_usb", (0.8, 0.9, 0.35), (13.6, 10, T + 1.85), LOGAM, up=False)
box("ic595", (2.0, 0.8, 0.45), (25, 10, T + 1.2), HITAM, up=False)
cyl("elko", 0.65, 1.6, (34, 10, T + 1.7), HITAM, up=False)
cyl("buzzer", 0.65, 0.9, (40, 10, T + 1.35), HITAM, up=False)
box("dc_jack", (2.0, 2.0, 1.4), (W - 2.2, 8, T + 0.7), HITAM, up=False)
for i, x in enumerate(SLOT_X):
    wire([(x, SLOT_Y - 2.6, TOP - 0.9), (x - 2, 17, T + 1.4), (16 + i * 0.6, 11.4, T + 1.7)], KABEL[(i + 2) % 5])
    wire([(x, 28.8, H - 0.2), (x - 1, 19, T + 0.6), (25 + i * 0.4, 10.4, T + 1.3)], KABEL[i % 2])
wire([(6, 4, H - 0.2), (9, 7, T + 1), (14.5, 9, T + 1.7)], KABEL[3])
wire([(11, 17.6, H - 0.2), (13, 14, T + 1), (18, 11.3, T + 1.7)], KABEL[2])
wire([(44, 17.6, H - 0.2), (38, 15, T + 0.8), (18.5, 11.3, T + 1.7)], KABEL[2])
wire([(40.3, 3.4, H - 0.2), (32, 6, T + 0.8), (18.5, 8.7, T + 1.7)], KABEL[4])
wire([(W - 3, 8, T + 1), (48, 12, T + 0.6), (35, 12.3, T + 1)], KABEL[0], r=0.14)

# ---------- Meja, cahaya, kamera ----------
box("meja", (400, 400, 1), (W / 2, D / 2, -0.52), mat("meja", (0.86, 0.87, 0.89), 0.9), up=False, bevel=0)
world = bpy.data.worlds.new("w")
scene.world = world
world.use_nodes = True
bg = world.node_tree.nodes["Background"]
bg.inputs["Color"].default_value = (0.75, 0.8, 0.9, 1)
bg.inputs["Strength"].default_value = 0.55
sun = bpy.data.lights.new("sun", "SUN")
sun.energy, sun.angle = 2.2, math.radians(12)
so = bpy.data.objects.new("sun", sun)
scene.collection.objects.link(so)
so.rotation_euler = (math.radians(42), math.radians(-28), 0)

cam = bpy.data.cameras.new("cam")
co = bpy.data.objects.new("cam", cam)
scene.collection.objects.link(co)
scene.camera = co

scene.render.engine = "BLENDER_EEVEE"
scene.eevee.taa_render_samples = 64
scene.view_settings.view_transform = "Standard"
scene.render.resolution_x, scene.render.resolution_y = 1800, 1200


def shot(name, pos, target, lens=55, ortho=None):
    cam.type = "ORTHO" if ortho else "PERSP"
    cam.lens = lens
    if ortho:
        cam.ortho_scale = ortho
    co.location = pos
    co.rotation_euler = (Vector(target) - Vector(pos)).to_track_quat("-Z", "Y").to_euler()
    scene.render.filepath = os.path.join(OUT, name + ".png")
    bpy.ops.render.render(write_still=True)


shot("1_perspektif", (-16, -52, 52), (27, 14, 4), lens=55)
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, "maket.blend"))
bpy.ops.export_scene.gltf(filepath=os.path.join(OUT, "maket.glb"), export_apply=True)

# ---------- Tampak atas dengan ukuran ----------
extra = []
before = set(scene.collection.objects)
UK = mat("ukuran", (0.05, 0.05, 0.08), 1)
box("u_lebar", (W, 0.15, 0.1), (W / 2, -2, TOP), UK, up=False, bevel=0)
box("u_dalam", (0.15, D, 0.1), (-2, D / 2, TOP), UK, up=False, bevel=0)
for x in (0, W):
    box("u_t", (0.15, 1.4, 0.1), (x, -2, TOP), UK, up=False, bevel=0)
for y in (0, D):
    box("u_t", (1.4, 0.15, 0.1), (-2, y, TOP), UK, up=False, bevel=0)
text("55 cm", (W / 2, -3.6, TOP), 2.0, UK, up=False)
text("30 cm", (-3.6, D / 2, TOP), 2.0, UK, up=False, rot=(0, 0, math.pi / 2))
text("tiap slot 7 x 11 cm", (27.5, 32.2, TOP), 1.7, UK, up=False)
text("RC522", (11.6, 3.5, TOP + 0.3), 1.3, UK, up=False)
text("FC-51", (35.8, 3.5, TOP + 0.3), 1.3, UK, up=False)
text("jalan 12 cm", (27.5, 7.0, TOP + 0.3), 1.4, PUTIH, up=False)
extra = set(scene.collection.objects) - before
for o in extra:
    o.visible_shadow = False
shot("2_tampak_atas", (26.5, 14.5, 120), (26.5, 14.501, 0), ortho=66)
for o in extra:
    o.hide_render = True

# ---------- Tampilan urai: tutup diangkat ----------
for o in upper:
    o.location.z += 17
pintu.rotation_euler.x = math.radians(-90)
pintu.location = (W / 2, D + 2.2, T / 2 + 0.1)
shot("3_isi_dalam", (-22, -66, 66), (27, 15, 11), lens=55)
