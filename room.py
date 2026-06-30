from treasure_runner.bindings import lib, RoomTileType, room_classify_tile_wrapper, Status
from treasure_runner.models.exceptions import StatusError

class Room:
    def __init__(self, ptr):
        self._room = ptr

    @property
    def height(self):
        return lib.room_get_height(self._room)

    @property
    def width(self):
        return lib.room_get_width(self._room)

    @property
    def id(self):
        return lib.room_get_id(self._room)

    @property
    def ptr(self):
        return self._room

    @property
    def treasure_count(self):
        return lib.room_get_treasure_count(self._room)

    def get_tile(self, x: int, y: int):
        tile_type, out_id = room_classify_tile_wrapper(self._room, x, y)
        return RoomTileType(tile_type), out_id

    def reset(self, player, initial_player):
        status = lib.room_reset(
            self._room,
            player.get_ptr(),
            initial_player.get_ptr(),
        )
        if status != Status.OK:
            raise StatusError(status)
        return status
