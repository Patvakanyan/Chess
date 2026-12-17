"""Exercise the real server with two TCP clients. Pass the server executable."""
import socket
import subprocess
import sys
import time


class Session:
    def __enter__(self):
        self.server = subprocess.Popen(
            [sys.argv[1]], stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True
        )
        self.sockets = []
        self.files = []
        try:
            for _ in range(100):
                try:
                    white = socket.create_connection(('127.0.0.1', 5555), timeout=2)
                    break
                except ConnectionRefusedError:
                    if self.server.poll() is not None:
                        raise RuntimeError(self.server.communicate())
                    time.sleep(0.01)
            else:
                raise RuntimeError('Server did not start')
            self.sockets.append(white)
            self.files.append(white.makefile('rb'))
            assert self.read(0) == 'STATE:WAITING FOR OPPONENT'
            black = socket.create_connection(('127.0.0.1', 5555), timeout=2)
            self.sockets.append(black)
            self.files.append(black.makefile('rb'))
            assert self.read(0) == 'ROLE:COLOR WHITE'
            assert self.read(1) == 'ROLE:COLOR BLACK'
            initial = self.read(0)
            assert initial.startswith('STATE:') and initial.split()[1] == 'w', initial
            assert self.read(1) == initial
            return self
        except BaseException:
            self.__exit__(None, None, None)
            raise

    def __exit__(self, *_):
        for stream in self.files:
            stream.close()
        for client in self.sockets:
            client.close()
        if self.server.poll() is None:
            self.server.terminate()
        self.server.communicate(timeout=2)

    def read(self, player):
        return self.files[player].readline().decode().rstrip('\n')

    def send(self, player, frame):
        self.sockets[player].sendall(frame.encode() + b'\n')

    def move(self, player, move, final=False):
        self.send(player, 'MOVE:' + move)
        confirmation = self.read(0)
        assert confirmation == 'MOVE:' + move, confirmation
        assert self.read(1) == confirmation
        if final:
            result = self.read(0)
            assert result.startswith('GAME_OVER:'), result
            assert self.read(1) == result
            return result
        return confirmation


with Session() as session:
    for frame in ('MOVE:e2e4\r', 'MOVE:e2e5', 'MOVE:e7e5', 'MOVE:e3e4',
                  'MOVE:z2e4', 'MOVE:e2', 'MOVE:e2e4q', 'STATE:fake',
                  'GAME_OVER:fake'):
        session.send(0, frame)
        response = session.read(0)
        assert response.startswith('ERROR:'), (frame, response)
    session.move(0, 'e2e4')
    session.send(1, 'MOVE:e7e4')
    assert session.read(1).startswith('ERROR:')
    session.move(1, 'e7e5')
    session.send(0, 'GAME_OVER:resign')
    assert session.read(0) == 'GAME_OVER:White resigned'
    assert session.read(1) == 'GAME_OVER:White resigned'
    assert session.server.wait(timeout=2) == 0
print('PASS: invalid moves preserve turn; legal moves update both boards; resignation')

with Session() as session:
    session.move(0, 'f2f3')
    session.move(1, 'e7e5')
    session.move(0, 'g2g4')
    result = session.move(1, 'd8h4', final=True)
    assert result == 'GAME_OVER:Checkmate: Black wins'
    assert session.server.wait(timeout=2) == 0
print('PASS: checkmate is detected by the server and announced to both clients')

with Session() as session:
    for player, move in ((0, 'a2a4'), (1, 'h7h5'), (0, 'a4a5'), (1, 'h5h4'),
                         (0, 'a5a6'), (1, 'h4h3'), (0, 'a6b7'), (1, 'h3g2')):
        session.move(player, move)
    for move in ('b7a8', 'b7a8k'):
        session.send(0, 'MOVE:' + move)
        assert session.read(0).startswith('ERROR:')
    session.move(0, 'b7a8q')
    session.send(1, 'GAME_OVER:resign')
    assert session.read(0) == 'GAME_OVER:Black resigned'
    assert session.read(1) == 'GAME_OVER:Black resigned'
    assert session.server.wait(timeout=2) == 0
print('PASS: promotion requires a valid piece and updates the board')

with Session() as session:
    session.files[0].close()
    session.sockets[0].close()
    assert session.read(1) == 'GAME_OVER:White disconnected'
    assert session.server.wait(timeout=2) == 0
print('PASS: disconnect informs opponent and ends the session')

for mover, quitter in ((None, 1), ('e2e4', 0)):
    with Session() as session:
        if mover:
            session.move(0, mover)
        session.send(quitter, 'GAME_OVER:resign')
        name = 'White' if quitter == 0 else 'Black'
        for player in (0, 1):
            assert session.read(player) == f'GAME_OVER:{name} resigned'
        assert session.server.wait(timeout=2) == 0
print('PASS: either player can resign while the opponent has not moved')

with Session() as session:
    session.send(1, 'MOVE:e7e5')
    assert session.read(1) == 'ERROR:It is not your turn'
    session.move(0, 'e2e4')
    session.move(1, 'e7e5')
    session.send(0, 'GAME_OVER:resign')
    for player in (0, 1):
        assert session.read(player) == 'GAME_OVER:White resigned'
    assert session.server.wait(timeout=2) == 0
print('PASS: out-of-turn moves are rejected without changing the game')

with Session() as session:
    session.sockets[0].sendall(b'MOVE:e2')  # No newline: must not block Black.
    session.send(1, 'GAME_OVER:resign')
    for player in (0, 1):
        assert session.read(player) == 'GAME_OVER:Black resigned'
    assert session.server.wait(timeout=2) == 0
print('PASS: an incomplete frame does not block the other player from resigning')

with Session() as session:
    session.sockets[0].sendall(b'MOVE:e2')
    session.send(1, 'MOVE:e7e5')
    assert session.read(1) == 'ERROR:It is not your turn'
    session.sockets[0].sendall(b'e4\n')
    for player in (0, 1):
        assert session.read(player) == 'MOVE:e2e4'
    session.send(1, 'GAME_OVER:resign')
    for player in (0, 1):
        assert session.read(player) == 'GAME_OVER:Black resigned'
    assert session.server.wait(timeout=2) == 0
print('PASS: incomplete frames are retained and completed without losing bytes')

for player in (0, 1):
    with Session() as session:
        session.files[player].close()
        session.sockets[player].close()
        name = 'White' if player == 0 else 'Black'
        assert session.read(1 - player) == f'GAME_OVER:{name} disconnected'
        assert session.server.wait(timeout=2) == 0
print('PASS: disconnects are detected for both players regardless of turn')
