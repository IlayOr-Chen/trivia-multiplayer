"""
Automated end-to-end integration test suite for the C++ Trivia multiplayer server.

Covers:
- Binary protocol framing ([1B opcode][4B big-endian length][UTF-8 JSON])
- v1.0.4 Regex signup validation and extended profile fields
- Authentication, duplicate login prevention, and logout
- Room lifecycle, capacity limits, and member auto-exit on admin close
- v4.0.0 Multiplayer gameplay: shared questions, answer submission, timeout handling,
  peer synchronization, ranked results, and SQLite statistics persistence
- v4.0.1 Bonuses: Add Question and Head-to-Head (1v1) matchmaking
- Graceful server shutdown via EXIT command

Uses only the Python standard library.
"""

import argparse
import json
import os
import socket
import struct
import subprocess
import sys
import tempfile
import time
import unittest

HOST = "127.0.0.1"
PORT = 5732
HEADER_FMT = "!BI"
HEADER_SIZE = 5

# Request opcodes
REQ_LOGOUT = 10
REQ_GET_ROOMS = 20
REQ_GET_PLAYERS = 30
REQ_GET_HIGH_SCORE = 40
REQ_GET_PERSONAL_STATS = 50
REQ_JOIN_ROOM = 60
REQ_CREATE_ROOM = 70
REQ_CLOSE_ROOM = 80
REQ_START_GAME = 90
REQ_GET_ROOM_STATE = 100
REQ_LEAVE_ROOM = 110
REQ_LEAVE_GAME = 120
REQ_GET_QUESTION = 130
REQ_SUBMIT_ANSWER = 140
REQ_SIGNUP = 150
REQ_GET_GAME_RESULTS = 160
REQ_ADD_QUESTION = 170
REQ_JOIN_HEAD_TO_HEAD = 180
REQ_LOGIN = 200

# Response opcodes
RES_LOGOUT = 11
RES_GET_ROOMS = 21
RES_GET_PLAYERS = 31
RES_GET_HIGH_SCORE = 41
RES_GET_PERSONAL_STATS = 51
RES_JOIN_ROOM = 61
RES_CREATE_ROOM = 71
RES_CLOSE_ROOM = 81
RES_START_GAME = 91
RES_GET_ROOM_STATE = 101
RES_LEAVE_ROOM = 111
RES_LEAVE_GAME = 121
RES_GET_QUESTION = 131
RES_SUBMIT_ANSWER = 141
RES_SIGNUP = 151
RES_GET_GAME_RESULTS = 161
RES_ADD_QUESTION = 171
RES_JOIN_HEAD_TO_HEAD = 181
RES_LOGIN = 201
RES_ERROR = 250

SERVER_EXECUTABLE = ""


class TriviaClientSession:
    """Minimal binary TCP client helper used to drive integration test scenarios."""

    def __init__(self) -> None:
        """
        Opens a TCP socket connected to the local Trivia server.

        Args:
            None.

        Returns:
            None.
        """
        self.sock = socket.create_connection((HOST, PORT), timeout=5)

    def send_recv(self, code: int, payload: dict | None = None) -> tuple[int, dict]:
        """
        Encodes and sends one binary protocol packet and reads the decoded JSON response.

        Args:
            code: 1-byte protocol request opcode.
            payload: Optional dictionary serialized as UTF-8 JSON (None for empty body).

        Returns:
            Tuple of (response_opcode, parsed_response_dict).
        """
        body = b"" if payload is None else json.dumps(payload).encode("utf-8")
        # Pack 1-byte unsigned opcode + 4-byte big-endian unsigned payload length.
        self.sock.sendall(struct.pack(HEADER_FMT, code, len(body)) + body)

        header = self._recv_exact(HEADER_SIZE)
        resp_code, length = struct.unpack(HEADER_FMT, header)
        raw_payload = self._recv_exact(length) if length > 0 else b""
        return resp_code, (json.loads(raw_payload.decode("utf-8")) if raw_payload else {})

    def _recv_exact(self, length: int) -> bytes:
        """
        Reads an exact number of bytes from the TCP stream across arbitrary packet boundaries.

        Args:
            length: Exact byte count required.

        Returns:
            Concatenated byte string of length ``length``.

        Raises:
            ConnectionError: If the peer closes the socket before ``length`` bytes arrive.
        """
        chunks = []
        remaining = length
        while remaining > 0:
            chunk = self.sock.recv(remaining)
            if not chunk:
                raise ConnectionError("Server closed connection unexpectedly.")
            chunks.append(chunk)
            remaining -= len(chunk)
        return b"".join(chunks)

    def close(self) -> None:
        """
        Closes the underlying TCP socket safely, suppressing OS errors on teardown.

        Args:
            None.

        Returns:
            None.
        """
        try:
            self.sock.close()
        except OSError:
            pass


class TriviaServerIntegrationTests(unittest.TestCase):
    """End-to-end tests executed against a live isolated Trivia server process."""

    server_proc: subprocess.Popen
    temp_dir: tempfile.TemporaryDirectory

    @classmethod
    def setUpClass(cls) -> None:
        """
        Launches Trivia.exe in an isolated temporary directory and waits for port 5732 readiness.

        Args:
            cls: Test class reference.

        Returns:
            None.
        """
        if not SERVER_EXECUTABLE or not os.path.isfile(SERVER_EXECUTABLE):
            raise FileNotFoundError(f"Server executable not found: {SERVER_EXECUTABLE}")

        cls.temp_dir = tempfile.TemporaryDirectory()
        cls.server_proc = subprocess.Popen(
            [os.path.abspath(SERVER_EXECUTABLE)],
            cwd=cls.temp_dir.name,
            stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True,
        )

        # Poll localhost:5732 up to 5 seconds until the server completes RSA keygen and listen().
        deadline = time.time() + 5.0
        while time.time() < deadline:
            try:
                with socket.create_connection((HOST, PORT), timeout=0.5):
                    return
            except OSError:
                time.sleep(0.15)
        raise RuntimeError("Trivia server failed to bind port within 5 seconds.")

    @classmethod
    def tearDownClass(cls) -> None:
        """
        Sends the graceful EXIT console command to the server and deletes the temporary DB directory.

        Args:
            cls: Test class reference.

        Returns:
            None.
        """
        if cls.server_proc and cls.server_proc.poll() is None:
            try:
                assert cls.server_proc.stdin is not None
                cls.server_proc.stdin.write("EXIT\n")
                cls.server_proc.stdin.flush()
                cls.server_proc.wait(timeout=5)
            except Exception:
                cls.server_proc.kill()
        cls.temp_dir.cleanup()

    def _register_and_login(self, username: str) -> TriviaClientSession:
        """
        Helper that registers a valid user with extended v1.0.4 profile fields and logs them in.

        Args:
            username: Unique username to register and authenticate.

        Returns:
            Authenticated TriviaClientSession in MenuRequestHandler state.
        """
        client = TriviaClientSession()
        code, resp = client.send_recv(
            REQ_SIGNUP,
            {
                "username": username,
                "password": "Password1!",
                "email": f"{username}@example.com",
                "address": "Herzl, 12, Tel Aviv",
                "phone": "050-1234567",
                "birthDate": "15/06/2005",
            },
        )
        self.assertEqual(code, RES_SIGNUP, f"Signup failed: {resp}")
        self.assertEqual(resp["status"], 1)

        code, resp = client.send_recv(REQ_LOGIN, {"username": username, "password": "Password1!"})
        self.assertEqual(code, RES_LOGIN, f"Login failed: {resp}")
        self.assertEqual(resp["status"], 1)
        return client

    def test_01_regex_validation_and_duplicate_login_prevention(self) -> None:
        """
        Verifies v1.0.4 regex validation rejection, duplicate username rejection,
        concurrent login blocking, and re-login after logout.
        """
        c1 = TriviaClientSession()
        c2 = TriviaClientSession()
        try:
            # Weak password rejected by InputValidator
            code, _ = c1.send_recv(
                REQ_SIGNUP,
                {"username": "badpw", "password": "weak", "email": "bad@test.com"},
            )
            self.assertEqual(code, RES_ERROR)

            # Invalid Israeli phone prefix rejected by InputValidator
            code, _ = c1.send_recv(
                REQ_SIGNUP,
                {
                    "username": "badphone",
                    "password": "Password1!",
                    "email": "good@test.com",
                    "phone": "999-123",
                },
            )
            self.assertEqual(code, RES_ERROR)

            # Valid extended signup succeeds
            code, _ = c1.send_recv(
                REQ_SIGNUP,
                {
                    "username": "alice",
                    "password": "Password1!",
                    "email": "alice@test.com",
                    "address": "Rothschild, 4, Haifa",
                    "phone": "04-1234567",
                    "birthDate": "01.01.2004",
                },
            )
            self.assertEqual(code, RES_SIGNUP)

            # Duplicate username registration rejected
            code, _ = c2.send_recv(
                REQ_SIGNUP,
                {"username": "alice", "password": "Password1!", "email": "alice2@test.com"},
            )
            self.assertEqual(code, RES_ERROR)

            # Login succeeds on c1; simultaneous login on c2 is blocked
            code, _ = c1.send_recv(REQ_LOGIN, {"username": "alice", "password": "Password1!"})
            self.assertEqual(code, RES_LOGIN)
            code, _ = c2.send_recv(REQ_LOGIN, {"username": "alice", "password": "Password1!"})
            self.assertEqual(code, RES_ERROR)

            # After logout on c1, c2 can authenticate cleanly
            code, _ = c1.send_recv(REQ_LOGOUT)
            self.assertEqual(code, RES_LOGOUT)
            code, _ = c2.send_recv(REQ_LOGIN, {"username": "alice", "password": "Password1!"})
            self.assertEqual(code, RES_LOGIN)
        finally:
            c1.close()
            c2.close()

    def test_02_room_lifecycle_capacity_and_admin_close(self) -> None:
        """
        Verifies room creation, public listing, maxPlayers capacity enforcement,
        and member auto-transition back to menu when the admin closes the room.
        """
        admin = self._register_and_login("room_admin")
        member = self._register_and_login("room_member")
        extra = self._register_and_login("room_extra")
        try:
            code, _ = admin.send_recv(
                REQ_CREATE_ROOM,
                {"roomName": "CyberRoom", "maxUsers": 2, "questionCount": 3, "answerTimeout": 15},
            )
            self.assertEqual(code, RES_CREATE_ROOM)

            code, rooms_resp = member.send_recv(REQ_GET_ROOMS)
            self.assertEqual(code, RES_GET_ROOMS)
            room_id = next(r["id"] for r in rooms_resp["rooms"] if r["name"] == "CyberRoom")

            code, _ = member.send_recv(REQ_JOIN_ROOM, {"roomId": room_id})
            self.assertEqual(code, RES_JOIN_ROOM)

            # Third player exceeds maxUsers=2 and must be rejected
            code, _ = extra.send_recv(REQ_JOIN_ROOM, {"roomId": room_id})
            self.assertEqual(code, RES_ERROR)

            # Admin closes room; polling member receives LEAVE_ROOM and returns to MenuRequestHandler
            code, _ = admin.send_recv(REQ_CLOSE_ROOM)
            self.assertEqual(code, RES_CLOSE_ROOM)

            code, _ = member.send_recv(REQ_GET_ROOM_STATE)
            self.assertEqual(code, RES_LEAVE_ROOM)

            # Confirm member handler successfully transitioned back to MenuRequestHandler
            code, _ = member.send_recv(REQ_GET_ROOMS)
            self.assertEqual(code, RES_GET_ROOMS)
        finally:
            admin.close()
            member.close()
            extra.close()

    def test_03_full_multiplayer_game_and_statistics(self) -> None:
        """
        Verifies AddQuestion (v4.0.1), synchronized StartGame, shared question sets,
        timeout submission, wait-for-all-players results, and SQLite statistics persistence.
        """
        p1 = self._register_and_login("gamer1")
        p2 = self._register_and_login("gamer2")
        try:
            # Bonus 4.0.1: insert a custom trivia question into SQLite
            code, resp = p1.send_recv(
                REQ_ADD_QUESTION,
                {
                    "question": "Which library powers Windows native cryptography?",
                    "correctAnswer": "CNG (bcrypt)",
                    "wrongAnswer1": "Direct3D",
                    "wrongAnswer2": "WinForms",
                    "wrongAnswer3": "GDI+",
                },
            )
            self.assertEqual(code, RES_ADD_QUESTION)
            self.assertEqual(resp["status"], 1)

            # Create and join a 2-player, 2-question match
            code, _ = p1.send_recv(
                REQ_CREATE_ROOM,
                {"roomName": "FinalMatch", "maxUsers": 2, "questionCount": 2, "answerTimeout": 15},
            )
            self.assertEqual(code, RES_CREATE_ROOM)

            _, rooms_resp = p2.send_recv(REQ_GET_ROOMS)
            room_id = next(r["id"] for r in rooms_resp["rooms"] if r["name"] == "FinalMatch")
            code, _ = p2.send_recv(REQ_JOIN_ROOM, {"roomId": room_id})
            self.assertEqual(code, RES_JOIN_ROOM)

            # Admin starts match; polling member detects hasGameBegun=True and enters GameRequestHandler
            code, _ = p1.send_recv(REQ_START_GAME)
            self.assertEqual(code, RES_START_GAME)
            code, state = p2.send_recv(REQ_GET_ROOM_STATE)
            self.assertEqual(code, RES_GET_ROOM_STATE)
            self.assertTrue(state["hasGameBegun"])

            # Player 1 answers both questions first
            p1_qs = []
            for _ in range(2):
                code, q = p1.send_recv(REQ_GET_QUESTION)
                self.assertEqual(code, RES_GET_QUESTION)
                self.assertEqual(q["status"], 1)
                self.assertEqual(len(q["answers"]), 4)
                p1_qs.append(q["question"])

                code, sub = p1.send_recv(REQ_SUBMIT_ANSWER, {"answerId": 1})
                self.assertEqual(code, RES_SUBMIT_ANSWER)
                self.assertIn(sub["correctAnswerId"], [1, 2, 3, 4])

            # Player 1 has no questions left and must wait until Player 2 finishes
            _, q_done = p1.send_recv(REQ_GET_QUESTION)
            self.assertEqual(q_done["status"], 0)
            _, wait_res = p1.send_recv(REQ_GET_GAME_RESULTS)
            self.assertEqual(wait_res["status"], 0)

            # Player 2 answers the same 2 questions (submitting timeout answerId=0 on question 1)
            p2_qs = []
            for idx in range(2):
                code, q = p2.send_recv(REQ_GET_QUESTION)
                self.assertEqual(code, RES_GET_QUESTION)
                p2_qs.append(q["question"])
                code, _ = p2.send_recv(REQ_SUBMIT_ANSWER, {"answerId": 0 if idx == 0 else 2})
                self.assertEqual(code, RES_SUBMIT_ANSWER)

            # Guarantee both players received the exact same question list
            self.assertEqual(p1_qs, p2_qs)

            # Both players now receive complete ranked results
            code1, res1 = p1.send_recv(REQ_GET_GAME_RESULTS)
            code2, res2 = p2.send_recv(REQ_GET_GAME_RESULTS)
            self.assertEqual(code1, RES_GET_GAME_RESULTS)
            self.assertEqual(code2, RES_GET_GAME_RESULTS)
            self.assertEqual(res1["status"], 1)
            self.assertEqual(len(res1["results"]), 2)
            self.assertEqual(len(res2["results"]), 2)

            # Verify personal statistics and global leaderboard persisted to SQLite
            code, stats = p1.send_recv(REQ_GET_PERSONAL_STATS)
            self.assertEqual(code, RES_GET_PERSONAL_STATS)
            self.assertEqual(int(stats["statistics"][2]), 2)  # total answers
            self.assertEqual(int(stats["statistics"][3]), 1)  # games played

            code, hs = p1.send_recv(REQ_GET_HIGH_SCORE)
            self.assertEqual(code, RES_GET_HIGH_SCORE)
            self.assertGreaterEqual(len(hs["statistics"]), 4)
        finally:
            p1.close()
            p2.close()

    def test_04_head_to_head_matchmaking(self) -> None:
        """
        Verifies v4.0.1 Head-to-Head (1v1) matchmaking pairs two players into one private room.
        """
        p1 = self._register_and_login("duel1")
        p2 = self._register_and_login("duel2")
        try:
            code, h1 = p1.send_recv(REQ_JOIN_HEAD_TO_HEAD)
            self.assertEqual(code, RES_JOIN_HEAD_TO_HEAD)
            self.assertTrue(h1["isAdmin"])
            self.assertFalse(h1["isMatched"])

            code, h2 = p2.send_recv(REQ_JOIN_HEAD_TO_HEAD)
            self.assertEqual(code, RES_JOIN_HEAD_TO_HEAD)
            self.assertFalse(h2["isAdmin"])
            self.assertTrue(h2["isMatched"])
            self.assertEqual(h1["roomId"], h2["roomId"])

            code, state = p1.send_recv(REQ_GET_ROOM_STATE)
            self.assertEqual(code, RES_GET_ROOM_STATE)
            self.assertEqual(len(state["players"]), 2)
        finally:
            p1.close()
            p2.close()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Run Trivia server integration tests.")
    parser.add_argument(
        "--server",
        default="Trivia/x64/Debug/Trivia.exe",
        help="Path to compiled Trivia server executable.",
    )
    args, remaining = parser.parse_known_args()
    SERVER_EXECUTABLE = args.server
    unittest.main(argv=[sys.argv[0]] + remaining, verbosity=2)
