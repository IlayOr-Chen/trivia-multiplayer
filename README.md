# Trivia Multiplayer

## Overview

A multithreaded client-server multiplayer trivia system consisting of a native C++ TCP server with SQLite persistence and a .NET 8 WPF desktop client. The server enforces a per-connection state machine over a compact binary JSON protocol secured by a hybrid RSA-2048 and AES-256-CBC session encryption layer. Originally developed as a pair project with Evyatar as part of the Magshimim National Cyber Education Program (migrated from [GitLab](https://gitlab.com/ilay_or-chen_projects/trivia_ilay_evyatar.git)), the repository has been refactored and extended to cover the complete v1-v5 specification, including gameplay, matchmaking bonuses, and cryptography.

## Technical Architecture

```mermaid
flowchart LR
    Client["C# WPF Client (.NET 8)"]
    Net["NetworkClient\nRSA-2048 + AES-256-CBC"]
    Comm["C++ Communicator\nWinsock2 Thread-per-Client"]
    FSM["State Machine\nLogin -> Menu -> Room -> Game"]
    Mgrs["Managers\nLogin | Room | Game | Statistics"]
    DB[("SQLite3\nParameterized Queries")]

    Client --> Net
    Net <-->|"Binary TCP Framing\n[1B code][4B len][ciphertext]"| Comm
    Comm --> FSM
    FSM --> Mgrs
    Mgrs --> DB
```

- **State Machine & Factory (`IRequestHandler`, `RequestHandlerFactory`)**: Each accepted TCP socket begins in `LoginRequestHandler` and transitions cleanly across `MenuRequestHandler`, `RoomAdminRequestHandler` / `RoomMemberRequestHandler` (inheriting shared lobby logic from `BaseRoomRequestHandler`), and `GameRequestHandler`. `Communicator` owns handler lifetimes and frees replaced handlers on every transition and disconnect.
- **Binary Framing & Transport Encryption**: Messages use fixed 5-byte big-endian headers (`[1B opcode][4B payload length][payload]`) read via exact stream loops (`recvExact`). On connection, the client requests the server's RSA-2048 public key (`KEY_EXCHANGE_INIT`), encrypts a freshly generated 256-bit AES session key using RSA-OAEP-SHA256 (`SESSION_KEY`), and encrypts all subsequent payloads with AES-256-CBC using a unique random 16-byte IV per message. An `OTPCryptoAlgorithm` with SQLite key persistence (`CRYPTO_KEYS`) is also implemented under the shared `ICryptoAlgorithm` interface.
- **Concurrency & Persistence**: Shared state across worker threads (`Communicator`, `LoginManager`, `RoomManager`, `GameManager`, `Game`, and `SqliteDatabase`) is synchronized with `std::mutex`. All SQLite operations use parameterized prepared statements (`sqlite3_prepare_v2`), and `Server` / `SqliteDatabase` follow the thread-safe Meyers Singleton pattern.

## Key Features / Challenges Solved

- **Synchronized Multiplayer Gameplay (v4.0.0)**: All players in a room receive the same randomized question set with individually shuffled answers, per-question countdown timers, timeout handling, wait-for-all-players result aggregation, and non-blocking handling of mid-game player disconnects while preserving departed players' scores.
- **Matchmaking & Content Bonuses (v1.0.4, v4.0.1)**:
  - Server-side `std::regex` validation (`InputValidator`) for password complexity, email, residential address, Israeli phone format, and leap-year-aware birth dates.
  - Custom trivia question submission (`ADD_QUESTION`) persisted to SQLite alongside 20 auto-seeded questions and an optional OpenTDB seeder script.
  - Head-to-Head (`1v1`) automatic matchmaking lobby with a 5-second synchronized countdown launch.
- **Cross-Platform Cryptography Interop (v5.0.0 / v5.0.1)**: Byte-for-byte interoperability between C++ Windows CNG (`bcrypt.lib`) and .NET `System.Security.Cryptography` (`RSA` OAEP-SHA256 and `Aes` CBC/PKCS#7), verified in CI without external third-party crypto build dependencies.
- **Race-Free Lobby Polling & Cleanup**: Polling-based room transitions prevent cross-thread socket interleaving and dangling room references; unexpected client disconnects automatically log out the user, release active game/room slots, and free handler memory.

## Tech Stack

| Layer | Technology |
| --- | --- |
| Server | C++ (MSVC v143 / C++17), Winsock2 (`ws2_32.lib`), `std::thread`, `std::mutex`, `std::regex` |
| Cryptography | Windows CNG (`bcrypt.lib`) on server; `.NET System.Security.Cryptography` on client (OTP, AES-256-CBC, RSA-2048-OAEP-SHA256) |
| Database | SQLite3 (amalgamation, parameterized prepared statements) |
| Serialization | `nlohmann::json` (C++), `Newtonsoft.Json` (C#) |
| Client UI | C# WPF on `.NET 8.0` (`net8.0-windows`) |
| Tooling & CI | GitHub Actions (`windows-latest`), Python 3 (`unittest`, `urllib`), PowerShell |

## Project Structure

```text
trivia-multiplayer/
├── Trivia/                      # C++ multithreaded server (VS solution, handlers, managers, crypto, SQLite)
├── TriviaClient/                # C# .NET 8 WPF desktop client and Crypto/ wrappers
├── tests/
│   ├── integration_tests.py     # End-to-end server protocol, gameplay, and bonus tests
│   └── test_encrypted_handshake.ps1 # Live C++ CNG <-> .NET RSA-2048/AES-256 handshake test
├── scripts/
│   └── seed_opentdb.py          # Optional OpenTDB API question seeder (Python stdlib)
├── .github/workflows/ci.yml     # Automated Windows CI build and test pipeline
└── LICENSE                      # MIT License
```

## Protocol Summary

| Category | Request Codes | Response Codes |
| --- | --- | --- |
| Crypto Handshake | `KEY_EXCHANGE_INIT (5)`, `SESSION_KEY (7)` | `KEY_EXCHANGE_RESPONSE (6)`, `SESSION_KEY_ACK (8)` |
| Authentication | `SIGNUP (150)`, `LOGIN (200)`, `LOGOUT (10)` | `SIGNUP (151)`, `LOGIN (201)`, `LOGOUT (11)` |
| Rooms & Lobby | `GET_ROOMS (20)`, `GET_PLAYERS (30)`, `JOIN_ROOM (60)`, `CREATE_ROOM (70)`, `CLOSE_ROOM (80)`, `START_GAME (90)`, `GET_ROOM_STATE (100)`, `LEAVE_ROOM (110)` | `21`, `31`, `61`, `71`, `81`, `91`, `101`, `111` |
| Gameplay | `LEAVE_GAME (120)`, `GET_QUESTION (130)`, `SUBMIT_ANSWER (140)`, `GET_GAME_RESULTS (160)` | `121`, `131`, `141`, `161` |
| Stats & Bonuses | `GET_HIGH_SCORE (40)`, `GET_PERSONAL_STATS (50)`, `ADD_QUESTION (170)`, `JOIN_HEAD_TO_HEAD (180)` | `41`, `51`, `171`, `181`, `ERROR (250)` |

## How to Run

### Prerequisites

- Windows 10/11
- Visual Studio 2022 with **Desktop development with C++** (`v143` toolset)
- [.NET 8.0 SDK](https://dotnet.microsoft.com/download/dotnet/8.0)
- Python 3.10+ (optional, for automated integration tests and OpenTDB seeding)

### 1. Build and Run the Server

```powershell
msbuild Trivia/Trivia.sln /p:Configuration=Release /p:Platform=x64 /m
.\Trivia\x64\Release\Trivia.exe
```

`Trivia.db` is created and seeded with 20 default questions automatically on first startup. Type `EXIT` in the server console for a graceful shutdown.

### 2. Build and Run the WPF Client

```powershell
dotnet run --project TriviaClient/TriviaClient.csproj -c Release
```

Launch multiple client instances to test multiplayer rooms, synchronized gameplay, and 1v1 Head-to-Head mode.

### 3. Run Automated Tests

```powershell
# Native C++ unit self-tests (Regex validator, OTP + SQLite key persistence, AES-256-CBC, RSA-2048)
.\Trivia\x64\Release\Trivia.exe --self-test

# End-to-end Python protocol, room, game, and bonus integration tests
python tests/integration_tests.py --server Trivia/x64/Release/Trivia.exe

# Live C++ CNG <-> .NET RSA-2048 + AES-256-CBC encrypted session test
.\tests\test_encrypted_handshake.ps1 -ServerPath Trivia\x64\Release\Trivia.exe
```

### 4. Optional: Fetch Additional Questions from OpenTDB

```powershell
python scripts/seed_opentdb.py --db Trivia/x64/Release/Trivia.db --amount 25
```

## Contributors and License

Developed by **Ilay Or-Chen** and **Evyatar** as part of the Magshimim National Cyber Education Program (originally on [GitLab](https://gitlab.com/ilay_or-chen_projects/trivia_ilay_evyatar.git)), with subsequent architecture, v4-v5, and CI extensions maintained in this repository.

Licensed under the [MIT License](LICENSE).
