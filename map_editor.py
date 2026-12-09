"""DOOM Map Editor — Windows and macOS

SETUP (Python 3.10 or newer)
Windows: install Python from https://www.python.org/downloads/ with Tcl/Tk
         enabled. In PowerShell or Command Prompt, run:
             py -m tkinter
             py map_editor.py
macOS:   use a Python installation with Tkinter, for example:
             brew install python@3.13 python-tk@3.13
             python3.13 map_editor.py

CONTROLS
Left click          Add a point / connect a wall
Right click         Finish an open sector (including a single wall)
Enter               Close a sector (at least three points)
Click first point   Close a sector
Arrow keys          Move player
Q / E               Rotate player counterclockwise / clockwise
Ctrl+Z / Cmd+Z      Undo
Sector dropdown     Select an existing sector or new sector defaults
Apply properties    Set floor, ceiling and color for the selected sector
Ctrl+S / Cmd+S      Export map.h (next to this script; overwrites old file)

C INTEGRATION
Include map.h in one C source file after your sector_t and player_t typedefs
and the declaration or definition of init_wall(x0, y0, x1, y1).
Call init_all_sectors() and init_player() during startup.
Each sector supports up to 8 walls; nested sectors use the same array.
Coordinates use grid units, Y increases downward, and angles are in degrees.
Angle 0 points right; positive angles rotate counterclockwise on the screen.
"""

import tkinter as tk
from tkinter import ttk, messagebox
import math
from pathlib import Path
from dataclasses import dataclass, field


# ==========================================
# Configuration
# ==========================================

WINDOW_WIDTH = 800
WINDOW_HEIGHT = 600
GRID_SIZE = 25
COLORS = {"BLUE": "blue", "RED": "red", "GREEN": "green", "PINK": "hot pink", "WHITE": "gray", "BLACK": "black", "YELLOW": "gold", "CYAN": "cyan"}

def signed_area(points):
    total = 0
    for i, (x0, y0) in enumerate(points):
        x1, y1 = points[(i + 1) % len(points)]
        total += x0 * y1 - x1 * y0
    return total / 2


def wind_points(points):
    area = signed_area(points)
    if area == 0:                       # degenerate (all points collinear)
        return list(points)
    if (area < 0) != 0:
        return points[::-1]
    return list(points)


# ==========================================
# Data Structures
# ==========================================

@dataclass
class Sector:

    points: list[tuple[int, int]] = field(default_factory=list)

    point_ids: list[int] = field(default_factory=list)

    wall_ids: list[int] = field(default_factory=list)

    closed: bool = False
    floor: int = 0
    ceiling: int = 1
    color: str = "BLUE"


# ==========================================
# Map Editor
# ==========================================

class MapEditor:

    def __init__(self, root):

        self.root = root
        self.root.title("DOOM Map Editor")
        self.root.geometry(f"{WINDOW_WIDTH}x{WINDOW_HEIGHT + 110}")

        # Sector information
        self.sectors: list[Sector] = []
        self.current_sector = None

        # Player information
        self.player_position = (15, 15)
        self.player_angle = 0

        self.player_id = None
        self.direction_id = None

        # Display controls above the canvas.
        tk.Label(root, text="Left click: add wall | Right click: end sector | Enter: close sector",
                 anchor="w").pack(fill="x")
        tk.Label(root, text="Arrows: move | Q/E: rotate | Ctrl/Cmd+Z: undo | Ctrl/Cmd+S: export",
                 anchor="w").pack(fill="x")

        self.new_defaults = Sector()
        self.sector_var = tk.StringVar(value="New sector")
        self.floor_var = tk.StringVar(value="0")
        self.ceiling_var = tk.StringVar(value="1")
        self.color_var = tk.StringVar(value="BLUE")
        toolbar = ttk.Frame(root, padding=5)
        toolbar.pack(fill="x")
        ttk.Label(toolbar, text="Sector:").pack(side="left")
        self.sector_picker = ttk.Combobox(toolbar, textvariable=self.sector_var,
                                          values=["New sector"], state="readonly", width=12)
        self.sector_picker.pack(side="left", padx=4)
        self.sector_picker.bind("<<ComboboxSelected>>", self.load_properties)
        ttk.Label(toolbar, text="Floor:").pack(side="left")
        ttk.Entry(toolbar, textvariable=self.floor_var, width=6).pack(side="left", padx=4)
        ttk.Label(toolbar, text="Ceiling:").pack(side="left")
        ttk.Entry(toolbar, textvariable=self.ceiling_var, width=6).pack(side="left", padx=4)
        ttk.Label(toolbar, text="Color:").pack(side="left")
        ttk.Combobox(toolbar, textvariable=self.color_var, values=list(COLORS),
                     state="readonly", width=8).pack(side="left", padx=4)
        ttk.Button(toolbar, text="Apply", command=self.apply_properties).pack(side="left", padx=4)
        ttk.Button(toolbar, text="Export", command=self.export_map).pack(side="left")
        self.status = tk.StringVar(value="Select a sector to edit its properties.")
        ttk.Label(root, textvariable=self.status).pack(fill="x")

        # Create canvas
        self.canvas = tk.Canvas(
            root,
            width=WINDOW_WIDTH,
            height=WINDOW_HEIGHT,
            bg="white"
        )

        self.canvas.pack(fill="both", expand=True)

        self.draw_grid()
        self.draw_player()

        # Mouse controls
        self.canvas.bind("<Button-1>", self.on_click)
        self.canvas.bind("<Button-2>", self.stop_drawing)
        self.canvas.bind("<Button-3>", self.stop_drawing)
        if self.root.tk.call("tk", "windowingsystem") == "aqua":
            self.canvas.bind("<Control-Button-1>", self.stop_drawing)

        # Keyboard controls
        self.root.bind("<Control-z>", self.undo)
        self.root.bind("<Control-s>", self.export_map)

        # Command shortcuts are only available on macOS.
        if self.root.tk.call("tk", "windowingsystem") == "aqua":
            self.root.bind("<Command-z>", self.undo)
            self.root.bind("<Command-s>", self.export_map)
        self.root.bind("<Return>", self.close_sector)

        # Player movement
        self.root.bind("<Up>", self.move_player)
        self.root.bind("<Down>", self.move_player)
        self.root.bind("<Left>", self.move_player)
        self.root.bind("<Right>", self.move_player)

        # Player rotation
        self.root.bind("q", self.rotate_player)
        self.root.bind("e", self.rotate_player)


    def selected_sector(self):
        index = self.sector_picker.current() - 1
        return self.sectors[index] if 0 <= index < len(self.sectors) else self.new_defaults

    def refresh_sectors(self, selected=None):
        self.sector_picker.configure(values=["New sector"] +
                                     [f"Sector {i}" for i in range(len(self.sectors))])
        index = next((i for i, sector in enumerate(self.sectors) if sector is selected), -1)
        self.sector_picker.current(index + 1)
        self.load_properties()

    def load_properties(self, event=None):
        sector = self.selected_sector()
        self.floor_var.set(str(sector.floor))
        self.ceiling_var.set(str(sector.ceiling))
        self.color_var.set(sector.color)

    def apply_properties(self):
        try:
            floor = int(self.floor_var.get())
            ceiling = int(self.ceiling_var.get())
            if ceiling <= floor:
                raise ValueError("Ceiling must be greater than floor.")
        except ValueError as exc:
            messagebox.showerror("Invalid height", "Enter integer heights with ceiling greater than floor.")
            return False
        sector = self.selected_sector()
        sector.floor, sector.ceiling, sector.color = floor, ceiling, self.color_var.get()
        for wall_id in sector.wall_ids:
            self.canvas.itemconfigure(wall_id, fill=COLORS[sector.color])
        self.status.set(f"{self.sector_var.get()}: floor={floor}, ceiling={ceiling}, color={sector.color}")
        self.canvas.focus_set()
        return True

    # ======================================
    # Draw Grid
    # ======================================

    def draw_grid(self):

        for x in range(0, WINDOW_WIDTH, GRID_SIZE):

            self.canvas.create_line(
                x, 0, x, WINDOW_HEIGHT,
                fill="lightgray"
            )

        for y in range(0, WINDOW_HEIGHT, GRID_SIZE):

            self.canvas.create_line(
                0, y, WINDOW_WIDTH, y,
                fill="lightgray"
            )


    # ======================================
    # Snap to Grid
    # ======================================

    def snap_to_grid(self, x, y):

        grid_x = round(x / GRID_SIZE)
        grid_y = round(y / GRID_SIZE)

        grid_x = max(
            0, min(grid_x, WINDOW_WIDTH // GRID_SIZE - 1)
        )

        grid_y = max(
            0, min(grid_y, WINDOW_HEIGHT // GRID_SIZE - 1)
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

        if self.player_id is not None:
            self.canvas.delete(self.player_id)

        if self.direction_id is not None:
            self.canvas.delete(self.direction_id)

        x, y = self.player_position

        px = x * GRID_SIZE
        py = y * GRID_SIZE

        radius = 6

        self.player_id = self.canvas.create_oval(
            px - radius,
            py - radius,
            px + radius,
            py + radius,
            fill="blue",
            outline="white",
            width=2
        )

        # Angle 0 points right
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
    # Move Player
    # ======================================

    def move_player(self, event):
        if event.widget is not self.canvas and event.widget is not self.root:
            return

        x, y = self.player_position

        if event.keysym == "Up":
            y -= 1

        elif event.keysym == "Down":
            y += 1

        elif event.keysym == "Left":
            x -= 1

        elif event.keysym == "Right":
            x += 1

        x = max(
            0, min(x, WINDOW_WIDTH // GRID_SIZE - 1)
        )

        y = max(
            0, min(y, WINDOW_HEIGHT // GRID_SIZE - 1)
        )

        self.player_position = (x, y)

        self.draw_player()

        print(f"Player position: {self.player_position}")


    # ======================================
    # Rotate Player
    # ======================================

    def rotate_player(self, event):
        if event.widget is not self.canvas and event.widget is not self.root:
            return

        if event.keysym == "q":
            self.player_angle += 15

        elif event.keysym == "e":
            self.player_angle -= 15

        self.player_angle %= 360

        self.draw_player()

        print(f"Player angle: {self.player_angle}")


    # ======================================
    # Left Click: Add Sector Point
    # ======================================

    def on_click(self, event):

        if event.state & 0x0004:
            return

        self.canvas.focus_set()
        point = self.snap_to_grid(event.x, event.y)

        # Start a new sector
        if self.current_sector is None:

            if self.selected_sector() is self.new_defaults and not self.apply_properties():
                return
            self.current_sector = Sector(floor=self.new_defaults.floor,
                                         ceiling=self.new_defaults.ceiling,
                                         color=self.new_defaults.color)
            self.sectors.append(self.current_sector)
            self.refresh_sectors(self.current_sector)

        sector = self.current_sector

        # Click first point to close sector
        if len(sector.points) >= 3:

            if point == sector.points[0]:

                self.close_sector()

                return

        # Prevent duplicate consecutive points
        if sector.points and sector.points[-1] == point:
            return

        # Draw wall from previous point
        if sector.points:

            previous = sector.points[-1]

            wall_id = self.draw_wall(previous, point)

            sector.wall_ids.append(wall_id)
            self.canvas.itemconfigure(wall_id, fill=COLORS[sector.color])

        # Store new point
        point_id = self.draw_point(*point)

        sector.points.append(point)
        sector.point_ids.append(point_id)

        self.draw_player()

        print(f"Point added: {point}")


    # ======================================
    # Right Click: End Sector
    # ======================================

    def stop_drawing(self, event=None):

        self.current_sector = None

        self.refresh_sectors()
        print("Sector ended")

        return "break"


    # ======================================
    # Close Sector
    # ======================================

    def close_sector(self, event=None):
        if event is not None and event.widget not in (self.root, self.canvas):
            return

        sector = self.current_sector

        if sector is None:
            return

        if len(sector.points) < 3:

            print("At least three points are required")

            return

        # Connect last point to first point
        wall_id = self.draw_wall(
            sector.points[-1],
            sector.points[0]
        )

        sector.wall_ids.append(wall_id)
        self.canvas.itemconfigure(wall_id, fill=COLORS[sector.color])

        sector.closed = True

        self.current_sector = None

        self.draw_player()

        self.refresh_sectors()
        print("Sector closed")


    # ======================================
    # Undo
    # ======================================

    def undo(self, event=None):

        if not self.sectors:

            print("Nothing to undo")

            return

        sector = self.sectors[-1]

        # If sector is closed, undo closing wall
        if sector.closed:

            self.canvas.delete(sector.wall_ids.pop())

            sector.closed = False

            self.current_sector = sector
            self.refresh_sectors(sector)

            return

        # Remove last point
        if sector.points:

            sector.points.pop()

            self.canvas.delete(sector.point_ids.pop())

        # Remove last wall
        if sector.wall_ids:

            self.canvas.delete(sector.wall_ids.pop())

        # Remove empty sector
        if not sector.points:

            self.sectors.pop()

            self.current_sector = None

        else:

            self.current_sector = sector

        self.refresh_sectors(self.current_sector)
        print("Undo completed")


    # ======================================
    # Export Map to C Header
    # ======================================

    def export_map(self, event=None):

        if not self.apply_properties():
            return "break"

        filename = Path(__file__).resolve().with_name("map.h")

        sectors = []

        # Collect all sectors
        for sector in self.sectors:

            walls = []

            # Closed sectors are re-wound on export; open chains keep their entered order
            if sector.closed and len(sector.points) >= 3:
                pts = wind_points(sector.points)
            else:
                pts = sector.points

            walls = []

            # Collect connected walls
            for i in range(len(pts) - 1):
                x0, y0 = pts[i]
                x1, y1 = pts[i + 1]
                walls.append((x0, y0, x1, y1))

            # Add closing wall
            if sector.closed:
                x0, y0 = pts[-1]
                x1, y1 = pts[0]
                walls.append((x0, y0, x1, y1))

            # # Collect connected walls
            # for i in range(len(sector.points) - 1):

            #     x0, y0 = sector.points[i]
            #     x1, y1 = sector.points[i + 1]

            #     walls.append((x0, y0, x1, y1))

            # # Add closing wall
            # if sector.closed:

            #     x0, y0 = sector.points[-1]
            #     x1, y1 = sector.points[0]

            #     walls.append((x0, y0, x1, y1))

            # Ignore empty sectors
            if not walls:
                continue

            # Each sector supports a maximum of 8 walls
            if len(walls) > 8:

                print("Error: Sector has more than 8 walls")
                return

            sectors.append((sector, walls))

        if not sectors:
            print("Error: No sectors to export")
            return

        # Create C header file
        with open(filename, "w", encoding="utf-8", newline="\n") as file:

            file.write("#ifndef MAP_H\n")
            file.write("#define MAP_H\n\n")
            file.write('#include "VGA/vga16_graphics_v3.h"\n\n')

            # Number of sectors
            file.write(
                f"#define NUM_SECTORS {len(sectors)}\n\n"
            )

            # Declare sector array
            file.write(
                f"sector_t sector[NUM_SECTORS];\n\n"
            )

            file.write("player_t player;\n\n")

            # Initialization function
            file.write("void init_all_sectors(void)\n")
            file.write("{\n")

            for i, (sector, walls) in enumerate(sectors):

                file.write(f"    // Sector {i}\n")

                file.write(f"    sector[{i}].floor = {sector.floor};\n")

                file.write(f"    sector[{i}].ceiling = {sector.ceiling};\n")
                file.write(f"    sector[{i}].color = {sector.color};\n")

                file.write(
                    f"    sector[{i}].NumWalls = {len(walls)};\n"
                )

                # Initialize all 8 wall slots
                for j in range(8):

                    if j < len(walls):

                        x0, y0, x1, y1 = walls[j]

                    else:

                        x0, y0, x1, y1 = 0, 0, 0, 0

                    file.write(
                        f"    sector[{i}].wall[{j}] = "
                        f"init_wall({x0}, {y0}, {x1}, {y1});\n"
                    )

                file.write("\n")

            file.write("}\n\n")

            # Player initialization
            x, y = self.player_position
            file.write("void init_player(player_t *player)\n")
            file.write("{\n")
            file.write(f"    player->x = {x};\n")
            file.write(f"    player->y = {y};\n")
            file.write("    player->height = 1;\n")
            file.write(f"    player->angle = {self.player_angle};\n")
            file.write("}\n\n")

            file.write("#endif\n")

        print(f"Map exported to {filename}")

        return "break"


# ==========================================
# Main
# ==========================================



if __name__ == "__main__":

    root = tk.Tk()

    editor = MapEditor(root)

    root.mainloop()