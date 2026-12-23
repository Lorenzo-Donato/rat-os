"""What soak_single.py asks of the system: a pipe the game reads its keys
from, and the resources of a running process. Linux and Windows."""
import os
import subprocess
import sys
import uuid

WINDOWS = sys.platform == "win32"

if WINDOWS:
    import _winapi
    import ctypes
    from ctypes import wintypes

    class Memory(ctypes.Structure):
        _fields_ = [("cb", wintypes.DWORD), ("PageFaultCount", wintypes.DWORD),
                    *((name, ctypes.c_size_t) for name in (
                        "PeakWorkingSetSize", "WorkingSetSize", "QuotaPeakPagedPoolUsage", "QuotaPagedPoolUsage",
                        "QuotaPeakNonPagedPoolUsage", "QuotaNonPagedPoolUsage", "PagefileUsage",
                        "PeakPagefileUsage", "PrivateUsage"))]

    class ProcessEntry(ctypes.Structure):
        _fields_ = [("dwSize", wintypes.DWORD), ("cntUsage", wintypes.DWORD), ("th32ProcessID", wintypes.DWORD),
                    ("th32DefaultHeapID", ctypes.c_size_t), ("th32ModuleID", wintypes.DWORD),
                    ("cntThreads", wintypes.DWORD), ("th32ParentProcessID", wintypes.DWORD),
                    ("pcPriClassBase", wintypes.LONG), ("dwFlags", wintypes.DWORD),
                    ("szExeFile", wintypes.WCHAR * 260)]

    kernel = ctypes.WinDLL("kernel32", use_last_error=True)
    kernel.K32GetProcessMemoryInfo.argtypes = [wintypes.HANDLE, ctypes.POINTER(Memory), wintypes.DWORD]
    kernel.GetProcessHandleCount.argtypes = [wintypes.HANDLE, ctypes.POINTER(wintypes.DWORD)]
    kernel.GetProcessTimes.argtypes = [wintypes.HANDLE, *[ctypes.POINTER(wintypes.FILETIME)] * 4]
    kernel.CreateToolhelp32Snapshot.argtypes = [wintypes.DWORD, wintypes.DWORD]
    kernel.CreateToolhelp32Snapshot.restype = wintypes.HANDLE
    kernel.Process32FirstW.argtypes = kernel.Process32NextW.argtypes = [wintypes.HANDLE, ctypes.POINTER(ProcessEntry)]
    kernel.CloseHandle.argtypes = [wintypes.HANDLE]
    TH32CS_SNAPPROCESS = 2
    PIPE_ACCESS_OUTBOUND = 2  # _winapi only names the other directions


class KeyPipe:
    """The write end. It is small, so a write waits for the game to read."""

    SIZE = 4096

    def __init__(self, folder):
        if WINDOWS:
            self.name = rf"\\.\pipe\ratos-{uuid.uuid4().hex}"
            self.handle = _winapi.CreateNamedPipe(self.name, PIPE_ACCESS_OUTBOUND, _winapi.PIPE_WAIT,
                                                  1, self.SIZE, 0, 0, 0)
        else:
            self.name = str((folder / "keys").resolve())
            os.mkfifo(self.name)

    def __enter__(self):
        """Waits for the game to open its end."""
        if WINDOWS:
            try:
                _winapi.ConnectNamedPipe(self.handle)
            except OSError as e:
                if e.winerror != 535:  # ERROR_PIPE_CONNECTED: the game was faster
                    raise
        else:
            import fcntl
            self.file = open(self.name, "wb", buffering=0)
            fcntl.fcntl(self.file, getattr(fcntl, "F_SETPIPE_SZ", 1031), self.SIZE)
        return self

    def write(self, text):
        data = text.encode("utf8")
        if WINDOWS:
            _winapi.WriteFile(self.handle, data)  # BrokenPipeError when the game is gone
        else:
            self.file.write(data)

    def __exit__(self, *_):
        if WINDOWS:
            _winapi.CloseHandle(self.handle)  # what is still in the pipe can be read
        else:
            self.file.close()


def linux_sample(pid):
    status = {}
    with open(f"/proc/{pid}/status") as f:
        for line in f:
            key, _, value = line.partition(":")
            status[key] = value
    with open(f"/proc/{pid}/stat") as f:
        ticks = f.read().rsplit(")", 1)[1].split()
    cpu = (int(ticks[11]) + int(ticks[12])) / os.sysconf("SC_CLK_TCK")
    return {"rss_kib": int(status["VmRSS"].split()[0]), "peak_kib": int(status["VmHWM"].split()[0]),
            "threads": int(status["Threads"]), "fds": len(os.listdir(f"/proc/{pid}/fd")), "cpu_s": round(cpu, 1)}


def windows_threads(pid):
    shot = kernel.CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0)
    entry = ProcessEntry(dwSize=ctypes.sizeof(ProcessEntry))
    try:
        found = kernel.Process32FirstW(shot, ctypes.byref(entry))
        while found and entry.th32ProcessID != pid:
            found = kernel.Process32NextW(shot, ctypes.byref(entry))
        return entry.cntThreads if found else 0
    finally:
        kernel.CloseHandle(shot)


def windows_sample(process):
    handle = int(process._handle)
    memory = Memory(cb=ctypes.sizeof(Memory))
    handles = wintypes.DWORD()
    times = [wintypes.FILETIME() for _ in range(4)]
    if not (kernel.K32GetProcessMemoryInfo(handle, ctypes.byref(memory), memory.cb) and
            kernel.GetProcessHandleCount(handle, ctypes.byref(handles)) and
            kernel.GetProcessTimes(handle, *map(ctypes.byref, times))):
        raise ctypes.WinError(ctypes.get_last_error())
    cpu = sum((t.dwHighDateTime << 32) + t.dwLowDateTime for t in times[2:]) / 1e7
    # Private bytes: Windows trims the working set of a hidden window.
    return {"private_kib": memory.PrivateUsage // 1024, "rss_kib": memory.WorkingSetSize // 1024,
            "peak_kib": memory.PeakPagefileUsage // 1024, "threads": windows_threads(process.pid),
            "fds": handles.value, "cpu_s": round(cpu, 1)}


def keep_awake():
    """While the calling thread lives, Windows neither sleeps for lack of use
    nor turns the screen off. No setting changes. A closed lid, the power
    button and an empty battery still win. False if it was refused."""
    if not WINDOWS:
        return True
    ES_CONTINUOUS, ES_SYSTEM_REQUIRED, ES_DISPLAY_REQUIRED = 0x80000000, 1, 2
    kernel.SetThreadExecutionState.argtypes = [wintypes.DWORD]
    kernel.SetThreadExecutionState.restype = wintypes.DWORD
    return kernel.SetThreadExecutionState(ES_CONTINUOUS | ES_SYSTEM_REQUIRED | ES_DISPLAY_REQUIRED) != 0


def sample(process):
    """Raises OSError or KeyError when the process is closing."""
    return windows_sample(process) if WINDOWS else linux_sample(process.pid)


if __name__ == "__main__":  # both ends, without the game
    import pathlib
    import tempfile
    import threading

    reader = "import sys\nprint(sum(1 for _ in open(sys.argv[1])), flush=True)\nsys.stdin.read()"
    with tempfile.TemporaryDirectory() as folder:
        pipe = KeyPipe(pathlib.Path(folder))
        with subprocess.Popen([sys.executable, "-c", reader, pipe.name], stdin=subprocess.PIPE,
                              stdout=subprocess.PIPE, text=True) as child:
            def feed():
                with pipe as out:
                    for i in range(5000):
                        out.write(f"wait {i}\n")
            thread = threading.Thread(target=feed)
            thread.start()
            lines = int(child.stdout.readline())
            print(lines, sample(child))
            thread.join()
        sys.exit(lines != 5000 or not keep_awake())
