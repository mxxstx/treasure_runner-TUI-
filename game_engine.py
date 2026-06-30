import ctypes

from treasure_runner.bindings import lib, GameEngine as CGameEngine, Status, RoomTileType, Direction
from treasure_runner.models.player import Player
from treasure_runner.models.exceptions import StatusError
from treasure_runner.models.room import Room


class GameEngine:
    def __init__(self, config_path: str):
        self._eng = CGameEngine()
        self._running = True
        self.player_treasure_collect_room = 0

        status = lib.game_engine_create(
            config_path.encode("utf-8"),
            ctypes.byref(self._eng),
        )

        if status != Status.OK:
            raise StatusError(status)
        player_ptr = lib.game_engine_get_player(self._eng)
        self._player = Player(player_ptr)
    @property
    def initial_room_id(self) -> int:
        return lib.game_engine_get_initial_room_id(self._eng)

    def destroy(self):
        if self._eng:
            lib.game_engine_destroy(self._eng)
            self._eng = None

    def render_current_room(self):
        buffer = ctypes.c_char_p()

        status = lib.game_engine_render_current_room(
            self._eng,
            ctypes.byref(buffer),
        )

        if status != Status.OK:
            raise StatusError(status)

        result = ctypes.string_at(buffer).decode("utf-8")
        lib.game_engine_free_string(buffer)
        return result

    @property
    def player(self):
        return self._player

    def move_player(self, direction)->int:
        status = lib.game_engine_move_player(self._eng, direction)
        if status == Status.ROOM_IMPASSABLE:
            return -1
        if status != Status.OK:
            return -1
        return 1

    def get_room_count(self):
        count = ctypes.c_int()

        status = lib.game_engine_get_room_count(
            self._eng,
            ctypes.byref(count),
        )

        if status != Status.OK:
            raise StatusError(status)

        return count.value

    def get_room_dimensions(self):
        width = ctypes.c_int()
        height = ctypes.c_int()

        status = lib.game_engine_get_room_dimensions(
            self._eng,
            ctypes.byref(width),
            ctypes.byref(height),
        )

        if status != Status.OK:
            raise StatusError(status)

        return width.value, height.value

    def get_room_width(self):
        width, _ = self.get_room_dimensions()
        return width

    def get_room_height(self):
        _, height = self.get_room_dimensions()
        return height

    def reset(self):
        status = lib.game_engine_reset(self._eng)

        if status != Status.OK:
            raise StatusError(status)

    # a3 implementations:

    @property
    def running(self) -> bool:
        return self._running

    @running.setter
    def running(self, value):
        self._running = value

    def _handle_quit(self, key: int) -> bool:
        if key == ord('q'):
            return True
        return False

    def _handle_reset(self, key: int) -> bool:
        if key == ord('r'):
            self.reset()
            return True
        return False

    def find_room(self, room_id: int):
        room_ptr = lib.game_engine_find_room_by_id(self._eng, room_id)

        if not room_ptr:
            return None

        return Room(room_ptr)

    def reset_room(self, room, initial_player):
        return room.reset(self.player, initial_player)

    def tick(self, key: int, game_ui, player_name, initial_player) -> str:

        if self._handle_quit(key):
            self._running = False
            return "Quit"

        control_msg = self._try_handle_controls(key, game_ui, player_name, initial_player)
        if control_msg is not None:
            return control_msg

        direction = game_ui.read_direction(key)
        if direction is None:
            return ""

        before = {
            "room": self.player.get_room(),
            "count": self.player.get_collected_count(),
            "current_room": self.find_room(self.player.get_room()),
        }

        return self._tick_move(direction, game_ui, player_name, before, initial_player)

    def _try_handle_controls(self, key, game_ui, player_name, initial_player):

        if self._handle_reset(key):
            game_ui.render(self.find_room(self.initial_room_id), self.player, self, player_name)
            return "Reset world"

        if self._game_complete():
            self._running = False
            return "game complete, all treasures collected"

        if key == ord("k"):
            current_room = self.find_room(self.player.get_room())
            self.reset_room(current_room, initial_player)
            room_to_render = self.find_room(self.player.get_room())
            game_ui.render(room_to_render, self.player, self, player_name)
            return "Room reset"

        if key == ord(">"):
            lib.game_engine_set_portal_travel(True)
            return "portal accessable"

        return None

    def _tick_move(self, direction, game_ui, player_name, before, initial_player):
        #position[] is self.player.get_position()
        #offset[] is self._get_direction_offset(direction)
        new_x, new_y = self.player.get_position()[0] + self._get_direction_offset(direction)[0], self.player.get_position()[1] + self._get_direction_offset(direction)[1]

        current_room = before["current_room"]
        if current_room is None:
            return ""

        tile_type, _ = current_room.get_tile(new_x, new_y)

        if self.move_player(direction) == -1:
            return "Can't go that way"

        if tile_type != RoomTileType.PORTAL:
            lib.game_engine_set_portal_travel(False)

        return self._handle_move_result(game_ui, player_name, before, initial_player, tile_type)

    @staticmethod
    def _get_direction_offset(direction):
        offsets = {
            Direction.NORTH: (0, -1),
            Direction.SOUTH: (0, 1),
            Direction.EAST: (1, 0),
            Direction.WEST: (-1, 0),
        }
        return offsets.get(direction, (0, 0))

    def _handle_move_result(self, game_ui, player_name, before, initial_player, tile_type):
        current_room = self.find_room(self.player.get_room())
        game_ui.render(current_room, self.player, self, player_name)

        if self.player.get_collected_count() > before["count"]:
            self.player_treasure_collect_room += 1
            return "Picked up treasure"

        if self.player.get_room() != before["room"]:
            self.player_treasure_collect_room = 0
            initial_player.copy_from(self.player)
            return "Took portal"

        if tile_type == RoomTileType.PUSHABLE:
            return "Pushed obstacle"

        return "Moved"

    def total_treasure_count(self) -> int:
        return lib.game_engine_get_total_treasure_count(self._eng)

    def _game_complete(self) -> bool:
        return self.total_treasure_count() == self.player.get_collected_count()

    def room_complte(self)->int:
        current_room = self.find_room(self.player.get_room())
        completed = 0
        if self.player_treasure_collect_room == current_room.treasure_count:
            completed = 1
        return completed
