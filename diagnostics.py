"""Receive Rex3DS numeric diagnostics on the same LAN. No remote commands."""
import ipaddress,os,pathlib,re,socket,time,datetime,sys,secrets,subprocess
path=pathlib.Path(__file__).resolve().parent
config=path/'debug.cfg'
if '--setup' in sys.argv:
    ip=subprocess.check_output(['ipconfig','getifaddr','en0'],text=True).strip()
    if not ipaddress.ip_address(ip).is_private: raise SystemExit('LAN IPv4 required')
    config.write_text(ip+' '+secrets.token_hex(8)+'\n')
    print('Copy debug.cfg to /3ds/Rex3DS/ on SD')
    sys.exit()
ip,tag=config.read_text().split()
log=path/'diagnostics.log'
allowed=set('BEGIN END NET RESUME HEAP TRAFFIC DRAW TRIM CENTER PHOTO QR_MISS QR_TYPE SCAN MEMORY CAM_INIT SIZE FORMAT MAX_BYTES TRANSFER ACTIVATE ERROR_EVENT CLEAR RECEIVE CAPTURE WAIT BUFFER REQUEUE FRAME PREVIEW QR_OK CAM_ERROR CANCEL CAM_CLOSE SCREEN TAILNET REX LIST DISCONNECT AGENT'.split())
pattern=re.compile(rb'RP11 ([a-f0-9]{16}) ([0-9]{1,10}) ([0-9]{1,20}) ([A-Z_]{1,24}) ([0-9A-F]{8}) (-?[0-9]{1,11}) (-?[0-9]{1,11})')
def receive():
    with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as srv,log.open('a', buffering=1) as out:
        srv.bind((ip,34825));srv.settimeout(1)
        end=time.monotonic()+3600
        print('Rex3DS 1.7.2 • '+ip+' • R on the server screen • Ctrl+C stops • 60 min')
        limit=0
        while time.monotonic()<end and limit<16000:
            try: body,addr=srv.recvfrom(256)
            except TimeoutError:continue
            if not ipaddress.ip_address(addr[0]).is_private:continue
            m=pattern.fullmatch(body)
            if not m or not secrets.compare_digest(m[1],tag.encode()) or m[4].decode() not in allowed: continue
            t=datetime.datetime.now().isoformat(timespec='seconds')
            line=t+'  '+' '.join(x.decode() for x in m.groups()[1:])
            print(line,flush=True);print(line,file=out)
            limit+=1
if __name__=='__main__':
    try:receive()
    except KeyboardInterrupt:pass
