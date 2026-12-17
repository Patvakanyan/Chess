"""Verify local boards update only on confirmed moves, across TCP packet boundaries."""
import select
import socket
import struct
import subprocess
import sys

INITIAL = 'rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1'

for role in ('WHITE', 'BLACK'):
    with socket.socket() as listener:
        listener.bind(('127.0.0.1', 0))
        listener.listen(1)
        listener.settimeout(2)
        client = subprocess.Popen(
            [sys.argv[1], '127.0.0.1', str(listener.getsockname()[1])],
            stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True
        )
        try:
            moves = 'z2e4\ne2e5\nf2f3\ng2g4\na2a3\n' if role == 'WHITE' else 'z7e5\ne7e4\ne7e5\nd8h4\na7a6\n'
            client.stdin.write(moves)
            client.stdin.flush()
            with listener.accept()[0] as peer:
                peer.settimeout(2)
                with peer.makefile('rb') as incoming:
                    peer.sendall(f'ROLE:COLOR {role}\n'.encode())
                    assert not select.select([peer], [], [], 0.1)[0], 'Role alone prompted a move'
                    # A single state may arrive in multiple packets.
                    peer.sendall(b'STA')
                    peer.sendall(f'TE:{INITIAL}\n'.encode())
                    if role == 'BLACK':
                        assert not select.select([peer], [], [], 0.1)[0], 'Black moved on White turn'
                        peer.sendall(b'MOVE:f2f3\n')
                    coordinates = b'MOVE:z2e4\n' if role == 'WHITE' else b'MOVE:z7e5\n'
                    assert incoming.readline() == coordinates
                    peer.sendall(b'ERROR:Invalid position string\n')
                    invalid = b'MOVE:e2e5\n' if role == 'WHITE' else b'MOVE:e7e4\n'
                    assert incoming.readline() == invalid
                    peer.sendall(b'ERROR:Illegal move\n')
                    first = b'f2f3' if role == 'WHITE' else b'e7e5'
                    assert incoming.readline() == b'MOVE:' + first + b'\n'
                    # Confirming our own move must update the board once and wait.
                    peer.sendall(b'MOVE:' + first + b'\n')
                    assert not select.select([peer], [], [], 0.1)[0], 'Own confirmation prompted another move'
                    opponent = b'e7e5' if role == 'WHITE' else b'g2g4'
                    peer.sendall(b'MOVE:' + opponent + b'\n')
                    second = b'g2g4' if role == 'WHITE' else b'd8h4'
                    assert incoming.readline() == b'MOVE:' + second + b'\n'
                    final = b'MOVE:' + second + b'\n'
                    if role == 'WHITE':
                        final += b'MOVE:d8h4\n'
                    # Confirmations and game over can share a TCP packet.
                    peer.sendall(final + b'GAME_OVER:Checkmate: Black wins\n')
                    assert client.wait(timeout=2) == 0
                    assert incoming.readline() == b'', 'Client sent a move after game over'
            output = client.stdout.read()
            assert output.count('Your move') == 4, output
            assert output.count('FEN: ') == 4, output
            assert 'FEN: rnb1kbnr/pppp1ppp/8/4p3/6Pq/5P2/PPPPP2P/RNBQKBNR w ' in output, output
            print(f'PASS: {role} applies confirmations once, retries errors, and stops at checkmate')
        finally:
            if client.poll() is None:
                client.terminate()
            client.communicate(timeout=2)

# Transport failures end the game instead of returning to the move prompt.
for reset in (False, True):
    with socket.socket() as listener:
        listener.bind(('127.0.0.1', 0))
        listener.listen(1)
        listener.settimeout(2)
        client = subprocess.Popen(
            [sys.argv[1], '127.0.0.1', str(listener.getsockname()[1])],
            stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True
        )
        try:
            with listener.accept()[0] as peer:
                peer.sendall(f'ROLE:COLOR BLACK\nSTATE:{INITIAL}\n'.encode())
                if reset:
                    peer.setsockopt(socket.SOL_SOCKET, socket.SO_LINGER, struct.pack('ii', 1, 0))
            output, error = client.communicate(timeout=2)
            assert 'Your move' not in output, output
            if reset:
                assert client.returncode == 1 and 'Error:' in error, (output, error)
            else:
                assert client.returncode == 0 and 'Server disconnected.' in output, (output, error)
            print('PASS: connection reset reports an error and exits' if reset else
                  'PASS: server disconnect ends the game without another move prompt')
        finally:
            if client.poll() is None:
                client.terminate()
            client.communicate(timeout=2)

# Special moves must produce the same local board from just FEN + confirmation.
for name, fen, previous_move, move, expected in (
    ('castling', 'r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1', '', 'e1g1',
     'r3k2r/8/8/8/8/8/8/R4RK1 b'),
    ('en passant', '7k/3p4/8/4P3/8/8/8/7K b - - 0 2', 'd7d5', 'e5d6',
     '7k/8/3P4/8/8/8/8/7K b'),
    ('promotion', '7k/P7/8/8/8/8/8/7K w - - 0 1', '', 'a7a8q',
     'Q6k/8/8/8/8/8/8/7K b'),
):
    with socket.socket() as listener:
        listener.bind(('127.0.0.1', 0))
        listener.listen(1)
        listener.settimeout(2)
        client = subprocess.Popen(
            [sys.argv[1], '127.0.0.1', str(listener.getsockname()[1])],
            stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True
        )
        try:
            client.stdin.write(move + '\n')
            client.stdin.flush()
            with listener.accept()[0] as peer:
                peer.settimeout(2)
                with peer.makefile('rb') as incoming:
                    peer.sendall(f'ROLE:COLOR WHITE\nSTATE:{fen}\n'.encode())
                    if previous_move:
                        peer.sendall(f'MOVE:{previous_move}\n'.encode())
                    assert incoming.readline() == f'MOVE:{move}\n'.encode()
                    peer.sendall(f'MOVE:{move}\nGAME_OVER:Test complete\n'.encode())
                    assert client.wait(timeout=2) == 0, client.stderr.read()
                    assert incoming.readline() == b''
            output = client.stdout.read()
            assert 'FEN: ' + expected + ' ' in output, output
            assert output.count('Your move') == 1, output
            print(f'PASS: {name} is applied locally from the confirmed move')
        finally:
            if client.poll() is None:
                client.terminate()
            client.communicate(timeout=2)

for scenario in ('quit while waiting', 'opponent resigns during input', 'quit during partial frame'):
    with socket.socket() as listener:
        listener.bind(('127.0.0.1', 0))
        listener.listen(1)
        listener.settimeout(2)
        client = subprocess.Popen(
            [sys.argv[1], '127.0.0.1', str(listener.getsockname()[1])],
            stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True
        )
        try:
            with listener.accept()[0] as peer:
                peer.settimeout(2)
                with peer.makefile('rb') as incoming:
                    role = 'WHITE' if scenario == 'opponent resigns during input' else 'BLACK'
                    peer.sendall(f'ROLE:COLOR {role}\nSTATE:{INITIAL}\n'.encode())
                    if scenario == 'opponent resigns during input':
                        peer.sendall(b'GAME_OVER:Black resigned\n')
                        # stdin stays open and empty; the old getline would block here.
                    else:
                        if scenario == 'quit during partial frame':
                            peer.sendall(b'MOVE:e2')
                        client.stdin.write('quit\n')
                        client.stdin.flush()
                        assert incoming.readline() == b'GAME_OVER:resign\n'
                    assert client.wait(timeout=2) == 0
                    assert incoming.readline() == b''
            print('PASS: ' + scenario)
        finally:
            if client.poll() is None:
                client.terminate()
            client.communicate(timeout=2)
