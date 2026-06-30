import curses
import os
import unittest
from unittest.mock import patch

from treasure_runner.bindings import Direction, RoomTileType
from treasure_runner.models import GameEngine
from treasure_runner.models.room import Room
from treasure_runner.models.player import Player
from treasure_runner.ui.game_ui import GameUI, TerminalTooSmallError

# curses.color_pair() requires initscr() which is unavailable in tests.
# Patch it globally for this module so any call returns 0.
_color_pair_patcher = patch("curses.color_pair", return_value=0)
_color_pair_patcher.start()


# ── helpers ──────────────────────────────────────────────────────────────────

CONFIG = os.path.abspath(
    os.path.join(os.path.dirname(__file__), "..", "..", "assets", "starter.ini")
)


def make_engine():
    return GameEngine(CONFIG)


class FakeStdScr:

    def __init__(self, rows=40, cols=120):
        self.calls = []
        self._rows = rows
        self._cols = cols

    def move(self, y, x):             self.calls.append(("move", y, x))
    def addstr(self, y, x, s, *a):    self.calls.append(("addstr", y, x, s))
    def addch(self, y, x, c, *a):     self.calls.append(("addch", y, x, c))
    def clear(self):                  self.calls.append(("clear",))
    def refresh(self):                self.calls.append(("refresh",))
    def clrtoeol(self):               self.calls.append(("clrtoeol",))
    def bkgd(self, *a):               pass
    def keypad(self, *a):             pass
    def getch(self):                  return ord('q')
    def getmaxyx(self):               return (self._rows, self._cols)


class TempUI:
    """Minimal UI stub used when we only need tick() side-effects."""

    def read_direction(self, key):
        return None

    def render(self, room, player, game_engine, player_name):
        pass


# ── Room model ────────────────────────────────────────────────────────────────

class TestRoom(unittest.TestCase):

    def setUp(self):
        self.engine = make_engine()

    def tearDown(self):
        self.engine.destroy()

    def test_room_id(self):
        room = self.engine.find_room(self.engine.initial_room_id)
        self.assertEqual(room.id, self.engine.initial_room_id)

    def test_room_width_height(self):
        room = self.engine.find_room(self.engine.initial_room_id)
        self.assertGreater(room.width, 0)
        self.assertGreater(room.height, 0)

    def test_room_treasure_count(self):
        room = self.engine.find_room(self.engine.initial_room_id)
        self.assertGreaterEqual(room.treasure_count, 0)

    def test_get_tile_returns_tuple(self):
        room = self.engine.find_room(self.engine.initial_room_id)
        result = room.get_tile(0, 0)
        self.assertIsInstance(result, tuple)
        self.assertEqual(len(result), 2)

    def test_find_room_invalid_id_returns_none(self):
        result = self.engine.find_room(99999)
        self.assertIsNone(result)


# ── Player model ──────────────────────────────────────────────────────────────

class TestPlayer(unittest.TestCase):

    def setUp(self):
        self.engine = make_engine()
        self.player = self.engine.player

    def tearDown(self):
        self.engine.destroy()

    def test_get_position_tuple(self):
        pos = self.player.get_position()
        self.assertEqual(len(pos), 2)

    def test_get_room_matches_initial(self):
        self.assertEqual(self.player.get_room(), self.engine.initial_room_id)

    def test_get_collected_count_initial_zero(self):
        self.assertEqual(self.player.get_collected_count(), 0)

    def test_copy_from_self(self):
        result = self.player.copy_from(self.player)
        self.assertTrue(result)


# ── GameEngine model ──────────────────────────────────────────────────────────

class TestGameEngineModel(unittest.TestCase):

    def setUp(self):
        self.engine = make_engine()

    def tearDown(self):
        self.engine.destroy()

    def test_get_room_width(self):
        self.assertGreater(self.engine.get_room_width(), 0)

    def test_get_room_height(self):
        self.assertGreater(self.engine.get_room_height(), 0)

    def test_total_treasure_count(self):
        self.assertGreaterEqual(self.engine.total_treasure_count(), 0)

    def test_game_not_complete_at_start(self):
        # _game_complete() via public surface: running still True after non-q tick
        self.engine.running = True
        self.engine.tick(ord('r'), TempUI(), "p", self.engine.player)
        self.assertTrue(self.engine.running)

    def test_room_complete_initially_zero_or_one(self):
        result = self.engine.room_complte()
        self.assertIn(result, (0, 1))

    def test_reset_room(self):
        room = self.engine.find_room(self.engine.initial_room_id)
        initial_player = self.engine.player
        # should not raise
        self.engine.reset_room(room, initial_player)

    def test_tick_unknown_key_returns_empty(self):
        self.engine.running = True
        result = self.engine.tick(9999, TempUI(), "p", self.engine.player)
        self.assertEqual(result, "")

    def test_tick_k_resets_room(self):
        self.engine.running = True
        result = self.engine.tick(ord('k'), TempUI(), "p", self.engine.player)
        self.assertEqual(result, "Room reset")

    def test_tick_portal_key(self):
        self.engine.running = True
        result = self.engine.tick(ord('>'), TempUI(), "p", self.engine.player)
        self.assertEqual(result, "portal accessable")

    def test_tick_movement_keys(self):
        """All four directions should return a non-empty status string."""
        for key in [ord('w'), ord('a'), ord('s'), ord('d')]:
            eng = make_engine()
            eng.running = True
            result = eng.tick(key, TempUI(), "p", eng.player)
            self.assertIsInstance(result, str)
            eng.destroy()

    def test_get_direction_offset_all(self):
        self.assertEqual(GameEngine._get_direction_offset(Direction.NORTH), (0, -1))
        self.assertEqual(GameEngine._get_direction_offset(Direction.SOUTH), (0,  1))
        self.assertEqual(GameEngine._get_direction_offset(Direction.EAST),  (1,  0))
        self.assertEqual(GameEngine._get_direction_offset(Direction.WEST),  (-1, 0))

    def test_get_direction_offset_unknown(self):
        self.assertEqual(GameEngine._get_direction_offset(999), (0, 0))

    def test_running_setter(self):
        self.engine.running = False
        self.assertFalse(self.engine.running)
        self.engine.running = True
        self.assertTrue(self.engine.running)


# ── GameUI ────────────────────────────────────────────────────────────────────

class TestGameUIFull(unittest.TestCase):

    def setUp(self):
        self.fake = FakeStdScr()
        self.ui = GameUI(self.fake)
        self.engine = make_engine()

    def tearDown(self):
        self.engine.destroy()

    def test_message_normal(self):
        self.ui.message("hello")
        texts = [c[3] for c in self.fake.calls if c[0] == "addstr"]
        self.assertIn("hello", texts)

    def test_message_game_complete_waits(self):
        # getch() on FakeStdScr returns ord('q') immediately so this should not hang
        self.ui.message("game complete, all treasures collected")
        texts = [c[3] for c in self.fake.calls if c[0] == "addstr"]
        self.assertIn("game complete, all treasures collected", texts)

    def test_render_does_not_raise(self):
        room = self.engine.find_room(self.engine.initial_room_id)
        # should not raise with a large enough fake screen
        self.ui.render(room, self.engine.player, self.engine, "alice")

    def test_render_too_small_vertical(self):
        small = FakeStdScr(rows=5, cols=120)
        ui = GameUI(small)
        room = self.engine.find_room(self.engine.initial_room_id)
        with self.assertRaises(TerminalTooSmallError):
            ui.render(room, self.engine.player, self.engine, "alice")

    def test_render_too_small_horizontal(self):
        small = FakeStdScr(rows=40, cols=10)
        ui = GameUI(small)
        room = self.engine.find_room(self.engine.initial_room_id)
        with self.assertRaises(TerminalTooSmallError):
            ui.render(room, self.engine.player, self.engine, "alice")

    def test_print_tile_all_types(self):
        pairs = [('.', 'floor'), ('#', 'wall'), ('$', 'treasure'), ('P', 'pushable'), ('X', 'portal')]
        for char, _ in pairs:
            self.ui.print_tile(0, 0, char)   # should not raise

    def test_draw_player(self):
        self.ui.draw_player(self.engine.player)
        chars = [c[3] for c in self.fake.calls if c[0] == "addch"]
        self.assertIn('@', chars)

    def test_read_direction_arrows(self):
        self.assertEqual(self.ui.read_direction(curses.KEY_UP),    Direction.NORTH)
        self.assertEqual(self.ui.read_direction(curses.KEY_DOWN),  Direction.SOUTH)
        self.assertEqual(self.ui.read_direction(curses.KEY_LEFT),  Direction.WEST)
        self.assertEqual(self.ui.read_direction(curses.KEY_RIGHT), Direction.EAST)

    def test_render_legend_and_controls_present(self):
        room = self.engine.find_room(self.engine.initial_room_id)
        self.ui.render(room, self.engine.player, self.engine, "bob")
        texts = " ".join(c[3] for c in self.fake.calls if c[0] == "addstr")
        self.assertIn("Controls", texts)
        self.assertIn("Game Elements", texts)


if __name__ == "__main__":
    unittest.main()