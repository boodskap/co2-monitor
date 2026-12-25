"""Stands the 3D model up as it hangs on a wall, for the cutaway: turn_model.py model.json wall_model.json"""
import json, sys

model = json.load(open(sys.argv[1], encoding="utf-8"))
for body in model["bodies"]:
    m = body["matrix"]  # four columns, one after the other
    for i in range(0, 16, 4):
        m[i + 1], m[i + 2] = -m[i + 2], m[i + 1]
json.dump(model, open(sys.argv[2], "w", encoding="utf-8"))
