import ctypes

from treasure_runner.bindings.bindings import lib
from treasure_runner.models.exceptions import GameEngineError


class Player:
    def __init__(self, player_ptr):
        self._player_ptr = player_ptr

    def get_room(self) -> int:
        return lib.player_get_room(self._player_ptr)

    def get_position(self) -> tuple:
        x = ctypes.c_int()
        y = ctypes.c_int()
        lib.player_get_position(self._player_ptr, ctypes.byref(x), ctypes.byref(y))
        return (x.value, y.value)

    def get_collected_count(self) -> int:
        return lib.player_get_collected_count(self._player_ptr)

    def has_collected_treasure(self, treasure_id):
        return lib.player_has_collected_treasure(self._player_ptr, treasure_id)

    def get_collected_treasures(self):
        count = ctypes.c_int()

        treasures_ptr = lib.player_get_collected_treasures(
            self._player_ptr,
            ctypes.byref(count)
        )
        treasures = []
        for i in range(count.value):
            treasure = treasures_ptr[i].contents

            treasures.append({
                "id": treasure.id,
                "name": treasure.name.decode("utf-8") if treasure.name else None,
                "x": treasure.x,
                "y": treasure.y,
                "collected": treasure.collected,
            })

        return treasures

    @property
    def ptr(self):
        return self._player_ptr

    def get_ptr(self):
        return self._player_ptr

    def copy_from(self, other):
        status = lib.player_copy(self._player_ptr, other.ptr)
        if status != 0:
            raise GameEngineError(f"player_copy failed with status {status}")

        return True

    # Backward-compatible alias
    def player_copy(self, other):
        return self.copy_from(other)
    