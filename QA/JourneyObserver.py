"""Capture atomic solo ledger replacements, only inside a new QA experiment.

The first redistribution can make three writes within one rendered frame.
Watch file renames, keeping read/delete sharing so a new write can finish.
The game receives no commands from the observer. JourneySteps independently
checks both CRCs, the exact set of serials, and the individual transactions.
"""
import argparse
import ctypes
from ctypes import wintypes as win
import json
import os
from pathlib import Path
import struct
import time

CASES = Path(__file__).resolve().parents[1]/'Local/Phase6/Journey'


def require(cond, message):
    if not cond:
        raise RuntimeError(message)


def observe(name):
    import msvcrt
    root = (CASES/name).resolve()
    folder = (root/'Saved/BancEssai').resolve()
    out = (root/'Etapes').resolve()
    require(os.environ.get('SILLAGE_QA_LOCAL') == '1' and root.parent==CASES.resolve()
            and folder == root/'Saved/BancEssai' and out == root/'Etapes'
            and folder.is_dir() and (out/'Build.json').is_file(), 'isolated QA only')
    require(not any(out.glob('*.sav')), 'new experiment only')
    first = 0
    if (root/'Overlap.json').is_file():
        from JourneyOverlap import initial
        first = initial(name)
    elif (root/'StageOne.json').is_file():
        from JourneyBoundary import initial
        first = initial(name)
    else:
        require(not any(folder.glob('?.sav')), 'empty profile or audited upgrade only')
    kernel = ctypes.WinDLL('kernel32', use_last_error=True)
    shared = 1 | 2 | 4  # FILE_SHARE_READ / WRITE / DELETE
    create = kernel.CreateFileW
    create.argtypes = (win.LPCWSTR, win.DWORD, win.DWORD, win.LPVOID,
                       win.DWORD, win.DWORD, win.HANDLE)
    create.restype = win.HANDLE
    close = kernel.CloseHandle
    close.argtypes = (win.HANDLE,)
    close.restype = win.BOOL
    changes = kernel.ReadDirectoryChangesW
    changes.argtypes = (win.HANDLE, win.LPVOID, win.DWORD, win.BOOL, win.DWORD,
                        ctypes.POINTER(win.DWORD), win.LPVOID, win.LPVOID)
    changes.restype = win.BOOL
    invalid = ctypes.c_void_p(-1).value
    seen, saved = set(), []
    def capture(leaf):
        path = folder/leaf
        handle = create(str(path), 0x80000000, shared, None, 3, 128, None)
        if handle == invalid:
            code = ctypes.get_last_error()
            if code in (2, 32):  # delete or uncommitted temporary file
                return
            raise ctypes.WinError(code)
        try:
            fd = msvcrt.open_osfhandle(handle, os.O_RDONLY | os.O_BINARY)
        except BaseException:
            close(handle)
            raise
        with os.fdopen(fd, 'rb') as data:
            header = data.read(16)
            require(header[:4]==b'SILE' and len(header)==16, 'ledger header')
            number, = struct.unpack_from('<Q',header,8)
            require(bool(number & 1)==(leaf=='A.sav'), 'wrong alternate')
            if number in seen:
                return
            content = header + data.read(4194304)
        require(len(content)<4194304, 'new profile too large')
        seen.add(number)
        saved.append((number, leaf, content, time.perf_counter_ns()))
    # Each record stays in memory until its batch of notifications has
    # been consumed. The destination never contains a synthetic save.
    watcher = create(str(folder), 1, shared, None, 3, 0x02000000, None)
    if watcher==invalid:
        raise ctypes.WinError(ctypes.get_last_error())
    log = []
    try:
        buffer = ctypes.create_string_buffer(65536)
        amount = win.DWORD()
        finish = False
        (out/'Observer.ready').touch(exist_ok=False)
        while not finish:
            if not changes(watcher, buffer, len(buffer), False, 1 | 8 | 16, ctypes.byref(amount), None, None):
                raise ctypes.WinError(ctypes.get_last_error())
            require(amount.value > 0, 'overflow in directory events')
            pos = 0
            while pos<amount.value:
                stride, action, length = struct.unpack_from('<III',buffer,pos)
                leaf = buffer[pos+12:pos+12+length].decode('utf-16-le')
                if leaf=='JourneyObservation.stop':
                    finish = True
                elif action in (1,3,5) and leaf in ('A.sav','B.sav'):
                    capture(leaf)
                if not stride:
                    break
                pos += stride
            if finish:
                for leaf in ('A.sav','B.sav'):
                    capture(leaf)
            for serial, leaf, data, stamp in saved:
                with (out/('%06d-%s'%(serial,leaf))).open('xb') as dest:
                    dest.write(data)
                log.append([serial, stamp])
            saved.clear()
    finally:
        close(watcher)
    with (out/'Events.json').open('x',encoding='utf8') as dest:
        json.dump(log,dest)
    require(bool(log), 'no complete writes observed')
    print('Observed',len(seen),'of',max(seen)-first,'writes')
    require(not first or seen == set(range(first+1, max(seen)+1)), 'incomplete sequence of writes')


if __name__ == '__main__':
    cmd = argparse.ArgumentParser()
    cmd.add_argument('case')
    observe(cmd.parse_args().case)
