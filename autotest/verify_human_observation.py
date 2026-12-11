"""Verify passive real-time recording without allowing mailbox gameplay actions."""
import json
from pathlib import Path
import sys
import time
from live import LiveClient


def verify(output):
    """Check that the real clock runs, observer commands cannot play, and records survive quit."""
    client=LiveClient(output)
    first=client.send([{'op':'observe'}],full_state=True)
    assert 'haveCardCount' in first['state'], 'explicit full response must remain available'
    time.sleep(2.5)
    second=client.send([{'op':'advance','steps':120},{'op':'player_plant','slot':0,'row':0,'col':0}])
    assert all(r['reason']=='human_observation_read_only' for r in second['results'])
    assert second['state']['coldStorage']['elapsed']>first['state']['coldStorage']['elapsed']+1
    assert not second['state']['plants']
    assert 'haveCardCount' not in second['state'], 'ordinary response must remain compact'
    assert second['state']['coldStorage']['productionRules']['maximumYield']==18
    assert second['state']['coldStorage']['productionRules']['initialYield']==4
    records=[json.loads(line) for line in (client.mailbox/'observations.jsonl').read_text().splitlines()]
    assert len(records)>=2 and records[-1]['simulationSteps']>records[0]['simulationSteps']
    assert all(row['state']['testAudio']['muted'] for row in records)
    assert all('haveCardCount' not in row['state'] for row in records), 'full query leaked into passive recording'
    client.send([{'op':'quit'}])
    print('Passive time, read-only mailbox, full reply with compact recording and production rules passed.')

def verify_workshop(output):
    """Check successive workshop samples against the live compact and full projections."""
    client = LiveClient(output)
    try:
        deadline = time.monotonic() + 60
        while True:
            reply = client.send([{"op": "observe"}])["state"]["workshop"]
            if reply["phaseName"] == "planning" and reply["completedWaves"] == 1:
                break
            if time.monotonic() >= deadline:
                raise TimeoutError("First workshop wave did not complete")
            time.sleep(1)
        full = client.send([{"op": "observe"}], full_state=True)["state"]["workshop"]
        assert full["cells"] and "cells" not in reply
        assert all(full[key] == value for key, value in reply.items())
    finally:
        client.send([{"op": "quit"}])
    records = (client.mailbox / "observations.jsonl").read_bytes().splitlines()
    samples = [json.loads(line)["state"]["workshop"] for line in records]
    assert all(sample.keys() == reply.keys() for sample in samples)
    assault = [sample for sample in samples if sample["phaseName"] == "assault"]
    assert len(assault) >= 2 and assault[-1]["energy"] > assault[0]["energy"]
    assert all(sample["completedWaves"] == 0 and sample["plannedCount"] == 3 for sample in assault)
    assert samples[-1] == reply
    print("Workshop live replies and consecutive passive samples contain the same compact battle fields.")


if __name__=='__main__':
    root = Path('build/clang-release/autotest/out')
    if '--workshop' in sys.argv:
        verify_workshop(root / 'human_workshop_observation_contract')
    else:
        verify(root / 'human_observation_contract')
