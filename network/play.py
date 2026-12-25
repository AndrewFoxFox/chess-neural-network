import os
import subprocess
from pathlib import Path

import numpy as np
import torch

from model import device

ENGINE = os.environ.get("RULES_ENGINE", Path.home() / ".chessbot/build/Release/play.exe")


def read_bits(engine, count, width):
    data = np.frombuffer(engine.stdout.read(count * width // 8), np.uint8)
    bits = np.unpackbits(data, bitorder="little").reshape(count, width)
    return torch.from_numpy(bits).to(device).float()


@torch.inference_mode()
def play(network, maia, rating, games):
    with subprocess.Popen([ENGINE, str(games)], stdin=subprocess.PIPE, stdout=subprocess.PIPE) as engine:
        while True:
            request, count = np.frombuffer(engine.stdout.read(8), np.int32)
            if request == 0:
                lines = engine.stdout.read(count).decode().splitlines()
                return [(float(result), moves) for result, *moves in map(str.split, lines)]
            if request == 1:
                answer = network(read_bits(engine, count, 768)).float()
            else:
                boards = read_bits(engine, count, 8 * 768)
                answer = maia.choose(boards, read_bits(engine, count, 4352), rating)
            engine.stdin.write(answer.cpu().numpy().tobytes())
            engine.stdin.flush()
