#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Real loopback sockets and two processes, using synthetic game states only."""
import select,socket,struct,subprocess,sys,tempfile,threading,time
from pathlib import Path
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'targets/pc'))
import pc_build
def port():
    with socket.socket() as s:
        s.bind(('127.0.0.1',0));return s.getsockname()[1]
def fragment_proxy(listener,target,stop):
    client=server=None
    try:
        client,_=listener.accept();server=socket.create_connection(('127.0.0.1',target))
        for s in [client,server]:s.setblocking(False)
        opposite={client:server,server:client};pending={client:bytearray(),server:bytearray()};turn=0
        while not stop.is_set():
            reads,writes,_=select.select([client,server],[s for s,q in pending.items() if q],[],.02)
            for s in reads:
                data=s.recv(97)
                if not data:return
                pending[opposite[s]].extend(data)
            for s in writes:
                turn+=1;size=1+turn%23
                sent=s.send(pending[s][:size]);del pending[s][:sent]
    except (OSError,ValueError):
        if not stop.is_set():raise
    finally:
        for s in [client,server,listener]:
            if s:s.close()
with tempfile.TemporaryDirectory(prefix='paprium-net-') as name:
    folder=Path(name);exe=folder/'net.exe';env=pc_build.env()
    subprocess.run([pc_build.GCC,'-std=gnu11','-O2','-Wall','-Wextra','-Werror','-I',root/'targets/pc',root/'tests/pc_net_test.c',root/'targets/pc/pc_net.c','-lws2_32','-lbcrypt','-o',exe],env=env,check=True)
    subprocess.run([exe,'parse'],env=env,check=True)
    for mode in ['normal','slow','fragmented','identity','code','desync','malformed','save-before-hello','host-greeting']:
        number=port();codefile=folder/(mode+'.txt')
        host=subprocess.Popen([exe,'host',str(number),str(codefile),mode],env=env,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
        guest=None;proxy=None;stop=threading.Event()
        try:
            deadline=time.monotonic()+8
            while not codefile.exists() or codefile.stat().st_size != 32:
                assert host.poll() is None,'host exited before listening'
                assert time.monotonic()<deadline,'host did not start'
                time.sleep(.01)
            code=codefile.read_text()
            if mode in ['malformed','save-before-hello','host-greeting']:
                with socket.create_connection(('127.0.0.1',number)) as raw:
                    if mode=='host-greeting':
                        raw.settimeout(3);hello=b''
                        while len(hello)<244:hello+=raw.recv(244-len(hello))
                        assert struct.unpack('!III',hello[:12])==(0x50415049,1,232)
                        assert hello[-32:]==bytes(32),'Host exposed its session secret to an unauthenticated peer'
                    # Oversized length is refused from its header, without allocation.
                    message=struct.pack('!III',0x50415049,1,0xffffffff) if mode!='save-before-hello' else struct.pack('!III',0x50415049,2,8192)+bytes(8192)
                    raw.sendall(message);time.sleep(.1)
            else:
                if mode=='code':code='0'*32 if code!='0'*32 else '1'*32
                address=number
                if mode=='fragmented':
                    listener=socket.socket();listener.bind(('127.0.0.1',0));listener.listen(1);address=listener.getsockname()[1]
                    proxy=threading.Thread(target=fragment_proxy,args=(listener,number,stop),daemon=True);proxy.start()
                guest=subprocess.Popen([exe,'join',f'127.0.0.1:{address}',code,mode],env=env,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
            hout=host.communicate(timeout=30)[0].decode(errors='replace')
            gout=guest.communicate(timeout=30)[0].decode(errors='replace') if guest else ''
            if mode in ['normal','slow','fragmented']:
                assert host.returncode==guest.returncode==0,(mode,hout,gout)
                assert 'PASS frames=900' in hout and 'PASS frames=900' in gout,(hout,gout)
                assert hout.split('digest=')[1][:16]==gout.split('digest=')[1][:16]
            else:
                assert host.returncode!=0 and (guest is None or guest.returncode!=0),(mode,hout,gout)
                expected={'identity':'differs','code':'Incorrect invitation','desync':'diverged','malformed':'Malformed','save-before-hello':'Unexpected save','host-greeting':'Malformed'}[mode]
                assert expected in hout+gout,(mode,hout,gout)
            print('PASS online '+mode+': '+('900 synchronized frames' if mode in ['normal','slow','fragmented'] else 'refused/stopped safely'))
        finally:
            for proc in [host,guest]:
                if proc and proc.poll() is None:proc.kill();proc.wait()
            stop.set()
            if proxy:proxy.join(timeout=3)
print('PASS: synthetic online transport. Internet reachability and real gameplay need separate validation.')
