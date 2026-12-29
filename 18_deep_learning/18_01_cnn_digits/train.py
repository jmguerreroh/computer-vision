#!/usr/bin/env python3
"""
Train a small convolutional network on data/digits.png and export it to ONNX.

Requirements:
    pip install torch onnx opencv-python

Usage:
    python3 train.py                       # writes digits_cnn.onnx here
    python3 train.py --no-regularization   # no dropout, no shifts: overfitting
    ./18_01_cnn_digits --model=digits_cnn.onnx

The repository already carries a trained data/digits_cnn.onnx, so main.cpp works
without running this. It was written with --out=../../data/digits_cnn.onnx.

digits.png is a mosaic of 100x50 cells of 20x20 pixels, with five rows of cells
per digit. The split is by columns, so every set has the same number of samples
of each digit:

    columns  0-39   training     2000 digits   the weights are fitted on them
    columns 40-49   validation    500 digits   they decide which epoch is kept
    columns 50-99   test         2500 digits   used once, at the end

The test set is the one of 17_04, so the accuracies can be compared.

Author: José Miguel Guerrero Hernández
"""

import argparse
import copy
import inspect
import os
import sys

CELL = 20            # side of a digit, in pixels
CLASSES = 10
TRAIN_COLUMNS = 40   # of the 50 on the left; the other 10 are for validation
LEFT_COLUMNS = 50    # the 50 on the right are the test set
HERE = os.path.dirname(os.path.abspath(__file__))


def parse_arguments():
    parser = argparse.ArgumentParser(
        description="Train a small CNN on data/digits.png and export it to ONNX")
    parser.add_argument("--data", default=os.path.join(HERE, "../../data/digits.png"),
                        help="mosaic of digits (default: data/digits.png)")
    parser.add_argument("--out", default="digits_cnn.onnx",
                        help="ONNX file to write (default: %(default)s)")
    parser.add_argument("--epochs", type=int, default=30, help="default: %(default)s")
    parser.add_argument("--batch", type=int, default=32,
                        help="digits per step (default: %(default)s)")
    parser.add_argument("--lr", type=float, default=0.001,
                        help="learning rate of Adam (default: %(default)s)")
    parser.add_argument("--seed", type=int, default=0, help="default: %(default)s")
    parser.add_argument("--no-regularization", action="store_true",
                        help="train without dropout and without random shifts")
    return parser.parse_args()


args = parse_arguments()   # before the imports: --help works without PyTorch

try:
    import cv2
    import numpy as np
    import torch
    from torch import nn
except ImportError as error:
    sys.exit("Error: %s.\nInstall what this script needs with:\n"
             "    pip install torch onnx opencv-python" % error)


def load_digits(path):
    """Returns the images (N, 1, 20, 20) in [0, 1] and the labels of each set."""
    mosaic = cv2.imread(path, cv2.IMREAD_GRAYSCALE)
    if mosaic is None:
        sys.exit("Error: could not load %s" % path)
    rows, columns = mosaic.shape[0] // CELL, mosaic.shape[1] // CELL
    # (rows, CELL, columns, CELL) -> (rows, columns, CELL, CELL): one image per cell
    cells = mosaic.reshape(rows, CELL, columns, CELL).transpose(0, 2, 1, 3)
    cells = cells.astype(np.float32) / 255.0
    digits = np.repeat(np.arange(CLASSES), rows // CLASSES)   # digit of each row

    def subset(first, last):
        images = torch.from_numpy(cells[:, first:last].reshape(-1, 1, CELL, CELL).copy())
        labels = torch.from_numpy(np.repeat(digits, last - first))
        return images, labels

    return (subset(0, TRAIN_COLUMNS), subset(TRAIN_COLUMNS, LEFT_COLUMNS),
            subset(LEFT_COLUMNS, columns))


def build_network(dropout):
    """Two blocks of convolution, ReLU and pooling, and two dense layers.

    The comments give the size of the output for a 20x20 digit. The last layer
    returns one score per digit, not probabilities: the loss applies softmax.
    """
    return nn.Sequential(
        nn.Conv2d(1, 16, kernel_size=3, padding=1),    # 16 x 20 x 20
        nn.ReLU(),
        nn.MaxPool2d(2),                               # 16 x 10 x 10
        nn.Conv2d(16, 32, kernel_size=3, padding=1),   # 32 x 10 x 10
        nn.ReLU(),
        nn.MaxPool2d(2),                               # 32 x 5 x 5
        nn.Flatten(),                                  # 800
        nn.Linear(32 * 5 * 5, 64),
        nn.ReLU(),
        nn.Dropout(dropout),
        nn.Linear(64, CLASSES))


def shift(images):
    """Moves each image up to one pixel in each direction, filling with black."""
    padded = nn.functional.pad(images, (1, 1, 1, 1))
    offsets = torch.randint(0, 3, (len(images), 2)).tolist()
    return torch.stack([image[:, dy:dy + CELL, dx:dx + CELL]
                        for image, (dy, dx) in zip(padded, offsets)])


def evaluate(model, images, labels):
    """Mean loss and accuracy, without dropout and without computing gradients."""
    model.eval()
    with torch.no_grad():
        scores = model(images)
        loss = nn.functional.cross_entropy(scores, labels).item()
        accuracy = (scores.argmax(1) == labels).float().mean().item()
    return loss, accuracy


def train(model, training, validation):
    """Trains the model and leaves in it the weights of the best epoch."""
    images, labels = training
    optimizer = torch.optim.Adam(model.parameters(), lr=args.lr)
    best_loss, best_epoch, best_weights = float("inf"), 0, None

    print("epoch   training loss   validation loss   validation accuracy")
    for epoch in range(1, args.epochs + 1):
        model.train()                      # turns dropout on
        total = 0.0
        for batch in torch.randperm(len(images)).split(args.batch):
            inputs = images[batch]
            if not args.no_regularization:
                inputs = shift(inputs)
            loss = nn.functional.cross_entropy(model(inputs), labels[batch])
            optimizer.zero_grad()          # the gradients add up unless cleared
            loss.backward()                # backpropagation
            optimizer.step()
            total += loss.item() * len(batch)

        validation_loss, accuracy = evaluate(model, *validation)
        mark = ""
        if validation_loss < best_loss:
            best_loss, best_epoch, mark = validation_loss, epoch, "  *"
            best_weights = copy.deepcopy(model.state_dict())
        print("%5d   %13.4f   %15.4f   %17.1f %%%s"
              % (epoch, total / len(images), validation_loss, 100 * accuracy, mark))

    model.load_state_dict(best_weights)
    print("Kept: epoch %d, the lowest validation loss (%.4f)" % (best_epoch, best_loss))


def export(model, path):
    """Writes the network in ONNX, with a free batch size."""
    # dynamo=False: the exporter torch uses by default since 2.9 writes a graph
    # that cv::dnn cannot read. See export_model.py in 18_04
    extra = {}
    if "dynamo" in inspect.signature(torch.onnx.export).parameters:
        extra["dynamo"] = False
    torch.onnx.export(model.eval(), torch.zeros(1, 1, CELL, CELL), path, opset_version=12,
                      input_names=["digits"], output_names=["scores"],
                      dynamic_axes={"digits": {0: "batch"}, "scores": {0: "batch"}}, **extra)


def main():
    if args.epochs < 1 or args.batch < 1:
        sys.exit("Error: --epochs and --batch must be at least 1")
    # The order in which the threads add up changes the last decimals, and after 30
    # epochs the network is another one. With a single thread, and so small a
    # network, the seed gives the same result every time, and it is not slower
    torch.set_num_threads(1)
    torch.manual_seed(args.seed)
    training, validation, test = load_digits(args.data)
    model = build_network(0.0 if args.no_regularization else 0.3)
    print("Digits: %d for training, %d for validation, %d for test"
          % (len(training[0]), len(validation[0]), len(test[0])))
    print("Parameters of the network: %d" % sum(p.numel() for p in model.parameters()))

    train(model, training, validation)

    # Only now, with the epoch already chosen, does the test set come in
    print("Accuracy on the test set: %.2f %%" % (100 * evaluate(model, *test)[1]))
    export(model, args.out)
    print("Saved %s (%d KB)" % (args.out, os.path.getsize(args.out) // 1000))


if __name__ == "__main__":
    main()
