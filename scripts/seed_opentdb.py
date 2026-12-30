"""
Fetches random multiple-choice trivia questions from the Open Trivia Database
(https://opentdb.com) and inserts them into the Trivia SQLite database.

Uses only the Python standard library (no external pip dependencies).
"""

import argparse
import html
import json
import sqlite3
import urllib.request

OPENTDB_URL_TEMPLATE = "https://opentdb.com/api.php?amount={amount}&type=multiple"


def fetch_questions(amount: int) -> list[dict]:
    """
    Fetches randomized multiple-choice trivia questions from the OpenTDB JSON API.

    Args:
        amount: Number of questions to request from OpenTDB (1-50).

    Returns:
        List of question dictionaries parsed from the API response.

    Raises:
        RuntimeError: If OpenTDB returns a non-zero API error code.
    """
    url = OPENTDB_URL_TEMPLATE.format(amount=amount)
    with urllib.request.urlopen(url, timeout=15) as response:
        payload = json.loads(response.read().decode("utf-8"))

    if payload.get("response_code") != 0:
        raise RuntimeError(f"OpenTDB API returned error code: {payload.get('response_code')}")

    return payload.get("results", [])


def seed_database(db_path: str, questions: list[dict]) -> int:
    """
    Inserts fetched questions into the SQLite QUESTIONS table safely using parameterized SQL.

    Skips duplicate question prompts and HTML-unescapes all text before storing.

    Args:
        db_path: Filesystem path to the SQLite database file.
        questions: List of OpenTDB question dictionaries.

    Returns:
        Count of newly inserted trivia questions.
    """
    conn = sqlite3.connect(db_path)
    try:
        cur = conn.cursor()
        cur.execute(
            """
            CREATE TABLE IF NOT EXISTS QUESTIONS (
                QID INTEGER PRIMARY KEY AUTOINCREMENT,
                QUESTION TEXT NOT NULL,
                CORRECT_ANS TEXT NOT NULL,
                ANS2 TEXT NOT NULL,
                ANS3 TEXT NOT NULL,
                ANS4 TEXT NOT NULL
            );
            """
        )

        inserted = 0
        for item in questions:
            # OpenTDB returns HTML-encoded entities (e.g., &quot;, &#039;); decode before persisting.
            prompt = html.unescape(item["question"])
            correct = html.unescape(item["correct_answer"])
            incorrect = [html.unescape(ans) for ans in item["incorrect_answers"]]
            if len(incorrect) != 3:
                continue

            cur.execute("SELECT 1 FROM QUESTIONS WHERE QUESTION = ? LIMIT 1;", (prompt,))
            if cur.fetchone() is not None:
                continue

            cur.execute(
                "INSERT INTO QUESTIONS (QUESTION, CORRECT_ANS, ANS2, ANS3, ANS4) VALUES (?, ?, ?, ?, ?);",
                (prompt, correct, incorrect[0], incorrect[1], incorrect[2]),
            )
            inserted += 1

        conn.commit()
        return inserted
    finally:
        conn.close()


def main() -> None:
    """
    CLI entry point parsing arguments, downloading questions from OpenTDB, and seeding SQLite.

    Args:
        None (reads command-line flags --db and --amount).

    Returns:
        None.
    """
    parser = argparse.ArgumentParser(description="Seed Trivia.db with questions from OpenTDB.")
    parser.add_argument("--db", default="Trivia/Trivia.db", help="Path to SQLite database file.")
    parser.add_argument("--amount", type=int, default=20, help="Number of questions to fetch (1-50).")
    args = parser.parse_args()

    # Clamp requested count to OpenTDB's permitted [1, 50] range.
    amount = max(1, min(50, args.amount))
    questions = fetch_questions(amount)
    count = seed_database(args.db, questions)
    print(f"Inserted {count} new trivia questions into {args.db}.")


if __name__ == "__main__":
    main()
