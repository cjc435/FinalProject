import tkinter as tk
import math
import xml.etree.ElementTree as ET

from dataclasses import dataclass, field
from tkinter import simpledialog


# ==========================================
# Configuration
# ==========================================

WINDOW_WIDTH = 800
WINDOW_HEIGHT = 600
GRID_SIZE = 25

SECTOR_COLORS = [
    "lightblue",
    "lightgreen",
    "lightyellow",
    "lightpink",
    "lavender",
    "wheat"
]


# ==========================================
# Data Structures
# ==========================================

@dataclass
class WallGroup:

    points: list[tuple[int, int]] = field(
        default_factory=list
    )

    point_ids: list[int] = field(
        default_factory=list
    )

    wall_ids: list[int] = field(
        default_factory=list
    )


@dataclass
class Sector:

    sector_id: int

    points: list[tuple[int, int]] = field(
        default_factory=list
    )

    parent_id: int | None = None

    floor_height: float = 0.0
    ceiling_height: float = 10.0


# ==========================================
# Map Editor
# ==========================================

class MapEditor:

    def __init__(self, root):

        self.root = root
        self.root.title("DOOM Map Editor")

        # ==================================
        # Wall information
        # ==================================

        self.groups: list[WallGroup] = []
        self.current_group = None

        # ==================================
        # Sector information
        # ==================================

        self.sectors: list[Sector] = []

        self.sector_points = []
        self.sector_point_ids = []
        self.sector_wall_ids = []

        self.next_sector_id = 0
        self.selected_sector = None

        # ==================================
        # Player information
        # ==================================

        self.player_position = (15, 15)
        self.player_angle = 0

        self.player_id = None
        self.direction_id = None

        # ==================================
        # Editing mode
        # ==================================

        self.mode = "wall"

        # ==================================
        # Toolbar
        # ==================================

        toolbar = tk.Frame(root)

        toolbar.pack(fill="x")

        tk.Button(
            toolbar,
            text="Wall (W)",
            command=self.set_wall_mode
        ).pack(side="left")

        tk.Button(
            toolbar,
            text="Sector (S)",
            command=self.set_sector_mode
        ).pack(side="left")

        tk.Button(
            toolbar,
            text="Close Sector",
            command=self.finish_sector
        ).pack(side="left")

        tk.Button(
            toolbar,
            text="Select Sector (D)",
            command=self.set_select_mode
        ).pack(side="left")

        tk.Button(
            toolbar,
            text="Edit Height",
            command=self.edit_sector_height
        ).pack(side="left")

        tk.Button(
            toolbar,
            text="Undo",
            command=self.undo
        ).pack(side="left")

        tk.Button(
            toolbar,
            text="Export",
            command=self.export_map
        ).pack(side="left")

        # ==================================
        # Canvas
        # ==================================

        self.canvas = tk.Canvas(
            root,
            width=WINDOW_WIDTH,
            height=WINDOW_HEIGHT,
            bg="white"
        )

        self.canvas.pack()

        # Status bar

        self.status = tk.StringVar()

        self.status.set("Mode: WALL")

        tk.Label(
            root,
            textvariable=self.status,
            anchor="w"
        ).pack(fill="x")

        self.draw_grid()
        self.draw_player()

        # ==================================
        # Mouse controls
        # ==================================

        self.canvas.bind(
            "<Button-1>",
            self.on_click
        )

        self.canvas.bind(
            "<Button-2>",
            self.stop_drawing
        )

        self.canvas.bind(
            "<Button-3>",
            self.stop_drawing
        )

        self.canvas.bind(
            "<Control-Button-1>",
            self.stop_drawing
        )

        # ==================================
        # Keyboard controls
        # ==================================

        self.root.bind("w", self.set_wall_mode)
        self.root.bind("s", self.set_sector_mode)
        self.root.bind("d", self.set_select_mode)

        self.root.bind("<Return>", self.finish_sector)
        self.root.bind("<Escape>", self.cancel_drawing)

        # Player movement

        self.root.bind("<Up>", self.move_player)
        self.root.bind("<Down>", self.move_player)
        self.root.bind("<Left>", self.move_player)
        self.root.bind("<Right>", self.move_player)

        # Player rotation

        self.root.bind("q", self.rotate_player)
        self.root.bind("e", self.rotate_player)

        # Mac shortcuts

        self.root.bind("<Command-z>", self.undo)
        self.root.bind("<Command-s>", self.export_map)

        # Windows / Linux shortcuts

        self.root.bind("<Control-z>", self.undo)
        self.root.bind("<Control-s>", self.export_map)


    # ======================================
    # Status
    # ======================================

    def update_status(self, message):

        self.status.set(
            f"Mode: {self.mode.upper()} | {message}"
        )

        print(message)


    # ======================================
    # Draw Grid
    # ======================================

    def draw_grid(self):

        for x in range(0, WINDOW_WIDTH, GRID_SIZE):

            self.canvas.create_line(
                x, 0,
                x, WINDOW_HEIGHT,
                fill="lightgray",
                tags="grid"
            )

        for y in range(0, WINDOW_HEIGHT, GRID_SIZE):

            self.canvas.create_line(
                0, y,
                WINDOW_WIDTH, y,
                fill="lightgray",
                tags="grid"
            )


    # ======================================
    # Snap Mouse to Grid
    # ======================================

    def snap_to_grid(self, x, y):

        grid_x = round(x / GRID_SIZE)
        grid_y = round(y / GRID_SIZE)

        grid_x = max(
            0,
            min(grid_x, WINDOW_WIDTH // GRID_SIZE - 1)
        )

        grid_y = max(
            0,
            min(grid_y, WINDOW_HEIGHT // GRID_SIZE - 1)
        )

        return grid_x, grid_y


    # ======================================
    # Draw Point
    # ======================================

    def draw_point(self, x, y):

        px = x * GRID_SIZE
        py = y * GRID_SIZE

        radius = 4

        return self.canvas.create_oval(
            px - radius,
            py - radius,
            px + radius,
            py + radius,
            fill="red",
            outline="red"
        )


    # ======================================
    # Draw Wall
    # ======================================

    def draw_wall(self, start, end):

        x0, y0 = start
        x1, y1 = end

        return self.canvas.create_line(
            x0 * GRID_SIZE,
            y0 * GRID_SIZE,
            x1 * GRID_SIZE,
            y1 * GRID_SIZE,
            fill="black",
            width=3
        )


    # ======================================
    # Draw Player
    # ======================================

    def draw_player(self):

        # Delete previous player graphics

        if self.player_id is not None:
            self.canvas.delete(self.player_id)

        if self.direction_id is not None:
            self.canvas.delete(self.direction_id)

        x, y = self.player_position

        px = x * GRID_SIZE
        py = y * GRID_SIZE

        radius = 6

        # Draw player position

        self.player_id = self.canvas.create_oval(
            px - radius,
            py - radius,
            px + radius,
            py + radius,
            fill="blue",
            outline="white",
            width=2
        )

        # Draw player direction
        # Angle 0 points to positive X

        angle = math.radians(self.player_angle)

        length = 25

        end_x = px + math.cos(angle) * length
        end_y = py - math.sin(angle) * length

        self.direction_id = self.canvas.create_line(
            px, py,
            end_x, end_y,
            fill="blue",
            width=3,
            arrow=tk.LAST
        )

        self.canvas.tag_raise(self.player_id)
        self.canvas.tag_raise(self.direction_id)


    # ======================================
    # Player Movement
    # ======================================

    def move_player(self, event):

        x, y = self.player_position

        if event.keysym == "Up":
            y -= 1

        elif event.keysym == "Down":
            y += 1

        elif event.keysym == "Left":
            x -= 1

        elif event.keysym == "Right":
            x += 1

        # Keep player inside map

        x = max(
            0,
            min(x, WINDOW_WIDTH // GRID_SIZE - 1)
        )

        y = max(
            0,
            min(y, WINDOW_HEIGHT // GRID_SIZE - 1)
        )

        self.player_position = (x, y)

        self.draw_player()

        self.update_status(
            f"Player: {self.player_position}, "
            f"Angle: {self.player_angle}"
        )


    # ======================================
    # Player Rotation
    # ======================================

    def rotate_player(self, event):

        if event.keysym.lower() == "q":

            self.player_angle += 15

        elif event.keysym.lower() == "e":

            self.player_angle -= 15

        self.player_angle %= 360

        self.draw_player()

        self.update_status(
            f"Player angle: {self.player_angle}"
        )


    # ======================================
    # Editing Modes
    # ======================================

    def set_wall_mode(self, event=None):

        self.cancel_sector()

        self.current_group = None
        self.selected_sector = None

        self.mode = "wall"

        self.draw_sectors()

        self.update_status("Wall editing mode")


    def set_sector_mode(self, event=None):

        self.current_group = None
        self.selected_sector = None

        self.mode = "sector"

        self.draw_sectors()

        self.update_status("Sector editing mode")


    def set_select_mode(self, event=None):

        self.cancel_sector()

        self.current_group = None

        self.mode = "select"

        self.update_status(
            "Click inside a sector to select it"
        )


    # ======================================
    # Mouse Click
    # ======================================

    def on_click(self, event):

        # Ignore Control + left click

        if event.state & 0x0004:
            return

        point = self.snap_to_grid(
            event.x,
            event.y
        )

        if self.mode == "wall":

            self.add_wall_point(point)

        elif self.mode == "sector":

            self.add_sector_point(point)

        elif self.mode == "select":

            # Use actual mouse position for selection

            self.select_sector((
                event.x / GRID_SIZE,
                event.y / GRID_SIZE
            ))

        self.draw_player()


    # ======================================
    # Add Independent Wall Point
    # ======================================

    def add_wall_point(self, point):

        if self.current_group is None:

            group = WallGroup()

            self.groups.append(group)

            self.current_group = group

        else:

            group = self.current_group

        # Prevent duplicate consecutive points

        if group.points and group.points[-1] == point:
            return

        # Draw new wall

        if group.points:

            previous = group.points[-1]

            wall_id = self.draw_wall(
                previous,
                point
            )

            group.wall_ids.append(wall_id)

        # Draw new point

        point_id = self.draw_point(*point)

        group.points.append(point)

        group.point_ids.append(point_id)

        self.update_status(
            f"Wall point added: {point}"
        )


    # ======================================
    # Stop Drawing
    # ======================================

    def stop_drawing(self, event=None):

        if self.mode == "wall":

            self.current_group = None

            self.update_status("Wall group ended")

        elif self.mode == "sector":

            self.finish_sector()

        return "break"


    # ======================================
    # Add Sector Point
    # ======================================

    def add_sector_point(self, point):

        # Click first point to close sector

        if len(self.sector_points) >= 3:

            if point == self.sector_points[0]:

                self.finish_sector()

                return

        # Prevent duplicate vertices

        if point in self.sector_points:
            return

        # Draw temporary wall

        if self.sector_points:

            previous = self.sector_points[-1]

            wall_id = self.draw_wall(
                previous,
                point
            )

            self.sector_wall_ids.append(wall_id)

        # Draw temporary point

        point_id = self.draw_point(*point)

        self.sector_points.append(point)

        self.sector_point_ids.append(point_id)

        self.update_status(
            f"Sector point added: {point}"
        )


    # ======================================
    # Polygon Area
    # ======================================

    def polygon_area(self, points):

        area = 0

        for i in range(len(points)):

            x0, y0 = points[i]

            x1, y1 = points[
                (i + 1) % len(points)
            ]

            area += x0 * y1 - x1 * y0

        return abs(area) / 2


    # ======================================
    # Polygon Edges
    # ======================================

    def polygon_edges(self, points):

        return [

            (
                points[i],
                points[(i + 1) % len(points)]
            )

            for i in range(len(points))
        ]


    # ======================================
    # Point Inside Polygon
    # ======================================

    def point_in_polygon(self, point, polygon):

        x, y = point

        inside = False

        for i in range(len(polygon)):

            x0, y0 = polygon[i]

            x1, y1 = polygon[
                (i + 1) % len(polygon)
            ]

            if (y0 > y) != (y1 > y):

                intersection_x = (
                    (x1 - x0) * (y - y0)
                    / (y1 - y0)
                    + x0
                )

                if x < intersection_x:

                    inside = not inside

        return inside


    # ======================================
    # Segment Intersection
    # ======================================

    def segments_intersect(self, a, b, c, d):

        def cross(p, q, r):

            return (

                (q[0] - p[0]) * (r[1] - p[1])

                -

                (q[1] - p[1]) * (r[0] - p[0])
            )

        def on_segment(p, q, r):

            return (

                min(p[0], q[0]) <= r[0]
                <= max(p[0], q[0])

                and

                min(p[1], q[1]) <= r[1]
                <= max(p[1], q[1])
            )

        o1 = cross(a, b, c)
        o2 = cross(a, b, d)
        o3 = cross(c, d, a)
        o4 = cross(c, d, b)

        if o1 == 0 and on_segment(a, b, c):
            return True

        if o2 == 0 and on_segment(a, b, d):
            return True

        if o3 == 0 and on_segment(c, d, a):
            return True

        if o4 == 0 and on_segment(c, d, b):
            return True

        return (
            o1 * o2 < 0
            and
            o3 * o4 < 0
        )


    # ======================================
    # Polygon Intersection
    # ======================================

    def polygons_intersect(
        self,
        polygon1,
        polygon2
    ):

        for a, b in self.polygon_edges(polygon1):

            for c, d in self.polygon_edges(polygon2):

                if self.segments_intersect(
                    a, b, c, d
                ):

                    return True

        return False


    # ======================================
    # Validate Sector Polygon
    # ======================================

    def valid_polygon(self, points):

        # At least three vertices

        if len(points) < 3:
            return False

        # No duplicate vertices

        if len(set(points)) != len(points):
            return False

        # Polygon must have an area

        if self.polygon_area(points) == 0:
            return False

        edges = self.polygon_edges(points)

        n = len(edges)

        # Reject overlapping adjacent edges

        for i in range(n):

            a = points[i - 1]
            b = points[i]
            c = points[(i + 1) % n]

            u = (a[0] - b[0], a[1] - b[1])
            v = (c[0] - b[0], c[1] - b[1])

            cross = u[0] * v[1] - u[1] * v[0]
            dot = u[0] * v[0] + u[1] * v[1]

            if cross == 0 and dot > 0:
                return False

        # Check self-intersections

        for i in range(n):

            for j in range(i + 1, n):

                # Adjacent edges share endpoints

                if j == i + 1:
                    continue

                if i == 0 and j == n - 1:
                    continue

                a, b = edges[i]
                c, d = edges[j]

                if self.segments_intersect(
                    a, b, c, d
                ):

                    return False

        return True


    # ======================================
    # Update Sector Parent Relationships
    # ======================================

    def update_sector_parents(self):

        for sector in self.sectors:

            candidates = []

            for other in self.sectors:

                # Ignore itself

                if sector.sector_id == other.sector_id:
                    continue

                # Parent must be larger

                if self.polygon_area(
                    other.points
                ) <= self.polygon_area(
                    sector.points
                ):
                    continue

                # Boundaries cannot intersect

                if self.polygons_intersect(
                    sector.points,
                    other.points
                ):
                    continue

                # Every vertex must be inside

                if all(

                    self.point_in_polygon(
                        p,
                        other.points
                    )

                    for p in sector.points

                ):

                    candidates.append(other)

            # Select smallest containing sector

            if candidates:

                parent = min(

                    candidates,

                    key=lambda s:
                        self.polygon_area(s.points)
                )

                sector.parent_id = parent.sector_id

            else:

                sector.parent_id = None


    # ======================================
    # Finish Sector
    # ======================================

    def finish_sector(self, event=None):

        if self.mode != "sector":
            return

        # Validate polygon

        if not self.valid_polygon(
            self.sector_points
        ):

            self.update_status(
                "Invalid sector polygon"
            )

            return

        # Prevent partially overlapping sectors

        for other in self.sectors:

            if self.polygons_intersect(
                self.sector_points,
                other.points
            ):

                self.update_status(
                    "Sector boundaries cannot intersect"
                )

                return

        # Create sector

        sector = Sector(

            sector_id=self.next_sector_id,

            points=self.sector_points.copy()
        )

        self.next_sector_id += 1

        self.sectors.append(sector)

        # Clear temporary graphics

        self.cancel_sector()

        # Detect nested sectors

        self.update_sector_parents()

        # Redraw

        self.draw_sectors()

        self.update_status(

            f"Sector {sector.sector_id} created | "

            f"Parent: {sector.parent_id}"
        )


    # ======================================
    # Cancel Unfinished Sector
    # ======================================

    def cancel_sector(self, event=None):

        for point_id in self.sector_point_ids:

            self.canvas.delete(point_id)

        for wall_id in self.sector_wall_ids:

            self.canvas.delete(wall_id)

        self.sector_points.clear()

        self.sector_point_ids.clear()

        self.sector_wall_ids.clear()


    def cancel_drawing(self, event=None):

        self.cancel_sector()

        self.current_group = None

        self.update_status("Drawing cancelled")


    # ======================================
    # Draw All Sectors
    # ======================================

    def draw_sectors(self):

        self.canvas.delete("sector")

        # Draw largest sectors first

        ordered = sorted(

            self.sectors,

            key=lambda s:
                self.polygon_area(s.points),

            reverse=True
        )

        for sector in ordered:

            coordinates = []

            for x, y in sector.points:

                coordinates.extend([

                    x * GRID_SIZE,

                    y * GRID_SIZE
                ])

            color = SECTOR_COLORS[

                sector.sector_id % len(SECTOR_COLORS)
            ]

            # Selected sector outline

            if sector is self.selected_sector:

                outline = "orange"
                width = 5

            else:

                outline = "black"
                width = 3

            # Draw polygon

            self.canvas.create_polygon(

                coordinates,

                fill=color,

                outline=outline,

                width=width,

                tags="sector"
            )

            # Display sector information near a vertex

            x, y = sector.points[0]

            self.canvas.create_text(

                x * GRID_SIZE + 8,

                y * GRID_SIZE + 8,

                anchor="nw",

                text=(
                    f"Sector {sector.sector_id}\n"
                    f"Parent: {sector.parent_id}\n"
                    f"F: {sector.floor_height} "
                    f"C: {sector.ceiling_height}"
                ),

                font=("Arial", 10, "bold"),

                tags="sector"
            )

        # Put sectors behind independent walls

        self.canvas.tag_lower("sector")

        # Keep grid visible

        self.canvas.tag_raise("grid", "sector") \
            if self.sectors else None

        self.draw_player()


    # ======================================
    # Select Sector
    # ======================================

    def select_sector(self, point):

        candidates = []

        for sector in self.sectors:

            if self.point_in_polygon(
                point,
                sector.points
            ):

                candidates.append(sector)

        # Select smallest containing sector

        if candidates:

            self.selected_sector = min(

                candidates,

                key=lambda s:
                    self.polygon_area(s.points)
            )

            self.update_status(

                f"Selected sector "
                f"{self.selected_sector.sector_id}"
            )

        else:

            self.selected_sector = None

            self.update_status("No sector selected")

        self.draw_sectors()


    # ======================================
    # Edit Sector Height
    # ======================================

    def edit_sector_height(self):

        if self.selected_sector is None:

            self.update_status(
                "Select a sector first using D"
            )

            return

        sector = self.selected_sector

        floor = simpledialog.askfloat(

            "Floor Height",

            f"Sector {sector.sector_id} floor height:",

            initialvalue=sector.floor_height,

            parent=self.root
        )

        if floor is None:
            return

        ceiling = simpledialog.askfloat(

            "Ceiling Height",

            f"Sector {sector.sector_id} ceiling height:",

            initialvalue=sector.ceiling_height,

            parent=self.root
        )

        if ceiling is None:
            return

        if ceiling <= floor:

            self.update_status(
                "Ceiling must be higher than floor"
            )

            return

        sector.floor_height = floor

        sector.ceiling_height = ceiling

        self.draw_sectors()

        self.update_status(
            f"Sector {sector.sector_id} height updated"
        )


    # ======================================
    # Undo
    # ======================================

    def undo(self, event=None):

        # ==================================
        # Sector Undo
        # ==================================

        if self.mode == "sector":

            # Undo unfinished sector point

            if self.sector_points:

                self.sector_points.pop()

                point_id = self.sector_point_ids.pop()

                self.canvas.delete(point_id)

                if self.sector_wall_ids:

                    wall_id = self.sector_wall_ids.pop()

                    self.canvas.delete(wall_id)

                self.update_status(
                    "Sector point removed"
                )

            # Undo completed sector

            elif self.sectors:

                sector = self.sectors.pop()

                self.selected_sector = None

                self.update_sector_parents()

                self.draw_sectors()

                self.update_status(
                    f"Sector {sector.sector_id} removed"
                )

            return "break"

        # ==================================
        # Wall Undo
        # ==================================

        if self.mode != "wall":
            return "break"

        if not self.groups:

            self.update_status("Nothing to undo")

            return "break"

        group = self.groups[-1]

        if group.point_ids:

            point_id = group.point_ids.pop()

            self.canvas.delete(point_id)

            group.points.pop()

        if group.wall_ids:

            wall_id = group.wall_ids.pop()

            self.canvas.delete(wall_id)

        if not group.points:

            self.groups.pop()

            self.current_group = None

        else:

            self.current_group = group

        self.update_status("Wall undo completed")

        return "break"


    # ======================================
    # Export Map
    # ======================================

    def export_map(self, event=None):

        filename = "map.txt"

        root = ET.Element("map")

        # ==================================
        # Independent Walls
        # ==================================

        walls_element = ET.SubElement(
            root,
            "walls"
        )

        for group in self.groups:

            for i in range(len(group.points) - 1):

                x0, y0 = group.points[i]

                x1, y1 = group.points[i + 1]

                ET.SubElement(

                    walls_element,

                    "wall",

                    x0=str(x0),
                    y0=str(y0),

                    x1=str(x1),
                    y1=str(y1)
                )

        # ==================================
        # Sectors
        # ==================================

        sectors_element = ET.SubElement(
            root,
            "sectors"
        )

        for sector in self.sectors:

            parent = (

                sector.parent_id

                if sector.parent_id is not None

                else -1
            )

            sector_element = ET.SubElement(

                sectors_element,

                "sector",

                id=str(sector.sector_id),

                parent=str(parent),

                floor=str(sector.floor_height),

                ceiling=str(sector.ceiling_height)
            )

            # Export closed polygon walls

            for start, end in self.polygon_edges(
                sector.points
            ):

                x0, y0 = start

                x1, y1 = end

                ET.SubElement(

                    sector_element,

                    "wall",

                    x0=str(x0),
                    y0=str(y0),

                    x1=str(x1),
                    y1=str(y1)
                )

        # ==================================
        # Player
        # ==================================

        x, y = self.player_position

        ET.SubElement(

            root,

            "player",

            x=str(x),

            y=str(y),

            angle=str(self.player_angle)
        )

        # ==================================
        # Write File
        # ==================================

        tree = ET.ElementTree(root)

        ET.indent(tree, space="    ")

        tree.write(
            filename,
            encoding="utf-8",
            xml_declaration=False
        )

        self.update_status(
            f"Map exported to {filename}"
        )

        return "break"


# ==========================================
# Main
# ==========================================

if __name__ == "__main__":

    root = tk.Tk()

    editor = MapEditor(root)

    root.mainloop()