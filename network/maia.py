import torch
from maia3.uci import Maia3UCIEngine, parse_args

from model import device


class Maia:
    def __init__(self):
        engine = Maia3UCIEngine(parse_args(["--model", "maia3-5m", "--device", device.type]))
        engine.ensure_model_loaded()
        self.model = engine.model

    def choose(self, boards, legal, rating):
        count = len(boards)
        boards = boards.view(count, 8, 12, 64).permute(0, 3, 1, 2).reshape(count, 64, 96)
        ratings = torch.full((count,), rating, device=device)
        scores = self.model(boards, ratings, ratings)[0].float()
        chances = scores.masked_fill(legal == 0, float("-inf")).softmax(1)
        return torch.multinomial(chances, 1).squeeze(1).int()
