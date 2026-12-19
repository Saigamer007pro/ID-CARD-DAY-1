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
BOARD = (70.0, 50.0, 1.6)            # perfboard, 7 x 5 cm
BOARD_HOLE = 2.5                     # its corner holes, distance from both edges
COLS, ROWS = 24, 18                  # its small holes
GRID = (5.79, 3.41, 2.54)            # first hole x, first hole y, spacing
TFT = (31.5, 39.0)                   # 1.69" module
TFT_WINDOW = (28.4, 33.0)            # the picture is 27.97 x 32.63
TFT_DY = 0.0                         # picture centre compared to the module centre
OLED = (27.3, 27.8)                  # 0.96" module
OLED_WINDOW = (23.0, 12.0)           # the picture is 21.74 x 10.86
OLED_DY = 1.0
XIAO = (21.0, 17.8, 1.2)
CLEAR = (24.0, 21.0, 0.5)            # clear plastic over the XIAO. The USB port is 0.6 behind the front, so it has to be thin
MPU = (16.0, 21.0, 1.2)
BATTERY = (30.0, 32.0, 4.0)          # 403030 cell including its small protection board
BUTTON_H = 9.0                       # 6x6 button, total height
WALL, GAP, RADIUS = 1.6, 0.4, 4.0    # case wall, space around the board, corner radius
INNER = 1.2                          # inside corners, small so the square board fits


def hole(col, row):
    """Centre of a perfboard hole, counted from the bottom left (front view)."""
    return GRID[0] + GRID[2] * col, GRID[1] + GRID[2] * row


# ---------------- depths ----------------
FRONT_Z = 7.5                        # front of the perfboard
BACK_Z = FRONT_Z + BOARD[2]          # back of the perfboard
LID_Z = BACK_Z + 5.9                 # inside of the back cover
DEPTH = LID_Z + WALL
PIN_GAP = 2.5                        # black plastic of the pin headers
SCREW = 12.0                         # M2 x 12

# ---------------- layout ----------------
X0, X1 = -GAP - WALL, BOARD[0] + GAP + WALL
Y0, Y1 = -GAP - WALL, BOARD[1] + GAP + WALL
TFT_PINS = [hole(c, 15) for c in range(1, 9)]
OLED_PINS = [hole(c, 17) for c in range(15, 19)]
TFT_C = (hole(4.5, 0)[0], hole(0, 15)[1] + 1.8 - TFT[1] / 2)
OLED_C = (hole(16.5, 0)[0], hole(0, 17)[1] + 1.7 - OLED[1] / 2)
BUTTONS = {"NEXT": hole(12.5, 5), "PUSH": hole(12.5, 1)}
XIAO_C = hole(19, 3)                 # on the front, USB towards the right edge
XIAO_PINS = [hole(c, r) for r in (0, 6) for c in range(16, 23)]
CLEAR_C = (XIAO_C[0] - 0.4, XIAO_C[1])   # ends just before the USB port so the cable still fits
MPU_PINS = [hole(22, r) for r in range(8, 16)]       # on the back
MPU_C = (hole(22, 0)[0] + 1.3 - MPU[0] / 2, hole(0, 11.5)[1])
BAT_C = (16.5, 21.5)                 # on the back, behind the big screen
SWITCH_C = hole(10, 17)              # on the back, at the top
SWITCH_PINS = [hole(c, 17) for c in (9, 10, 11)]
POSTS = [(x, y) for x in (BOARD_HOLE, BOARD[0] - BOARD_HOLE) for y in (BOARD_HOLE, BOARD[1] - BOARD_HOLE)]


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


def labels():
    """The words next to the buttons."""
    t = [cq.Workplane("XY").text(n, 2.6, 0.5, font="Arial", kind="bold").translate((p[0], p[1] + 4.6, -0.01)) for n, p in BUTTONS.items()]
    return t[0].add(t[1])


def front():
    s = box(X0, X1, Y0, Y1, 0, LID_Z).edges("|Z").fillet(RADIUS)
    tab = box(23, 47, Y1 - 6, Y1 + 8, 0, 5).edges("|Z").fillet(3)
    s = s.union(tab)
    s = s.faces("<Z").edges().chamfer(0.6)
    s = s.cut(box(X0 + WALL, X1 - WALL, Y0 + WALL, Y1 - WALL, WALL, LID_Z + 1).edges("|Z").fillet(INNER))
    s = s.cut(box(28, 42, Y1 + 2.2, Y1 + 5.8, -1, 6).edges("|Z").fillet(1.7))     # lanyard slot
    for p in POSTS:
        s = s.union(cyl(p, 2.4, WALL - 0.5, FRONT_Z)).cut(cyl(p, 0.8, 2.2, FRONT_Z + 1))
    s = s.cut(slab(TFT_C, (TFT[0] + 0.5, TFT[1] + 0.5), WALL, FRONT_Z + 1))       # the lower post gives way to the big screen
    s = s.cut(window((TFT_C[0], TFT_C[1] + TFT_DY), TFT_WINDOW, 4.0))
    s = s.cut(window((OLED_C[0], OLED_C[1] + OLED_DY), OLED_WINDOW, 0.8))
    s = s.cut(slab(XIAO_C, (XIAO[0] + 0.8, XIAO[1] + 0.6), -1, WALL + 1).edges("|Z").fillet(1.5))   # the XIAO looks out of the front
    for p in BUTTONS.values():
        s = s.cut(cyl(p, 2.1, -1, WALL + 1))
    for t in labels().solids().vals():
        s = s.cut(cq.Workplane(t))
    # opening for the plastic end of the USB cable
    y, z = XIAO_C[1], FRONT_Z - PIN_GAP - XIAO[2] - 1.6
    return s.cut(box(XIAO_C[0] + 10, X1 + 1, y - 6.1, y + 6.1, -1, z + 3.6))


def back():
    s = box(X0, X1, Y0, Y1, LID_Z, DEPTH).edges("|Z").fillet(RADIUS).faces(">Z").edges().chamfer(0.6)
    # a thin rim keeps the cover in line with the front
    rim = box(X0 + WALL + 0.15, X1 - WALL - 0.15, Y0 + WALL + 0.15, Y1 - WALL - 0.15, LID_Z - 1.2, LID_Z + 0.2).edges("|Z").fillet(INNER)
    s = s.union(rim.cut(box(1.0, BOARD[0] - 1, 1.0, BOARD[1] - 1, LID_Z - 2, LID_Z + 1).edges("|Z").fillet(2)))
    for p in POSTS:      # posts press on the board, so four screws hold everything
        s = s.union(cyl(p, 2.4, BACK_Z, LID_Z + 0.5)).cut(cyl(p, 1.15, BACK_Z - 1, DEPTH + 1)).cut(cyl(p, 2.1, DEPTH - 1.2, DEPTH + 1))
    return s.cut(slab(SWITCH_C, (8.0, 4.4), LID_Z - 2, DEPTH + 1).edges("|Z").fillet(1.2))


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

    pcb = box(0, BOARD[0], 0, BOARD[1], FRONT_Z, BACK_Z)
    pcb = drill(pcb, [hole(c, r) for c in range(COLS) for r in range(ROWS)], FRONT_Z - 1, BACK_Z + 1)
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
        add("button_stem", cyl(p, 1.75, FRONT_Z - BUTTON_H, FRONT_Z - 3.5), (0.37, 0.9, 0.69))

    z = FRONT_Z - PIN_GAP
    add("xiao_board", drill(slab(XIAO_C, XIAO[:2], z - XIAO[2], z).edges("|Z").fillet(1.5), XIAO_PINS, z - 3, z + 1), (0.12, 0.12, 0.14))
    cx, cy = XIAO_C
    add("xiao_shield", box(cx - 9.6, cx + 2.2, cy - 5.6, cy + 5.6, z - XIAO[2] - 1.9, z - XIAO[2]), metal)
    add("xiao_usb", box(cx + 4.6, cx + 12.0, cy - 4.5, cy + 4.5, z - XIAO[2] - 3.2, z - XIAO[2]).edges("|X").fillet(1.2), metal)
    for r in (0, 1):
        header("xiao", XIAO_PINS[r * 7:r * 7 + 7], z, FRONT_Z, z - XIAO[2] - 0.5, BACK_Z + 1)

    add("clear_window", slab(CLEAR_C, CLEAR[:2], -CLEAR[2], 0).edges("|Z").fillet(1.5), (0.8, 0.9, 1.0, 0.2))   # stuck on the front face

    # back side
    z = BACK_Z + PIN_GAP
    add("mpu_board", drill(slab(MPU_C, MPU[:2], z, z + MPU[2]), MPU_PINS, z - 1, z + 3), (0.12, 0.3, 0.62))
    add("mpu_chip", slab(MPU_C, (4, 4), z + MPU[2], z + MPU[2] + 0.9), black)
    header("mpu", MPU_PINS, BACK_Z, z, FRONT_Z - 1, z + MPU[2] + 0.5)
    add("battery", slab(BAT_C, BATTERY[:2], BACK_Z + 0.6, BACK_Z + 0.6 + BATTERY[2]).edges("|Y").fillet(1.6), (0.72, 0.74, 0.78))
    add("battery_tape", slab(BAT_C, (24, 26), BACK_Z, BACK_Z + 0.6), (0.95, 0.93, 0.85))
    add("switch_body", slab(SWITCH_C, (8.6, 3.6), BACK_Z, BACK_Z + 3.5), metal)
    add("switch_lever", slab((SWITCH_C[0] - 1.0, SWITCH_C[1]), (1.6, 1.6), BACK_Z + 3.5, BACK_Z + 6.5), black)
    add("switch_pins", pins(SWITCH_PINS, FRONT_Z - 1, BACK_Z, 0.5), gold)
    for p in POSTS:
        top = DEPTH - 1.2
        add("screw", cyl(p, 0.78, top - SCREW, top).union(cyl(p, 1.9, top, top + 1.1)), (0.3, 0.3, 0.33))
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
def render(parts, out, eye, offsets=None, size=(1500, 1000), zoom=1.0, up=(0, 1, 0), shift=(0, 0), screen="photo"):
    import vtk
    ren = vtk.vtkRenderer()
    ren.SetBackground(0.23, 0.245, 0.28)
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
        a = vtk.vtkActor(); a.SetMapper(mp); a.GetProperty().SetColor(*colour[:3])
        if len(colour) > 3:
            a.GetProperty().SetOpacity(colour[3])
        a.GetProperty().SetAmbient(0.3); a.GetProperty().SetDiffuse(0.62); a.GetProperty().SetSpecular(0.25); a.GetProperty().SetSpecularPower(18)
        if len(colour) > 3:      # clear plastic: show its edges too
            a.GetProperty().SetSpecular(0.7)
            edges = vtk.vtkFeatureEdges(); edges.SetInputData(pd); edges.BoundaryEdgesOff(); edges.ManifoldEdgesOff(); edges.NonManifoldEdgesOff(); edges.SetFeatureAngle(40); edges.ColoringOff()
            clean = vtk.vtkCleanPolyData(); clean.SetInputData(pd); edges.SetInputConnection(clean.GetOutputPort())
            em = vtk.vtkPolyDataMapper(); em.SetInputConnection(edges.GetOutputPort())
            e = vtk.vtkActor(); e.SetMapper(em); e.GetProperty().SetColor(0.75, 0.85, 0.95); e.GetProperty().SetLineWidth(2); e.GetProperty().LightingOff(); e.GetProperty().SetOpacity(0.6)
            ren.AddActor(e)
        ren.AddActor(a)
    # the pictures on the two screens
    for tex, part, c, (w, h), z in (
            (f"big-{screen}.png", "tft_glass", (TFT_C[0], TFT_C[1] + TFT_DY), (27.97, 32.63), FRONT_Z - PIN_GAP - 3.3),
            (f"small-{screen}.png", "oled_glass", (OLED_C[0], OLED_C[1] + OLED_DY), (21.74, 10.86), FRONT_Z - PIN_GAP - 2.7)):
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
    cam = ren.GetActiveCamera(); cam.SetPosition(*eye); cam.SetFocalPoint(BOARD[0] / 2, 27, 8); cam.SetViewUp(*up); cam.SetViewAngle(20)
    cam.SetWindowCenter(*shift)
    ren.ResetCamera(); cam.Zoom(1.4 * zoom); ren.ResetCameraClippingRange()
    win = vtk.vtkRenderWindow(); win.SetOffScreenRendering(1); win.SetMultiSamples(8); win.SetSize(*size); win.AddRenderer(ren); win.Render()
    grab = vtk.vtkWindowToImageFilter(); grab.SetInput(win); grab.ReadFrontBufferOff()
    wr = vtk.vtkPNGWriter(); wr.SetFileName(os.path.join(IMAGES, out)); wr.SetInputConnection(grab.GetOutputPort()); wr.Write()
    print("rendered", out)


if __name__ == "__main__":
    black = (0.085, 0.09, 0.105)
    parts = [(n, place(s), c) for n, s, c in [("front", front(), black), ("back", back(), black)] + electronics()]
    f, b = parts[0][1], parts[1][1]
    print("overlaps:", check(parts) or "none")
    print("case pieces are single solids:", f.solids().size() == 1, b.solids().size() == 1)
    print("valid shapes:", f.val().isValid(), b.val().isValid())
    print("outside: %.1f x %.1f x %.1f mm, plus the lanyard loop" % (X1 - X0, Y1 - Y0, DEPTH))
    lab = labels().solids().vals()
    print("clear window: %.1f mm from the letters, %.1f mm from the USB port's end" % (CLEAR_C[0] - CLEAR[0] / 2 - max(v.BoundingBox().xmax for v in lab), XIAO_C[0] + 12 - CLEAR_C[0] - CLEAR[0] / 2))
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

    parts.append(("front_paint", place(labels()), (0.92, 0.93, 0.95)))   # white paint in the letters
    render(parts, "render-front.png", (95, 75, -300), zoom=0.95)
    render(parts, "render-blob.png", (-60, 70, -300), zoom=0.95, screen="whee")
    render(parts, "render-back.png", (-20, 90, 320), zoom=0.95)
    render(parts, "render-exploded.png", (330, 170, -330), {"clear": -112, "front": -90, "tft": -38, "oled": -38, "xiao": -38, "button": -22, "mpu": 34,
           "battery": 34, "switch": 34, "back": 74, "screw": 100}, size=(1800, 1000), zoom=1.2, shift=(0.17, -0.16))
    render([p for p in parts if p[0] not in ("back", "screw")], "render-inside.png", (-20, 110, 320), zoom=0.95)
