import os
import socket
import threading
import time
from datetime import datetime
from decimal import Decimal, ROUND_UP

import mysql.connector

HOST = "0.0.0.0"
PORT = int(os.getenv("PORT", "5002"))

# XAMPP MYSQL CONFIGURATION
DB_CONFIG = {
    "host": os.getenv("DB_HOST", "mysql"),
    "port": int(os.getenv("DB_PORT", "3306")),
    "user": os.getenv("DB_USER", "root"),
    "password": os.getenv("DB_PASSWORD", "root123"),
    "database": os.getenv("DB_NAME", "ev_charging"),
}

RATE_PER_INTERVAL = Decimal("0.70")
POINTS_PER_INTERVAL = Decimal("0.2")
UPDATE_SECONDS = 30


def get_connection():
    # Retry while MySQL is starting.
    for attempt in range(30):
        try:
            return mysql.connector.connect(**DB_CONFIG)
        except mysql.connector.Error:
            if attempt == 29:
                raise
            time.sleep(2)


def execute(query, params=(), fetch=False):
    conn = get_connection()
    try:
        cur = conn.cursor(dictionary=True)
        cur.execute(query, params)
        result = cur.fetchall() if fetch else cur.rowcount
        conn.commit()
        cur.close()
        return result
    finally:
        conn.close()


def start_session(username):
    active = execute(
        "SELECT session_id FROM charging_records "
        "WHERE `user`=%s AND status='ACTIVE' ORDER BY session_id DESC LIMIT 1",
        (username,), True
    )
    if active:
        return f"ERROR: {username} already has an active charging session."

    execute(
        "INSERT INTO charging_records (`user`, points, status, started_at, datetime_stamp) "
        "VALUES (%s, 0, 'ACTIVE', NOW(), NOW())",
        (username,)
    )
    return f"OK: Charging started for {username}. Rate: RM0.70/30 seconds."


def current_session(username):
    rows = execute(
        "SELECT session_id, points, status, started_at, duration_seconds, amount_rm "
        "FROM charging_records WHERE `user`=%s AND status='ACTIVE' "
        "ORDER BY session_id DESC LIMIT 1",
        (username,), True
    )
    return rows[0] if rows else None


def get_status(username):
    row = current_session(username)
    if not row:
        totals = execute(
            "SELECT COALESCE(SUM(points),0) AS points "
            "FROM charging_records WHERE `user`=%s",
            (username,), True
        )[0]["points"]
        return f"OK: No active session. Total points: {totals}."

    seconds = int(row["duration_seconds"])
    intervals = seconds // 30
    charge = Decimal(intervals) * RATE_PER_INTERVAL

    return (f"OK: ACTIVE | User: {username} | Elapsed: {seconds}s "
            f"({intervals} charging interval(s)) | Current charge: RM{charge:.2f} "
            f"| Session points: {row['points']}")


def stop_session(username):
    row = current_session(username)
    if not row:
        return f"ERROR: No active charging session for {username}."

    execute(
        "UPDATE charging_records SET status='COMPLETED', ended_at=NOW(), "
        "duration_seconds=TIMESTAMPDIFF(SECOND, started_at, NOW()), "
        "amount_rm=FLOOR(TIMESTAMPDIFF(SECOND, started_at, NOW()) / 30) * 0.70, "
        "datetime_stamp=NOW() WHERE session_id=%s",
        (row["session_id"],)
    )

    final = execute(
        "SELECT duration_seconds, amount_rm, points FROM charging_records WHERE session_id=%s",
        (row["session_id"],), True
    )[0]

    seconds = int(final["duration_seconds"])
    intervals = seconds // 30

    return (f"OK: Charging stopped | User: {username} | Duration: {seconds}s "
            f"({intervals} charging interval(s)) | "
            f"Payment: RM{Decimal(str(final['amount_rm'])):.2f} | "
            f"Points earned: {final['points']}")


def get_points(username):
    rows = execute(
        "SELECT COALESCE(SUM(points),0) AS points "
        "FROM charging_records WHERE `user`=%s",
        (username,), True
    )
    return f"OK: {username} has {rows[0]['points']} point(s)."


def process_command(command):
    parts = command.strip().split("|", 1)
    if len(parts) != 2:
        return "ERROR: Use COMMAND|username."

    action, username = parts[0].upper(), parts[1].strip()

    if not username or len(username) > 100 or "|" in username:
        return "ERROR: Username must contain 1-100 characters and cannot contain '|'."

    try:
        if action == "START":
            return start_session(username)
        if action == "STATUS":
            return get_status(username)
        if action == "STOP":
            return stop_session(username)
        if action == "POINTS":
            return get_points(username)
        return "ERROR: Unknown command. Use START, STATUS, STOP or POINTS."
    except mysql.connector.Error as exc:
        return f"ERROR: Database problem: {exc}"



def points_updater():
    # Update all active charging sessions every 30 seconds.
    while True:
        time.sleep(UPDATE_SECONDS)

        try:
            execute(
                "UPDATE charging_records SET "
                "points=FLOOR(TIMESTAMPDIFF(SECOND, started_at, NOW()) / 30) * 0.2, "
                "duration_seconds=TIMESTAMPDIFF(SECOND, started_at, NOW()), "
                "amount_rm=FLOOR(TIMESTAMPDIFF(SECOND, started_at, NOW()) / 30) * 0.70, "
                "datetime_stamp=NOW() "
                "WHERE status='ACTIVE'"
            )

            print(
                "[LIVE MONITOR] All active charging sessions updated successfully.",
                flush=True
            )

        except mysql.connector.Error as exc:
            print(f"[LIVE MONITOR] Database error: {exc}", flush=True)


def handle_client(conn, address):
    with conn:
        try:
            stream = conn.makefile("r", encoding="utf-8")
            for line in stream:
                response = process_command(line)
                conn.sendall((response + "\n").encode("utf-8"))
        except (ConnectionError, OSError):
            print(f"Client disconnected: {address}", flush=True)


def main():
    threading.Thread(target=points_updater, daemon=True).start()

    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as server:
        server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        server.bind((HOST, PORT))
        server.listen()

        print(f"Python EV server listening on {HOST}:{PORT}", flush=True)

        while True:
            conn, address = server.accept()
            threading.Thread(
                target=handle_client,
                args=(conn, address),
                daemon=True
            ).start()


if __name__ == "__main__":
    main()
