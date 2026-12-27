"""Local Telnet peer. No credentials, game accounts or external connections."""
import socket
import subprocess
import sys
import time


def serve(listener):
    with listener.accept()[0] as client:
        client.settimeout(90)
        for chunk in [b'\xff', b'\xfb\x01\xff\xfd', b'\x1fPassword:']:
            client.sendall(chunk)
        with client.makefile('rb') as stream:
            packet = stream.readline(1024)
            assert packet == b'\xff\xfd\x01\xff\xfb\x1f\xff\xfa\x1f\0P\0\x0e\xff\xf0test-token\r\n'
            client.sendall(b'\xff\xfc\x01\r\nReady.\r\n')
            assert stream.readline(1024) == b'look\r\n'
            client.sendall(b'\x1b[32mRiver bank\x1b[0m\r\n')
            time.sleep(0.25)
    with listener.accept()[0] as client:
        client.sendall(b'Welcome back\r\n')
        time.sleep(0.2)


with socket.socket() as listener:
    listener.bind(('127.0.0.1', 0))
    listener.listen()
    listener.settimeout(12)
    port = listener.getsockname()[1]
    with subprocess.Popen([(sys.argv[1] if len(sys.argv) > 1 else 'build/client-test'), f'127.0.0.1 {port}']) as proc:
        serve(listener)
        sys.exit(proc.wait(timeout=12))
