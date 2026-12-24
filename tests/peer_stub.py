import argparse
import socket
import sys
import threading
import time

PORT = 49500
MAX_MSG = 1024


def recv_line(sock: socket.socket) -> bytes:
    """Читает данные до \\n включительно (или до разрыва)."""
    data = b""
    while len(data) < MAX_MSG:
        chunk = sock.recv(MAX_MSG)
        if not chunk:
            break
        data += chunk
        if data.endswith(b"\n"):
            break
    return data


def udp_loop(stop: threading.Event, bind_ip: str, target_ip: str,
             sender_id: str, nick: str) -> None:
    hello = f"ITTOP|1|HELLO|{sender_id}|{nick}|".encode("utf-8")
    bye = f"ITTOP|1|BYE|{sender_id}|{nick}|".encode("utf-8")
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
        sock.bind((bind_ip, 0))
        while not stop.is_set():
            sock.sendto(hello, (target_ip, PORT))
            stop.wait(2.0)
        sock.sendto(bye, (target_ip, PORT))


def tcp_server_loop(stop: threading.Event, bind_ip: str,
                    sender_id: str, nick: str) -> None:
    ack = f"ITTOP|1|ACK|{sender_id}|{nick}|\n".encode("utf-8")
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as srv:
        srv.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        srv.bind((bind_ip, PORT))
        srv.listen(5)
        srv.settimeout(0.5)
        while not stop.is_set():
            try:
                conn, addr = srv.accept()
            except socket.timeout:
                continue
            with conn:
                conn.settimeout(3.0)
                try:
                    data = recv_line(conn)
                except socket.timeout:
                    continue
                print(f"[STUB RX TCP from {addr[0]}]: "
                      f"{data.decode('utf-8', errors='replace').rstrip()}",
                      flush=True)
                conn.sendall(ack)


def send_msg(target_ip: str, sender_id: str, nick: str, text: str) -> str:
    pkt = f"ITTOP|1|MSG|{sender_id}|{nick}|{text}\n".encode("utf-8")
    with socket.create_connection((target_ip, PORT), timeout=3.0) as cli:
        cli.settimeout(3.0)
        cli.sendall(pkt)
        return recv_line(cli).decode("utf-8", errors="replace").rstrip()


def main() -> None:
    parser = argparse.ArgumentParser(description="Имитатор соседа ITTOP (1206 / Petr)")
    parser.add_argument("--bind-ip", default="127.0.0.2")
    parser.add_argument("--target-ip", default="127.0.0.1")
    parser.add_argument("--id", default="1206")
    parser.add_argument("--nick", default="Petr")
    parser.add_argument("--send-msg", default=None,
                        help="Отправить сообщение чату и вывести ACK")
    parser.add_argument("--duration", type=float, default=0.0,
                        help="Время работы в секундах (0 = до Ctrl-C)")
    args = parser.parse_args()

    stop = threading.Event()
    t_udp = threading.Thread(target=udp_loop,
                             args=(stop, args.bind_ip, args.target_ip, args.id, args.nick))
    t_tcp = threading.Thread(target=tcp_server_loop,
                             args=(stop, args.bind_ip, args.id, args.nick))
    t_udp.start()
    t_tcp.start()
    print(f"[STUB] Запущен сосед {args.id} ({args.nick}) на {args.bind_ip}:{PORT}",
          flush=True)

    try:
        if args.send_msg:
            time.sleep(0.5)
            ack = send_msg(args.target_ip, args.id, args.nick, args.send_msg)
            print(f"[STUB TX ACK]: {ack}", flush=True)
        elif args.duration > 0:
            time.sleep(args.duration)
        else:
            print("Введите текст для отправки соседу (или /quit):", flush=True)
            for line in sys.stdin:
                text = line.rstrip("\r\n")
                if text == "/quit":
                    break
                if text:
                    ack = send_msg(args.target_ip, args.id, args.nick, text)
                    print(f"[STUB TX ACK]: {ack}", flush=True)
    except KeyboardInterrupt:
        pass
    finally:
        stop.set()
        t_udp.join()
        t_tcp.join()
        print("[STUB] Остановлен", flush=True)


if __name__ == "__main__":
    main()
