#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Real HTTP/SOAP via the production worker and pinned library; fake router only."""
from pathlib import Path
import http.server,os,subprocess,sys,tempfile,threading,time,xml.etree.ElementTree as ET
root=Path(__file__).resolve().parents[1];sys.path.insert(0,str(root/'targets/pc'))
import pc_build
NS='urn:schemas-upnp-org:service:WANIPConnection:1'
class Router(http.server.BaseHTTPRequestHandler):
    protocol_version='HTTP/1.1'
    def log_message(self,*a):pass
    def send(self,data,status=200):
        try:
            self.send_response(status);self.send_header('Content-Type','text/xml');self.send_header('Content-Length',str(len(data)));self.send_header('Connection','close');self.end_headers();self.wfile.write(data)
        except (BrokenPipeError,ConnectionResetError,ConnectionAbortedError):pass
    def do_GET(self):
        if self.server.mode=='timeout':time.sleep(2.5)
        control='http://8.8.8.8/control' if self.server.mode=='foreign-control' else '/control'
        xml=f'''<root xmlns="urn:schemas-upnp-org:device-1-0"><specVersion><major>1</major><minor>0</minor></specVersion><device><deviceType>urn:schemas-upnp-org:device:InternetGatewayDevice:1</deviceType><deviceList><device><deviceType>urn:schemas-upnp-org:device:WANDevice:1</deviceType><deviceList><device><deviceType>urn:schemas-upnp-org:device:WANConnectionDevice:1</deviceType><serviceList><service><serviceType>{NS}</serviceType><serviceId>urn:upnp-org:serviceId:WANIPConn1</serviceId><controlURL>{control}</controlURL><eventSubURL>/event</eventSubURL><SCPDURL>/scpd</SCPDURL></service></serviceList></device></deviceList></device></deviceList></device></root>'''
        self.send(xml.encode())
    def do_POST(self):
        size=int(self.headers.get('Content-Length','0'));assert size<=16384
        tree=ET.fromstring(self.rfile.read(size));method=next(iter(tree.find('{*}Body')));action=method.tag.split('}')[-1]
        fields={c.tag.split('}')[-1]:c.text or '' for c in method};server=self.server;server.calls.append(action)
        def fault(code):
            self.send(f'<s:Envelope xmlns:s="http://schemas.xmlsoap.org/soap/envelope/"><s:Body><s:Fault><detail><UPnPError xmlns="urn:schemas-upnp-org:control-1-0"><errorCode>{code}</errorCode><errorDescription>synthetic</errorDescription></UPnPError></detail></s:Fault></s:Body></s:Envelope>'.encode(),500)
        values={}
        if action=='GetExternalIPAddress':values={'NewExternalIPAddress':'100.64.1.2' if server.mode=='cgnat' else '8.8.8.8'+'x'*4096 if server.mode=='long-wan' else '8.8.8.8'}
        elif action=='GetSpecificPortMappingEntry':
            server.gets+=1
            if server.mode=='stolen' and server.gets>=3 and server.mapping:server.mapping['NewPortMappingDescription']='Another owner'
            if server.mapping is None:fault(714);return
            values=server.mapping
        elif action=='AddPortMapping':
            assert fields['NewLeaseDuration']=='600' and fields['NewProtocol']=='TCP'
            assert fields['NewInternalClient']=='192.168.50.10' and fields['NewInternalPort']=='27888'
            if server.mode=='permanent':fault(725);return
            server.mapping={k:fields[k] for k in ['NewInternalClient','NewInternalPort','NewPortMappingDescription','NewEnabled','NewLeaseDuration']}
            if server.mode=='ignored-lease':server.mapping['NewLeaseDuration']='0'
            if server.mode=='disabled':server.mapping['NewEnabled']='0'
            if server.mode=='cancel':time.sleep(.35)
        elif action=='DeletePortMapping':
            if server.mode=='remove-fail':fault(501);return
            assert server.mapping and server.mapping['NewPortMappingDescription'].startswith('Paprium-82-')
            server.mapping=None
        else:raise AssertionError(action)
        envelope=ET.Element('{http://schemas.xmlsoap.org/soap/envelope/}Envelope');body=ET.SubElement(envelope,'{http://schemas.xmlsoap.org/soap/envelope/}Body');response=ET.SubElement(body,'{'+NS+'}'+action+'Response')
        for k,v in values.items():ET.SubElement(response,k).text=v
        self.send(ET.tostring(envelope,encoding='utf-8',xml_declaration=True))
with tempfile.TemporaryDirectory(prefix='paprium-nat-') as name:
    folder=Path(name);exe=folder/'nat.exe';env=pc_build.env()
    objects=pc_build.compile_jobs(pc_build.nat_jobs(str(folder/'vendor'),'-O2'),4)
    subprocess.run([pc_build.GCC,'-std=gnu11','-O2','-Wall','-Wextra','-Werror','-DPC_NAT_TEST','-I',root/'targets/pc',root/'tests/pc_nat_test.c',root/'targets/pc/pc_nat.c',*objects,'-lws2_32','-lbcrypt','-liphlpapi','-o',exe],env=env,check=True)
    subprocess.run([exe,'parse'],env=env,check=True)
    for mode,expected in [('normal',0),('conflict',3),('long-desc',3),('cgnat',2),('long-wan',2),('permanent',5),('ignored-lease',6),('disabled',6),('stolen',7),('cancel',0),('instant-cancel',0),('remove-fail',8),('foreign-control',1),('timeout',1)]:
        server=http.server.ThreadingHTTPServer(('127.0.0.1',0),Router);server.daemon_threads=True
        server.mode=mode;server.mapping=None;server.calls=[];server.gets=0
        if mode in ['conflict','long-desc']:server.mapping={'NewInternalClient':'192.168.50.11','NewInternalPort':'27888','NewPortMappingDescription':'Keep this rule' if mode=='conflict' else 'x'*4096,'NewEnabled':'1','NewLeaseDuration':'0'}
        thread=threading.Thread(target=server.serve_forever,daemon=True);thread.start()
        try:
            result=subprocess.run([exe,f'http://127.0.0.1:{server.server_port}/root.xml',str(expected),mode],env=env,capture_output=True,timeout=18)
            assert result.returncode==0,(mode,result.returncode,result.stdout.decode(errors='replace'),result.stderr.decode(errors='replace'),server.calls)
            if mode=='normal':assert server.calls.count('AddPortMapping')>=2 and server.mapping is None,server.calls
            if mode in ['cancel','instant-cancel','ignored-lease','disabled']:assert server.mapping is None,mode
            if mode in ['conflict','long-desc','cgnat','long-wan','foreign-control','permanent','timeout']:assert 'DeletePortMapping' not in server.calls,server.calls
            if mode=='conflict':assert 'AddPortMapping' not in server.calls and server.mapping['NewPortMappingDescription']=='Keep this rule'
            if mode in ['long-desc','cgnat','long-wan','foreign-control','timeout']:assert 'AddPortMapping' not in server.calls,server.calls
            if mode=='stolen':assert 'DeletePortMapping' not in server.calls and server.mapping['NewPortMappingDescription']=='Another owner'
            if mode=='remove-fail':assert server.mapping is not None
            print('PASS NAT '+mode+': production SOAP lifecycle and ownership policy')
        finally:server.shutdown();server.server_close();thread.join(timeout=3)
print('PASS: synthetic router tests. Real router and Internet reachability need separate checks.')
