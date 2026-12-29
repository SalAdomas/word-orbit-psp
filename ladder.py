"""Build shortest paths back from POOP using one-letter edits."""
from collections import deque,Counter
from pathlib import Path
from string import ascii_uppercase
def ladder():
    words=sorted(set(Path('assets/ladder.txt').read_text().split()))
    common=set(Path('assets/common.txt').read_text().split())
    preferred=common|set(Path('assets/links.txt').read_text().split())
    assert all(len(w)==4 and w.isascii() and w.isupper() and w.isalpha() for w in words)
    idx={w:i for i,w in enumerate(words)}
    def edits(word):
        for i in range(4):
            for ch in ascii_uppercase:
                if ch!=word[i]:
                    w=word[:i]+ch+word[i+1:]
                    if w in idx: yield w
    dist={'POOP':0}
    nextword={'POOP':'POOP'}
    cost={'POOP':0}
    queue=deque(['POOP'])
    while queue:
        v=queue.popleft()
        for w in edits(v):
            d=dist[v]+1
            if w not in dist:
                dist[w]=d
                queue.append(w)
            if d==dist[w] and (w not in cost or cost[v]+(w not in preferred)<cost[w]):
                cost[w]=cost[v]+(w not in preferred)
                nextword[w]=v
    starts=[idx[w] for w in words if w in common and 2<=dist.get(w,0)<=8 and cost[w]==0]
    assert len(starts)>1 and idx['GERM'] in starts
    return words,starts,[idx[nextword.get(w,w)] for w in words],[dist.get(w,255) for w in words]
if __name__=='__main__':
    words,starts,nxt,dist=ladder()
    print(len(starts),Counter(dist[i] for i in starts))
    used=set()
    for i in starts:
        while dist[i]:
            i=nxt[i]
            used.add(words[i])
    print(' '.join(sorted(used)))
    i=words.index('GERM')
    while dist[i]:
        print(words[i],dist[i])
        i=nxt[i]
