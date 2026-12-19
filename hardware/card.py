"""Blob ID card: the case, the electronics and the full 3D assembly (CadQuery).

Run:  pip install cadquery
      python hardware/card.py

Writes hardware/stl (print these), hardware/step and the renders in docs/images.
Units are mm. Everything is written as you see it from the front: x = right,
y = up, both measured from the bottom left corner of the perfboard, and
z = depth (0 is the front face). That is a left-handed system, so place()
mirrors every part once before it is exported.
Measure your own modules before printing, sellers vary a little.
"""
import os
import cadquery as cq

HERE = os.path.dirname(os.path.abspath(__file__))
IMAGES = os.path.join(HERE, "..", "docs", "images")

# ---------------- measurements you may need to change ----------------
BOARD = (80.0, 60.0, 1.6)            # perfboard
BOARD_HOLE = 2.5                     # its corner holes, distance from both edges
GRID = (5.71, 3.33, 2.54)            # first hole x, first hole y, spacing (28 x 22 holes)
TFT = (31.5, 39.0)                   # 1.69" module
TFT_WINDOW = (28.4, 33.0)            # the picture is 27.97 x 32.63
TFT_DY = 0.0                         # picture centre compared to the module centre
OLED = (27.3, 27.8)                  # 0.96" module
OLED_WINDOW = (23.0, 12.0)           # the picture is 21.74 x 10.86
OLED_DY = 1.0
XIAO = (21.0, 17.8, 1.2)
MPU = (16.0, 21.0, 1.2)
BATTERY = (30.0, 41.0, 5.0)          # 503040 cell including its small protection board
NAME = "SAIKRISH"                    # cut into the front, "" for none
BUTTON_H = 9.0                       # 6x6 button, total height
WALL, GAP, RADIUS = 1.6, 0.4, 5.0    # case wall, space around the board, corner radius
INNER = 1.2                          # inside corners, small so the square board fits


def hole(col, row):
    """Centre of a perfboard hole, counted from the bottom left (front view)."""
    return GRID[0] + GRID[2] * col, GRID[1] + GRID[2] * row


# ---------------- depths ----------------
FRONT_Z = 7.5                        # front of the perfboard
BACK_Z = FRONT_Z + BOARD[2]          # back of the perfboard
LID_Z = 16.5                         # inside of the back cover
DEPTH = LID_Z + WALL
PIN_GAP = 2.5                        # black plastic of the pin headers

# ---------------- layout ----------------
X0, X1 = -GAP - WALL, BOARD[0] + GAP + WALL
Y0, Y1 = -GAP - WALL, BOARD[1] + GAP + WALL
TFT_PINS = [hole(c, 17) for c in range(1, 9)]
OLED_PINS = [hole(c, 17) for c in range(15, 19)]
TFT_C = (hole(4.5, 0)[0], hole(0, 17)[1] + 1.8 - TFT[1] / 2)
OLED_C = (hole(16.5, 0)[0], hole(0, 17)[1] + 1.7 - OLED[1] / 2)
BUTTONS = {"PAGE": hole(13.5, 4), "POKE": hole(17.5, 4)}
XIAO_C = hole(24, 4)                 # on the back, USB towards the right edge
XIAO_PINS = [hole(c, r) for r in (1, 7) for c in range(21, 28)]
MPU_PINS = [hole(27, r) for r in range(12, 20)]      # on the back
MPU_C = (hole(27, 0)[0] + 1.3 - MPU[0] / 2, hole(0, 15.5)[1])
BAT_C = (20.1, 23.6)                 # on the back, behind the big screen
SWITCH_C = hole(15, 20)              # on the back, above the small screen
SWITCH_PINS = [hole(c, 20) for c in (14, 15, 16)]
POSTS = [(x, y) for x in (BOARD_HOLE, BOARD[0] - BOARD_HOLE) for y in (BOARD_HOLE, BOARD[1] - BOARD_HOLE)]
EMBLEM = (70.0, 14.0)


def box(x0, x1, y0, y1, z0, z1):
    return cq.Workplane("XY").box(x1 - x0, y1 - y0, z1 - z0, centered=False).translate((x0, y0, z0))


def slab(c, size, z0, z1):
    return box(c[0] - size[0] / 2, c[0] + size[0] / 2, c[1] - size[1] / 2, c[1] + size[1] / 2, z0, z1)


def cyl(p, r, z0, z1):
    return cq.Workplane("XY").circle(r).extrude(z1 - z0).translate((p[0], p[1], z0))


def place(s):
    return s.mirror("YZ").translate((BOARD[0], 0, 0))


def window(c, size, r):
    """Opening with sloped edges so you can see the screen from the side."""
    outer = cq.Sketch().rect(size[0] + 2, size[1] + 2).vertices().fillet(r + 1)
    inner = cq.Sketch().rect(*size).vertices().fillet(r)
    slope = cq.Workplane("XY", origin=(c[0], c[1], -0.01)).placeSketch(outer, inner.moved(cq.Location(cq.Vector(0, 0, 1.0)))).loft()
    return slope.union(slab(c, size, 0.5, WALL + 1).edges("|Z").fillet(r))


def usb_cut():
    # big enough for the plastic end of the cable to go in
    y, z = XIAO_C[1], BACK_Z + PIN_GAP + XIAO[2] + 1.6
    return box(78.4, X1 + 1, y - 6.4, y + 6.4, z - 3.7, DEPTH + 1)


def front():
    s = box(X0, X1, Y0, Y1, 0, LID_Z).edges("|Z").fillet(RADIUS)
    tab = box(28, 52, Y1 - 6, Y1 + 8, 0, 5).edges("|Z").fillet(3)
    s = s.union(tab)
    s = s.faces("<Z").edges().chamfer(0.6)
    s = s.cut(box(X0 + WALL, X1 - WALL, Y0 + WALL, Y1 - WALL, WALL, LID_Z + 1).edges("|Z").fillet(INNER))
    s = s.cut(box(33, 47, Y1 + 2.2, Y1 + 5.8, -1, 6).edges("|Z").fillet(1.7))     # lanyard slot
    for p in POSTS:
        s = s.union(cyl(p, 2.5, WALL - 0.5, FRONT_Z)).cut(cyl(p, 0.8, 2.2, FRONT_Z + 1))
    s = s.cut(window((TFT_C[0], TFT_C[1] + TFT_DY), TFT_WINDOW, 4.0))
    s = s.cut(window((OLED_C[0], OLED_C[1] + OLED_DY), OLED_WINDOW, 0.8))
    for name, p in BUTTONS.items():
        s = s.cut(cyl(p, 2.1, -1, WALL + 1))
        s = s.cut(cq.Workplane("XY").text(name, 2.6, 0.5, font="Arial", kind="bold").translate((p[0], p[1] - 4.8, -0.01)))
    if NAME:
        s = s.cut(cq.Workplane("XY").text(NAME, 7, 0.5, font="Arial", kind="bold").translate((40, 53.5, -0.01)))
    # Blob's face, cut 0.5 mm deep
    ex, ey = EMBLEM
    ring = cyl(EMBLEM, 6.6, -0.01, 0.5).cut(cyl(EMBLEM, 5.8, -1, 1))
    eyes = box(ex - 2.9, ex - 1.5, ey - 0.4, ey + 2.2, -0.01, 0.5).union(box(ex + 1.5, ex + 2.9, ey - 0.4, ey + 2.2, -0.01, 0.5))
    mouth = cyl((ex, ey - 1.2), 2.0, -0.01, 0.5).cut(cyl((ex, ey - 1.2), 1.3, -1, 1)).cut(box(ex - 3, ex + 3, ey - 1.2, ey + 3, -1, 1))
    s = s.cut(ring).cut(eyes).cut(mouth)
    return s.cut(usb_cut())


def back():
    s = box(X0, X1, Y0, Y1, LID_Z, DEPTH).edges("|Z").fillet(RADIUS).faces(">Z").edges().chamfer(0.6)
    # a thin rim keeps the cover in line with the front
    rim = box(X0 + WALL + 0.15, X1 - WALL - 0.15, Y0 + WALL + 0.15, Y1 - WALL - 0.15, LID_Z - 1.2, LID_Z + 0.2).edges("|Z").fillet(INNER)
    s = s.union(rim.cut(box(1.0, 79.0, 1.0, 59.0, LID_Z - 2, LID_Z + 1).edges("|Z").fillet(2)))
    for p in POSTS:      # posts press on the board, so four screws hold everything
        s = s.union(cyl(p, 2.4, BACK_Z, LID_Z + 0.5)).cut(cyl(p, 1.15, BACK_Z - 1, DEPTH + 1)).cut(cyl(p, 2.1, DEPTH - 1.2, DEPTH + 1))
    s = s.cut(slab(SWITCH_C, (8.0, 4.4), LID_Z - 2, DEPTH + 1).edges("|Z").fillet(1.2))
    return s.cut(usb_cut())


# ---------------- simplified electronics, typical sizes ----------------
def pins(points, z0, z1, size=0.64):
    s = None
    for x, y in points:
        p = slab((x, y), (size, size), z0, z1)
        s = p if s is None else s.add(p)
    return s


def drill(s, points, z0, z1, r=0.5):
    return s.cut(cq.Workplane("XY", origin=(0, 0, z0)).pushPoints(points).circle(r).extrude(z1 - z0))


def electronics():
    """(name, shape, colour) for every part, already in place."""
    parts = []
    add = lambda n, s, c: parts.append((n, s, c))
    black, gold, metal = (0.09, 0.09, 0.1), (0.83, 0.68, 0.25), (0.75, 0.76, 0.78)

    pcb = slab((40, 30), BOARD[:2], FRONT_Z, BACK_Z)
    pcb = drill(pcb, [hole(c, r) for c in range(28) for r in range(22)], FRONT_Z - 1, BACK_Z + 1)
    for p in POSTS:
        pcb = pcb.cut(cyl(p, 1.15, FRONT_Z - 1, BACK_Z + 1))
    add("perfboard", pcb, (0.1, 0.42, 0.25))

    def header(name, points, z0, z1, pin_z0, pin_z1):
        xs, ys = [p[0] for p in points], [p[1] for p in points]
        s = box(min(xs) - 1.27, max(xs) + 1.27, min(ys) - 1.27, max(ys) + 1.27, z0, z1)
        add(name + "_header", s.cut(pins(points, z0 - 1, z1 + 1)), black)
        add(name + "_pins", pins(points, pin_z0, pin_z1), gold)

    # front side
    z = FRONT_Z - PIN_GAP
    add("tft_board", drill(slab(TFT_C, TFT, z - 1.6, z), TFT_PINS, z - 2, z + 1), (0.08, 0.2, 0.5))
    add("tft_glass", slab((TFT_C[0], TFT_C[1] + TFT_DY - 0.6), (30.0, 34.6), z - 3.3, z - 1.6).edges("|Z").fillet(4), (0.05, 0.05, 0.07))
    header("tft", TFT_PINS, z, FRONT_Z, z - 1.9, BACK_Z + 1)
    add("oled_board", drill(slab(OLED_C, OLED, z - 1.2, z), OLED_PINS, z - 2, z + 1), (0.08, 0.2, 0.5))
    add("oled_glass", slab((OLED_C[0], OLED_C[1]), (26.7, 19.2), z - 2.7, z - 1.2), (0.04, 0.04, 0.06))
    header("oled", OLED_PINS, z, FRONT_Z, z - 1.6, BACK_Z + 1)
    for p in BUTTONS.values():
        add("button_body", slab(p, (6, 6), FRONT_Z - 3.5, FRONT_Z), black)
        add("button_stem", cyl(p, 1.75, FRONT_Z - BUTTON_H, FRONT_Z - 3.5), (0.92, 0.42, 0.3))

    # back side
    z = BACK_Z + PIN_GAP
    add("xiao_board", drill(slab(XIAO_C, XIAO[:2], z, z + XIAO[2]).edges("|Z").fillet(1.5), XIAO_PINS, z - 1, z + 3), (0.09, 0.09, 0.11))
    z += XIAO[2]
    cx, cy = XIAO_C
    add("xiao_shield", box(cx - 9.6, cx + 2.2, cy - 5.6, cy + 5.6, z, z + 1.9), metal)
    add("xiao_usb", box(cx + 4.6, cx + 12.0, cy - 4.5, cy + 4.5, z, z + 3.2).edges("|X").fillet(1.2), metal)
    z = BACK_Z + PIN_GAP
    for r in (0, 1):
        header("xiao", XIAO_PINS[r * 7:r * 7 + 7], BACK_Z, z, FRONT_Z - 1, z + XIAO[2] + 0.5)
    add("mpu_board", drill(slab(MPU_C, MPU[:2], z, z + MPU[2]), MPU_PINS, z - 1, z + 3), (0.12, 0.3, 0.62))
    add("mpu_chip", slab(MPU_C, (4, 4), z + MPU[2], z + MPU[2] + 0.9), black)
    header("mpu", MPU_PINS, BACK_Z, z, FRONT_Z - 1, z + MPU[2] + 0.5)
    add("battery", slab(BAT_C, BATTERY[:2], BACK_Z + 0.6, BACK_Z + 0.6 + BATTERY[2]).edges("|Y").fillet(1.6), (0.72, 0.74, 0.78))
    add("battery_tape", slab(BAT_C, (24, 34), BACK_Z, BACK_Z + 0.6), (0.95, 0.93, 0.85))
    add("switch_body", slab(SWITCH_C, (8.6, 3.6), BACK_Z, BACK_Z + 3.5), metal)
    add("switch_lever", slab((SWITCH_C[0] - 1.0, SWITCH_C[1]), (1.6, 1.6), BACK_Z + 3.5, BACK_Z + 7.5), black)
    add("switch_pins", pins(SWITCH_PINS, FRONT_Z - 1, BACK_Z, 0.5), gold)
    for p in POSTS:      # M2 x 14
        top = DEPTH - 1.2
        add("screw", cyl(p, 0.78, top - 14, top).union(cyl(p, 1.9, top, top + 1.1)), (0.3, 0.3, 0.33))
    return parts


def check(parts):
    """Make sure nothing overlaps. Returns the list of problems."""
    vals = [(n, cq.Compound.makeCompound(s.solids().vals())) for n, s, _ in parts]
    boxes = [v.BoundingBox() for _, v in vals]
    bad = []
    for i in range(len(vals)):
        for j in range(i + 1, len(vals)):
            a, b = boxes[i], boxes[j]
            if a.xmin >= b.xmax or b.xmin >= a.xmax or a.ymin >= b.ymax or b.ymin >= a.ymax or a.zmin >= b.zmax or b.zmin >= a.zmax:
                continue
            v = vals[i][1].intersect(vals[j][1]).Volume()
            if v > 0.05:
                bad.append(f"{vals[i][0]} / {vals[j][0]}: {v:.2f} mm3")
    return bad


# ---------------- renders ----------------
def render(parts, out, eye, offsets=None, size=(1500, 1000), zoom=1.0, up=(0, 1, 0), shift=(0, 0)):
    import vtk
    ren = vtk.vtkRenderer()
    ren.SetBackground(0.957, 0.914, 0.847)
    move = lambda name: (offsets or {}).get(name, (offsets or {}).get(name.split("_")[0], 0))
    for name, shape, colour in parts:
        dz = move(name)
        pts, polys = vtk.vtkPoints(), vtk.vtkCellArray()
        for s in shape.solids().vals():
            verts, tris = s.tessellate(0.05, 0.2)
            base = pts.GetNumberOfPoints()
            for v in verts:
                pts.InsertNextPoint(v.x, v.y, v.z + dz)
            for t in tris:
                polys.InsertNextCell(3, [base + k for k in t])
        pd = vtk.vtkPolyData(); pd.SetPoints(pts); pd.SetPolys(polys)
        nm = vtk.vtkPolyDataNormals(); nm.SetInputData(pd); nm.SplittingOn(); nm.SetFeatureAngle(30); nm.ConsistencyOff()
        mp = vtk.vtkPolyDataMapper(); mp.SetInputConnection(nm.GetOutputPort())
        a = vtk.vtkActor(); a.SetMapper(mp); a.GetProperty().SetColor(*colour)
        a.GetProperty().SetAmbient(0.3); a.GetProperty().SetDiffuse(0.62); a.GetProperty().SetSpecular(0.1)
        ren.AddActor(a)
    # the pictures on the two screens
    for tex, part, c, (w, h), z in (
            ("tex-big.png", "tft_glass", (TFT_C[0], TFT_C[1] + TFT_DY), (27.97, 32.63), FRONT_Z - PIN_GAP - 3.3),
            ("tex-small.png", "oled_glass", (OLED_C[0], OLED_C[1] + OLED_DY), (21.74, 10.86), FRONT_Z - PIN_GAP - 2.7)):
        shot = os.path.join(HERE, "textures", tex)
        if not os.path.exists(shot):
            continue
        x, y, z = BOARD[0] - c[0], c[1], z - 0.03 + move(part)   # placed parts are mirrored, see place()
        pl = vtk.vtkPlaneSource()
        pl.SetOrigin(x + w / 2, y - h / 2, z); pl.SetPoint1(x - w / 2, y - h / 2, z); pl.SetPoint2(x + w / 2, y + h / 2, z)
        rd = vtk.vtkPNGReader(); rd.SetFileName(shot)
        tx = vtk.vtkTexture(); tx.SetInputConnection(rd.GetOutputPort()); tx.InterpolateOn()
        mp = vtk.vtkPolyDataMapper(); mp.SetInputConnection(pl.GetOutputPort())
        a = vtk.vtkActor(); a.SetMapper(mp); a.SetTexture(tx); a.GetProperty().LightingOff(); a.GetProperty().BackfaceCullingOff()
        ren.AddActor(a)
    cam = ren.GetActiveCamera(); cam.SetPosition(*eye); cam.SetFocalPoint(40, 32, 9); cam.SetViewUp(*up); cam.SetViewAngle(20)
    cam.SetWindowCenter(*shift)
    ren.ResetCamera(); cam.Zoom(1.4 * zoom); ren.ResetCameraClippingRange()
    win = vtk.vtkRenderWindow(); win.SetOffScreenRendering(1); win.SetMultiSamples(8); win.SetSize(*size); win.AddRenderer(ren); win.Render()
    grab = vtk.vtkWindowToImageFilter(); grab.SetInput(win); grab.ReadFrontBufferOff()
    wr = vtk.vtkPNGWriter(); wr.SetFileName(os.path.join(IMAGES, out)); wr.SetInputConnection(grab.GetOutputPort()); wr.Write()
    print("rendered", out)


if __name__ == "__main__":
    mint, cream = (0.44, 0.84, 0.7), (0.98, 0.94, 0.85)
    parts = [(n, place(s), c) for n, s, c in [("front", front(), mint), ("back", back(), cream)] + electronics()]
    f, b = parts[0][1], parts[1][1]
    print("overlaps:", check(parts) or "none")
    print("case pieces are single solids:", f.solids().size() == 1, b.solids().size() == 1)
    print("valid shapes:", f.val().isValid(), b.val().isValid())
    print("outside: %.1f x %.1f x %.1f mm, plus the lanyard loop" % (X1 - X0, Y1 - Y0, DEPTH))
    print("filament if solid: %.0f g" % ((f.val().Volume() + b.val().Volume()) * 0.00124))

    for d in ("stl", "step"):
        os.makedirs(os.path.join(HERE, d), exist_ok=True)
    cq.exporters.export(f, os.path.join(HERE, "stl", "case_front.stl"), tolerance=0.03)
    cq.exporters.export(b.rotate((0, 0, 0), (1, 0, 0), 180), os.path.join(HERE, "stl", "case_back.stl"), tolerance=0.03)
    cq.exporters.export(f, os.path.join(HERE, "step", "case_front.step"))
    cq.exporters.export(b, os.path.join(HERE, "step", "case_back.step"))
    asm = cq.Assembly(name="blob_id_card")
    for i, (n, s, c) in enumerate(parts):
        asm.add(s, name=f"{n}_{i}", color=cq.Color(*c))
    asm.export(os.path.join(HERE, "step", "id_card_assembly.step"))

    render(parts, "render-front.png", (95, 75, -300), zoom=0.95)
    render(parts, "render-back.png", (-20, 90, 320), zoom=0.95)
    render(parts, "render-exploded.png", (330, 170, -330), {"front": -95, "tft": -38, "oled": -38, "button": -22, "xiao": 34, "mpu": 34,
           "battery": 34, "switch": 34, "back": 78, "screw": 108}, size=(1800, 1000), zoom=1.2, shift=(0.17, -0.16))
    render([p for p in parts if p[0] not in ("back", "screw")], "render-inside.png", (-20, 110, 320), zoom=0.95)
