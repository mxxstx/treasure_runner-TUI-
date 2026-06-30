import curses
from treasure_runner.bindings import GameEngine
from treasure_runner.bindings import Player
from treasure_runner.bindings import Direction
from treasure_runner.bindings import RoomTileType

# IMPORTANT I have used some of the examples from class(LAB5 pdf) to aid in the design of my UI



TILE_CHARS = {
    RoomTileType.FLOOR:    '.',
    RoomTileType.WALL:     '#',
    RoomTileType.TREASURE: '$',
    RoomTileType.PUSHABLE: 'P',
    RoomTileType.PORTAL:   'X',
    RoomTileType.INVALID:  '?',
}

GAME_ELEMENTS = [
    "Game Elements:",
    "@ - player",
    ". - floor",
    "# - wall",
    "$ - treasure",
    "O - obstacle",
    "X - portal",
]


class TerminalTooSmallError(Exception):
    pass

class GameUI:
    COLOR_DEFAULT = 10

    def __init__(self, stdscr):
        self._stdscr = stdscr

    def _clear_screen(self):
        self._stdscr.clear()
        self._stdscr.refresh()

    def init_screen(self):
        curses.start_color()
        curses.curs_set(0)
        curses.use_default_colors()
        self._init_colors()
        self._stdscr.bkgd(' ', curses.color_pair(self.COLOR_DEFAULT))
        curses.cbreak()
        curses.noecho()
        self._stdscr.keypad(True)
        self._clear_screen()

    @classmethod
    def _init_colors(cls):
        try:
            curses.init_pair(RoomTileType.FLOOR,    curses.COLOR_WHITE,  curses.COLOR_BLACK)
            curses.init_pair(RoomTileType.WALL,     curses.COLOR_BLUE,   curses.COLOR_BLACK)
            curses.init_pair(RoomTileType.TREASURE, curses.COLOR_YELLOW, curses.COLOR_BLACK)
            curses.init_pair(RoomTileType.PUSHABLE, curses.COLOR_RED,    curses.COLOR_BLACK)
            curses.init_pair(RoomTileType.PORTAL,   curses.COLOR_GREEN,  curses.COLOR_BLACK)
        except curses.error:
            pass

    def print_tile(self, pos_y, pos_x, tile):
        current_tile = RoomTileType.FLOOR  # default
        if tile == '#':
            current_tile = RoomTileType.WALL       # 1
        elif tile == '$':
            current_tile = RoomTileType.TREASURE   # 4
        elif tile == 'P':
            current_tile = RoomTileType.PUSHABLE   # 3
            tile = 'O'  # display obstacle instead of P
        elif tile == 'X':
            current_tile = RoomTileType.PORTAL     # 5
        self._stdscr.addch(pos_y, pos_x, tile, curses.color_pair(current_tile))

    def draw_player(self, player):
        pos = player.get_position()
        self._stdscr.addch(pos[0], pos[1], '@', curses.color_pair(2))
        self._stdscr.refresh()

    MAP_Y = 4
    MAP_X = 2

    def render(self, room, _player, game_engine, player_name) -> None:
        self._stdscr.clear()
        self._stdscr.move(0, 0)
        # message bar is handled by `message()` in tick loop

        self._room_message(f"Room: {room.id}")
        self._name_message(f"name: {player_name}")

        rendered = game_engine.render_current_room()
        lines = rendered.split('\n')

        max_y, max_x = self._stdscr.getmaxyx()
        self._title_message(max_y)
        self._email_message(max_y,max_x)
        self._validate_screen_size(room, max_y, max_x)
        self._render_room_map(lines, self.MAP_Y, self.MAP_X)
        self._render_legend(room, max_y, max_x, self.MAP_Y)
        self._render_controls(room, self.MAP_Y, self.MAP_X, max_y)

        # player status line is rendered in run_game.py with explicit values
        self._stdscr.refresh()

    def _validate_screen_size(self, room, max_y, max_x):
        if self.MAP_Y + room.height + 3 > max_y:
            raise TerminalTooSmallError("terminal too small vertically")
        if self.MAP_X + room.width + 20 > max_x:
            raise TerminalTooSmallError("terminal too small horizontally")

    def _render_room_map(self, lines, map_y, map_x):
        for y, line in enumerate(lines):
            for x, char in enumerate(line):
                if char not in {'\n', ''}:
                    self.print_tile(map_y + y, map_x + x, char)

    def _render_legend(self, room, max_y, max_x, map_y):
        legend_x = 2 + room.width + 6
        legend_y = map_y

        for i, line in enumerate(GAME_ELEMENTS):
            if legend_y + i < max_y and legend_x + len(line) < max_x:
                self._stdscr.addstr(legend_y + i, legend_x, line)

    def _render_controls(self, room, map_y, map_x, max_y):
        controls_y = map_y + room.height + 2
        controls_text = (
            "Controls: wasd/Arrows is Move | q is Quit | r is Reset "
            "| > is Use Portal | k is reset current room"
        )
        if controls_y < max_y:
            self._stdscr.addstr(controls_y, map_x, controls_text)

    # mapping
    def read_direction(self, key: int):
        mapping = {
            ord('w'): Direction.NORTH,
            ord('s'): Direction.SOUTH,
            ord('a'): Direction.WEST,
            ord('d'): Direction.EAST,
            curses.KEY_UP:    Direction.NORTH,
            curses.KEY_DOWN:  Direction.SOUTH,
            curses.KEY_LEFT:  Direction.WEST,
            curses.KEY_RIGHT: Direction.EAST,
        }
        return mapping.get(key)

    # messages

    def message(self, msg: str) -> None:
        self._stdscr.clrtoeol()
        self._stdscr.addstr(0, 2, msg)
        self._stdscr.refresh()
        if msg == "game complete, all treasures collected":
            self._stdscr.getch()

    def _room_message(self, msg: str) -> None:
        self._stdscr.addstr(1, 2,msg)
        self._stdscr.refresh()

    def _name_message(self, msg: str) -> None:
        self._stdscr.move(1, 10)
        self._stdscr.clrtoeol()
        self._stdscr.addstr(1, 15, msg)
        self._stdscr.refresh()

    def _title_message(self,bottom_left_y)->None:
        self._stdscr.addstr(bottom_left_y - 2, 2, "treasure runner game")
    def _email_message(self,bottom_right_y, bottom_right_x)->None:
        self._stdscr.addstr(bottom_right_y - 2, bottom_right_x//2, "mahmed61@uoguelph.ca")
