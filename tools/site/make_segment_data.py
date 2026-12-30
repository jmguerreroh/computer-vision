#!/usr/bin/env python3
"""
Prepares what the website needs to answer the clicks of 18_05 into tools/site/segment/.

MobileSAM has two parts. The encoder looks at the whole photo and is the slow
one, so it runs here, once, on the photo of the example. The decoder, which
answers each click, is exported to ONNX to run in the browser. Both files are
versioned, because the machine that builds the site does not have PyTorch:

  football_player.bin   the output of the encoder, 256 channels of 64 x 64
  decoder.onnx          embedding and point in, three masks of 256 x 256 and
                        their scores out

They are stored in 8 bits, with one scale per channel, which takes the download
from 20 to 5 MB. The script prints how much the masks change because of it.

It uses the original code of MobileSAM (Apache 2.0) and the weights that the
download_model.sh of the example leaves in data/models/mobile_sam/:

  git clone https://github.com/ChaoningZhang/MobileSAM
  pip install torch torchvision timm onnx onnxruntime opencv-python
  python3 tools/site/make_segment_data.py MobileSAM
"""

import argparse
import os
import shutil
import sys

import cv2
import numpy as np
import onnx
from onnx import helper, numpy_helper
import onnxruntime
import torch
from torch.nn import functional

HERE = os.path.dirname(os.path.abspath(__file__))
DATA = os.path.join(os.path.dirname(os.path.dirname(HERE)), 'data')
SIDE = 1024                                  # the encoder takes 1024 x 1024
MEAN, SIGMA = (123.675, 116.28, 103.53), (58.395, 57.12, 57.375)
CLICKS = ((1116, 1205), (690, 700))          # those of the example


class Decoder(torch.nn.Module):
    """The decoder for a single click that belongs to the object."""

    def __init__(self, sam):
        super().__init__()
        prompt = sam.prompt_encoder
        self.decoder = sam.mask_decoder
        self.register_buffer('gaussian', prompt.pe_layer.positional_encoding_gaussian_matrix.clone())
        self.register_buffer('inside', prompt.point_embeddings[1].weight.data.clone())
        self.register_buffer('padding', prompt.not_a_point_embed.weight.data.clone())
        self.register_buffer('no_mask', prompt.no_mask_embed.weight.data.reshape(1, -1, 1, 1).clone())
        ticks = (torch.arange(64) + 0.5) / 64
        self.register_buffer('grid', torch.stack(
            torch.meshgrid(ticks, ticks, indexing='xy'), -1).reshape(-1, 2))

    def encode(self, positions):
        angles = (2 * positions - 1) @ self.gaussian * (2 * np.pi)
        return torch.cat([torch.sin(angles), torch.cos(angles)], -1)

    def forward(self, embedding, point):
        tokens = torch.cat([self.encode((point + 0.5) / SIDE) + self.inside, self.padding], 0)
        positions = self.encode(self.grid).T.reshape(1, 256, 64, 64)
        masks, scores = self.decoder.predict_masks(embedding, positions, tokens[None], self.no_mask)
        return masks[0, 1:], scores[0, 1:]   # the first one is for several clicks


def to_8_bits(model):
    """Every large weight as int8 and a scale per channel, undone when it loads."""
    kept, nodes = [], []
    for weight in model.graph.initializer:
        values = numpy_helper.to_array(weight)
        if values.dtype != np.float32 or values.size < 1024:
            kept.append(weight)
            continue
        user = next(n.op_type for n in model.graph.node if weight.name in n.input)
        axis = {'Transpose': 0, 'Gemm': 0, 'ConvTranspose': 1}.get(user, values.ndim - 1)
        others = tuple(i for i in range(values.ndim) if i != axis)
        scales = (np.maximum(np.abs(values).max(axis=others), 1e-9) / 127).astype(np.float32)
        shape = [-1 if i == axis else 1 for i in range(values.ndim)]
        small = np.round(values / scales.reshape(shape)).clip(-127, 127).astype(np.int8)
        kept += [numpy_helper.from_array(small, weight.name + '_int8'),
                 numpy_helper.from_array(scales, weight.name + '_scale')]
        nodes.append(helper.make_node('DequantizeLinear', [weight.name + '_int8', weight.name + '_scale'],
                                      [weight.name], axis=axis))
    nodes += list(model.graph.node)
    del model.graph.initializer[:], model.graph.node[:]
    model.graph.initializer.extend(kept)
    model.graph.node.extend(nodes)
    return model


def main():
    parser = argparse.ArgumentParser(description=__doc__.split('\n\n')[0].strip())
    parser.add_argument('repository', help='clone of github.com/ChaoningZhang/MobileSAM')
    parser.add_argument('--output', default=os.path.join(HERE, 'segment'))
    args = parser.parse_args()
    sys.path.insert(0, args.repository)
    from mobile_sam import sam_model_registry

    weights = os.path.join(DATA, 'models', 'mobile_sam', 'mobile_sam.pt')
    sam = sam_model_registry['vit_t'](checkpoint=weights).eval()
    photo = cv2.cvtColor(cv2.imread(os.path.join(DATA, 'football_player.png')), cv2.COLOR_BGR2RGB)
    height, width = photo.shape[:2]
    scale = SIDE / max(height, width)
    size = round(width * scale), round(height * scale)
    values = (cv2.resize(photo, size).astype(np.float32) - MEAN) / SIGMA
    values = torch.from_numpy(values).float().permute(2, 0, 1)[None]
    values = functional.pad(values, (0, SIDE - size[0], 0, SIDE - size[1]))

    os.makedirs(args.output, exist_ok=True)
    path = os.path.join(args.output, 'decoder.onnx')
    with torch.no_grad():
        embedding = sam.image_encoder(values)
        torch.onnx.export(Decoder(sam).eval(), (embedding, torch.zeros(1, 2)), path,
                          input_names=['embedding', 'point'], output_names=['masks', 'scores'],
                          opset_version=17, dynamo=False, do_constant_folding=False)
    model = onnx.load(path)
    whole = model.SerializeToString()
    onnx.save(to_8_bits(model), path)

    embedding = embedding.numpy()
    scales = (np.abs(embedding).max(axis=(0, 2, 3)) / 127).astype(np.float32)
    small = np.round(embedding / scales.reshape(1, -1, 1, 1)).clip(-127, 127).astype(np.int8)
    with open(os.path.join(args.output, 'football_player.bin'), 'wb') as f:
        f.write(scales.tobytes() + small.tobytes())
    shutil.copy(os.path.join(args.repository, 'LICENSE'), args.output)

    masks = []
    for network, data in ((whole, embedding), (path, small * scales.reshape(1, -1, 1, 1))):
        session = onnxruntime.InferenceSession(network, providers=['CPUExecutionProvider'])
        for click in CLICKS:
            point = np.array([click], np.float32) * np.float32(scale)
            low, scores = session.run(None, {'embedding': data.astype(np.float32), 'point': point})
            masks.append((low[:, :size[1] // 4, :size[0] // 4] > 0, scores))
    for click, (exact, scores), (light, _) in zip(CLICKS, masks[:2], masks[2:]):
        overlap = (exact & light).sum(axis=(1, 2)) / (exact | light).sum(axis=(1, 2))
        print(f'Click at {click}: area {np.round(100 * light.mean(axis=(1, 2)), 2)} %, scores '
              f'{np.round(scores, 2)}, overlap with the masks in 32 bits {np.round(overlap, 3)}')


if __name__ == '__main__':
    main()
