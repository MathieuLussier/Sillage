"""Exercise rejection paths solely on the disposable loopback QA host."""
from pathlib import Path
import datetime, os, re, socket, struct
code=(Path(os.environ.get('SILLAGE_QA_BENCH',Path(os.environ['LOCALAPPDATA'])/'Sillage/Saved/BancEssai'))/'Room.txt').read_text(encoding='utf-8-sig').strip()
match=re.fullmatch(r'127\.0\.0\.1:(\d+)/([0-9a-fA-F]{32})',code)
assert match, 'Need the isolated local QA host'
port,room=match.groups()
key=[int(room[x:x+8],16) for x in range(0,32,8)]
with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as client:
    client.settimeout(2)
    client.connect(('127.0.0.1',int(port)))
    for version,response in [(170,5),(180,5),(181,5),(190,5),(192,5),(1110,5),(2005,5),(20051,5),(20052,5),(20053,5),(20054,5),(20055,5),(20060,5),(20070,5),(20080,5),(20094,5),(20100,5),(20110,5),(20120,5),(20130,5),(20140,5),(20150,5),(20160,5),(20170,5),(20180,5),(20181,5),(20190,5),(20191,5),(20200,5),(20210,5),(20220,5),(20230,5),(20240,5),(20250,5),(20260,5),(20270,5),(20280,5),(20290,5),(20300,5),(20310,5),(20370,5),(20301,5),(20311,5),(20321,5),(20331,5),(20341,5),(20351,5),(20361,5),(20371,6)]:
        utc=int(datetime.datetime.now(datetime.timezone.utc).timestamp())-600
        payload=struct.pack('<4Iq16s4I4f2I',1,2,3,4,utc,b'Clock',0,0,0,0,0,0,0,0,0,0)+bytes(192)
        if version==20371:
            # The host must discard malformed kits before even handling the clock.
            client.settimeout(.15)
            for kit in [(1<<20,0,0),(0,8,1),(0,3,1),(0,63,4),(0,1,11),(0,64,3),(0,1|8|64|512,4),(0,4096,4)]:
                malformed=bytearray(payload)
                struct.pack_into('<II',malformed,120,kit[0],kit[1]|(kit[2]<<27))
                client.send(struct.pack('<10I',0x53474C45,version,1,1,*key,0,len(payload))+malformed)
                try:
                    client.recv(1170)
                except socket.timeout:
                    continue
                raise AssertionError('bad forge or talent loadout accepted')
            print('PASS rejected 8 invalid training packets')
            # The six new slots follow the original weapon and cloak in Loadout.
            for index in range(6):
                malformed=bytearray(payload)
                struct.pack_into('<H',malformed,104+2*index,0xffff)
                client.send(struct.pack('<10I',0x53474C45,version,1,1,*key,0,len(payload))+malformed)
                try:
                    client.recv(1170)
                except socket.timeout:
                    continue
                raise AssertionError('invalid item accepted')
            print('PASS rejected invalid equipment in all six slots')
            for charm in [-1,9]:
                malformed=bytearray(payload)
                struct.pack_into('<i',malformed,128,charm)
                client.send(struct.pack('<10I',0x53474C45,version,1,1,*key,0,len(payload))+malformed)
                try:
                    client.recv(1170)
                except socket.timeout:
                    continue
                raise AssertionError('invalid trophy accepted')
            print('PASS rejected invalid trophies')
            for schema, trait in ((2, 0), (0, 260), (1, 260)):
                malformed=bytearray(payload)
                struct.pack_into('<I',malformed,216,schema)
                struct.pack_into('<H',malformed,144,trait)
                client.send(struct.pack('<10I',0x53474C45,version,1,1,*key,0,len(payload))+malformed)
                try:
                    client.recv(1170)
                except socket.timeout:
                    continue
                raise AssertionError('invalid affix schema or trait on empty slot accepted')
            print('PASS rejected invalid affix schema and empty-slot traits')
            for off,fmt,value in [(228,'H',301),(230,'B',9),(231,'B',7),(232,'f',-1),(232,'f',float('nan'))]:
                malformed=bytearray(payload)
                struct.pack_into('<'+fmt,malformed,off,value)
                client.send(struct.pack('<10I',0x53474C45,version,1,1,*key,0,len(payload))+malformed)
                try:
                    client.recv(1170)
                except socket.timeout:
                    continue
                raise AssertionError('invalid practice pose accepted')
            print('PASS rejected invalid camp timers, beat and count')
            client.settimeout(2)
        client.send(struct.pack('<10I',0x53474C45,version,1,1,*key,0,len(payload))+payload)
        message=client.recv(1170)
        assert struct.unpack_from('<3I',message)==(0x53474C45,20371,response)
        print('PASS', 'incompatible version' if response==5 else '10 minute clock skew')
