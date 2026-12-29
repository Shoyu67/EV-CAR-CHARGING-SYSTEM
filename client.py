
import socket

SERVER_HOST = "py-server"
SERVER_PORT = 5002


def display_header(username):
    print("\n" + "=" * 55)
    print("              EV CHARGING SYSTEM")
    print("                 USER DASHBOARD")
    print("=" * 55)
    print(f"\n  Welcome, {username}!")
    print("  Server       : Python Server")
    print("  Connection   : CONNECTED")
    print("\n" + "-" * 55)


def display_menu():
    print("                    MAIN MENU")
    print("-" * 55)
    print("  [1]  Start Charging")
    print("  [2]  Check Charging Status")
    print("  [3]  Stop Charging")
    print("  [4]  View Reward Points")
    print("  [5]  Exit")
    print("-" * 55)
    print("  Charging Rate : RM0.70 / 30 seconds")
    print("  Reward Points : 0.2 / 30 seconds")
    print("=" * 55)


def display_response(response, choice, username):
    print("\n" + "=" * 55)

    if response.startswith("ERROR:"):
        print("                    ERROR")
        print("=" * 55)
        print(f"\n  {response}")

    elif choice == "1":
        print("               CHARGING SESSION")
        print("=" * 55)
        print(f"\n  Username       : {username}")
        print("  Action         : START")
        print("  Status         : ACTIVE")
        print("\n" + "-" * 55)
        print("  Charging Rate  : RM0.70 / 30 seconds")
        print("  Reward Points  : 0.2 / 30 seconds")
        print("\n  Charging session started successfully!")

    elif choice == "2":
        print("                CHARGING STATUS")
        print("=" * 55)
        print(f"\n  {response.replace(' | ', chr(10) + '  ')}")

    elif choice == "3":
        print("                 SESSION SUMMARY")
        print("=" * 55)
        print(f"\n  {response.replace(' | ', chr(10) + '  ')}")
        print("\n" + "-" * 55)
        print("       Thank you for using our service!")

    elif choice == "4":
        points = response.split("has", 1)[1].split("point", 1)[0].strip()

        print("                  REWARD SUMMARY")
        print("=" * 55)
        print(f"\n  Username          : {username}")
        print("\n" + "-" * 55)
        print("                  TOTAL REWARDS")
        print("-" * 55)
        print(f"\n                       {points}")
        print("                      POINTS")
        print("\n" + "-" * 55)
        print("  Keep charging to earn more reward points!")

    else:
        print("                  SERVER RESPONSE")
        print("=" * 55)
        print(f"\n  {response}")

    print("\n" + "=" * 55)


def main():
    print("\n" + "=" * 55)
    print("              EV CHARGING SYSTEM")
    print("                 PYTHON CLIENT")
    print("=" * 55)

    username = input("\n  Enter username: ").strip()

    if not username or "|" in username or len(username) > 100:
        print("\n  ERROR: Invalid username.")
        return

    try:
        with socket.create_connection(
            (SERVER_HOST, SERVER_PORT), timeout=10
        ) as sock:

            reader = sock.makefile("r", encoding="utf-8")

            while True:
                display_header(username)
                display_menu()

                choice = input(
                    "\n  Please select an option (1-5): "
                ).strip()

                commands = {
                    "1": "START",
                    "2": "STATUS",
                    "3": "STOP",
                    "4": "POINTS"
                }

                if choice == "5":
                    print("\n" + "=" * 55)
                    print("       Thank you for using our service!")
                    print("                  GOODBYE!")
                    print("=" * 55 + "\n")
                    break

                if choice not in commands:
                    print("\n  ERROR: Please choose an option from 1 to 5.")
                    input("\n  Press Enter to continue...")
                    continue

                sock.sendall(
                    f"{commands[choice]}|{username}\n".encode("utf-8")
                )

                response = reader.readline()

                if not response:
                    print("\n  ERROR: Server closed the connection.")
                    break

                display_response(
                    response.strip(), choice, username
                )

                input("\n  Press Enter to return to the main menu...")

    except OSError as exc:
        print(f"\n  ERROR: Could not connect to Python Server: {exc}")
5


if __name__ == "__main__":
    main()


