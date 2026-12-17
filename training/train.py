"""Train an optional patch classifier on consented, labeled 128x128 RGB patches.
CSV columns: path,label,group,split. label 0 pristine / 1 tampered.
Group must identify the original physical document (all variants share a group).
No sample data is bundled, and the script never generates a claimed forensic model.
"""
import argparse
import csv
from pathlib import Path
import random
import torch
from torch import nn
from torch.utils.data import Dataset, DataLoader
from PIL import Image
import numpy as np

class Patches(Dataset):
    def __init__(self, base, entries):
        self.base, self.entries = base, entries
    def __len__(self): return len(self.entries)
    def __getitem__(self, i):
        row = self.entries[i]
        with Image.open(self.base / row["path"]) as img:
            if img.size != (128,128):
                raise ValueError(f"Expected 128x128 patch: {row['path']}")
            x = np.asarray(img.convert("RGB"), dtype=np.float32) / 255.
        return torch.from_numpy(x.transpose(2,0,1).copy()), torch.tensor([float(row["label"])])

def model():
    return nn.Sequential(nn.Conv2d(3,16,5,stride=2,padding=2),nn.ReLU(),
                         nn.Conv2d(16,32,3,stride=2,padding=1),nn.ReLU(),
                         nn.Conv2d(32,48,3,stride=2,padding=1),nn.ReLU(),
                         nn.AdaptiveAvgPool2d(1),nn.Flatten(),nn.Linear(48,1),nn.Sigmoid())

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("manifest",type=Path)
    parser.add_argument("output",type=Path)
    parser.add_argument("--epochs",type=int,default=10)
    args=parser.parse_args()
    if args.output.exists() or not 1<=args.epochs<=200:
        raise ValueError("Choose a new output and 1-200 epochs")
    random.seed(42); torch.manual_seed(42)
    with args.manifest.open(encoding="utf-8",newline="") as f: rows=list(csv.DictReader(f))
    splits={s:[] for s in ("train","validation","test")}; groups={}; paths=set()
    for r in rows:
        s=r["split"]; g=r["group"]; p=(args.manifest.parent/r["path"]).resolve()
        if not g or s not in splits or r["label"] not in ("0","1") or p in paths or (g in groups and groups[g]!=s):
            raise ValueError("Invalid label/split, duplicate input, or document group leakage")
        groups[g]=s; paths.add(p); splits[s].append(r)
    for s,rs in splits.items():
        if {r["label"] for r in rs}!={"0","1"}: raise ValueError(f"Both classes required in {s}")
    loaders={s:DataLoader(Patches(args.manifest.parent,rs),batch_size=32,shuffle=s=="train") for s,rs in splits.items()}
    net=model(); opt=torch.optim.AdamW(net.parameters(),lr=0.001); loss=nn.BCELoss()
    best=float("inf"); best_weights=None
    for epoch in range(args.epochs):
        net.train()
        for x,y in loaders["train"]:
            opt.zero_grad(); loss(net(x),y).backward(); opt.step()
        net.eval()
        with torch.no_grad():
            v=sum(loss(net(x),y).item()*len(y) for x,y in loaders["validation"])/len(splits["validation"])
        if v<best: best=v; best_weights={k:w.detach().clone() for k,w in net.state_dict().items()}
        print(f"epoch={epoch+1} validation_bce={v:.6f}")
    net.load_state_dict(best_weights); net.eval()
    tp=tn=fp=fn=0
    with torch.no_grad():
        for x,y in loaders["test"]:
            pred=net(x)>=0.8; actual=y.bool()
            tp+=int((pred&actual).sum());tn+=int((~pred&~actual).sum())
            fp+=int((pred&~actual).sum());fn+=int((~pred&actual).sum())
    print(f"Independent declared test split, threshold=.8: TP={tp} TN={tn} FP={fp} FN={fn}")
    torch.onnx.export(net,torch.zeros(1,3,128,128),str(args.output),input_names=["rgb"],output_names=["score"],opset_version=13,dynamo=False)

if __name__=="__main__": main()
