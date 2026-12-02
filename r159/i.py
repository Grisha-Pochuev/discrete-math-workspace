import json,sys
x=json.load(sys.stdin)
if 'shift' in x:
    y=x.pop('shift')
    with open(sys.argv[1]) as f: b=json.load(f)
    x['edges'].extend([u+y,v+y,w] for u,v,w in b)
    x['edges'].sort()
sys.stdout.write(json.dumps(x,separators=(',',':')))
