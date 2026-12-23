# Read-only protocol handshake. No user prompt, file reads or message contents.
from pathlib import Path
import json, sys, subprocess, time, os, select
script=str(Path(__file__).resolve().parents[1]/'core/link.py')
command=[sys.executable,'-IuB',script]
answer = subprocess.check_output(command+['--list'])
seats=json.loads(answer)['bozhou']['accounts']
print([(s['provider'],s['name'],s['folder'],s['access']) for s in seats],flush=True)
for seat in seats:
    if seat['id'] not in sys.argv[1:]:continue
    agy=seat['provider']=='agy'
    fld=seat['folder'].replace(chr(92),'/')
    p=subprocess.Popen(command+[seat['id'],'/mnt/'+fld[0].lower()+fld[2:]],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.PIPE,bufsize=0)
    def send(i,name,**params):
        msg={'method':name,'params':params}
        if i:msg['id']=i
        if agy:msg['jsonrpc']='2.0'
        p.stdin.write((json.dumps(msg)+'\n').encode())
    def get(i):
        while select.select([p.stdout],[],[],35)[0]:
            line=p.stdout.readline()
            if not line:
                print('EOF',p.wait(),p.stderr.read(150).decode(errors='replace'));raise RuntimeError()
            out=json.loads(line)
            if 'bozhou' in out:print(out);continue
            if out.get('id')==i:
                if 'error' in out:print(str(out['error'])[:240])
                return out.get('result') or {}
        raise TimeoutError()
    try:
        info=dict(clientInfo=dict(name='bozhou_desk',version='1.0.0'))
        send(1,'initialize',**info,**(dict(protocolVersion=1,clientCapabilities={}) if agy else dict(capabilities={'experimentalApi':False})))
        print('ready',seat['id'],list(get(1)))
        if agy:
            send(2,'session/list',cwd='/workspace')
            print('list',list(get(2)))
        else:
            send(None,'initialized')
            send(2,'model/list')
            print('models',[(m['id'],m.get('displayName')) for m in get(2)['data']][:4])
            send(3,'thread/list',limit=2,cwd='/workspace')
            print('threads',list(get(3)))
    finally:
        p.stdin.close()
        try:p.wait(timeout=10)
        except subprocess.TimeoutExpired:p.terminate()
