"""Build-time cutouts for the selected Idea Library portraits.

Requires Pillow, numpy, onnxruntime and the U2NetP ONNX model. The application
ships the resulting PNGs and has no Python or inference dependency.
"""
import argparse
from pathlib import Path
import hashlib
import numpy as np
import onnxruntime as ort
from PIL import Image, ImageFilter

PORTRAITS = {
    'geralt': '55b0863b-afd5-4b1e-9b66-45fcf6f3637b',
    'spike': '641d3dcd-f98f-470c-a3b6-d77e2e2647d7',
    'kakashi': '801955ac-fde2-4335-b0d0-7b56a0334d81',
    'levi': '556d5b22-0df0-478f-979e-560ee8889982',
    'gojou': '4f62dc8b-6c09-42c2-82c4-86c7f914503a',
    'tifa': '9cb6df5a-3e95-4071-92b2-136c0677955a',
    'nier': '7fd496d6-ac67-43ad-b10d-12e775a84a1b',
    'motoko': 'bdadb4d1-0eb7-4cdf-aae5-ffa27fa3ddd3',
    'mel': 'fc144ddd-9200-4e5e-b96c-b3387ce74df1',
    'zelda': 'fffe5f78-5f35-4bf9-afdd-b1493f87365e',
}

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--images', type=Path, required=True)
    parser.add_argument('--model', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    if hashlib.md5(args.model.read_bytes()).hexdigest() != '8e83ca70e441ab06c318d82300c84806':
        raise ValueError('Unexpected U2NetP model checksum')
    args.output.mkdir(parents=True, exist_ok=True)
    options = ort.SessionOptions()
    options.intra_op_num_threads = 2
    options.inter_op_num_threads = 1
    session = ort.InferenceSession(str(args.model), sess_options=options, providers=['CPUExecutionProvider'])
    for name, uid in PORTRAITS.items():
        target = args.output / (name + '.png')
        if target.exists():
            raise FileExistsError(target)
        with Image.open(args.images / (uid + '.jpg')) as image:
            image = image.convert('RGB')
            image.thumbnail((640, 800), Image.Resampling.LANCZOS)
            array = np.asarray(image.resize((320, 320), Image.Resampling.LANCZOS), dtype=np.float32)
            array /= max(float(array.max()), 1.0)
            array = (array - np.array([.485, .456, .406], dtype=np.float32)) / np.array([.229, .224, .225], dtype=np.float32)
            tensor = np.transpose(array, (2, 0, 1))[None, ...]
            mask = session.run(None, {session.get_inputs()[0].name: tensor})[0][0, 0]
            mask = (mask - mask.min()) / max(float(mask.max() - mask.min()), 1e-8)
            alpha = Image.fromarray((mask * 255).astype('uint8')).resize(image.size, Image.Resampling.LANCZOS)
            alpha = alpha.point(lambda x: 0 if x < 24 else x)
            image.putalpha(alpha)
            bounds = alpha.getbbox()
            if not bounds:
                raise ValueError('Empty cutout: ' + name)
            image = image.crop(bounds)
            with target.open('xb') as out:
                image.save(out, format='PNG', optimize=True)
        print(name, image.size)

if __name__ == '__main__':
    main()
