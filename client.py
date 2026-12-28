import socket

SERVER_HOST = "localhost"
SERVER_PORT = 5002


def main():py 
    print("=== EV Charging System (Python Client) ===")
    username = input("Enter username: ").strip()
    if not username or "|" in username or len(username) > 100:
        print("Invalid username.")
        return

    try:
        with socket.create_connection((SERVER_HOST, SERVER_PORT), timeout=10) as sock:
            reader = sock.makefile("r", encoding="utf-8")
            while True:
                print("\n1. Start charging")
                print("2. Check charging status")
                print("3. Stop charging and calculate payment")
                print("4. Check total points")
                print("5. Exit")
                choice = input("Choose: ").strip()
                commands = {"1": "START", "2": "STATUS", "3": "STOP", "4": "POINTS"}
                if choice == "5":
                    break
                if choice not in commands:
                    print("Choose 1-5.")
                    continue
                sock.sendall(f"{commands[choice]}|{username}\n".encode("utf-8"))
                response = reader.readline()
                if not response:
                    print("Server closed the connection.")
                    break
                print(response.strip())
    except OSError as exc:
        print(f"Could not connect to Python server: {exc}")


if __name__ == "__main__":
    main()
