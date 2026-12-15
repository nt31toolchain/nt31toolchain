"""The command prompt items of the toolchain group: one for each target
processor that the imported SDKs support. The installer makes the group
(hosts/installer.nsi.in); the SDK import adds these items through the DDE
commands of the Program Manager, which Windows NT 3.x has and which later
systems take for the Start menu.
"""
import ctypes
import os
from ctypes import wintypes

# The name of the group: ${NAME} of hosts/installer.nsi.in.
GROUP = "NT 3.1 SDK toolchain"
PROMPTS = (
    ("i686", "i386", "Intel 386 command prompt"),
    ("mipsel", "mips", "MIPS command prompt"),
    ("powerpcle", "ppc", "PowerPC command prompt"),
    ("alpha", "alpha", "Alpha command prompt"),
)
XTYP_EXECUTE = 0x4050
APPCMD_CLIENTONLY = 0x00000010
CP_WINUNICODE = 1200


def usable_targets(prefix):
    """The targets for which the import made libraries."""
    lib = os.path.join(prefix, "msdk", "lib")
    return [target for target, arch, title in PROMPTS if os.path.isdir(os.path.join(lib, arch))]


def short_path(path):
    """The 8.3 form of a path: the Program Manager takes a command without
    quotes. Windows NT 3.1 has no GetShortPathNameW; there the path stays."""
    function = getattr(ctypes.windll.kernel32, "GetShortPathNameW", None)
    if function is None:
        return path
    buffer = ctypes.create_unicode_buffer(260)
    return buffer.value if function(path, buffer, 260) else path


class ProgramManager:
    """A DDE conversation with the Program Manager (service PROGMAN)."""

    def __init__(self):
        user = ctypes.windll.user32
        self.user = user
        self.callback_type = ctypes.WINFUNCTYPE(ctypes.c_void_p, wintypes.UINT, wintypes.UINT, ctypes.c_void_p,
                                                ctypes.c_void_p, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_void_p,
                                                ctypes.c_void_p)
        self.callback = self.callback_type(lambda *arguments: 0)
        user.DdeInitializeW.argtypes = [ctypes.POINTER(wintypes.DWORD), self.callback_type, wintypes.DWORD,
                                        wintypes.DWORD]
        user.DdeCreateStringHandleW.restype = ctypes.c_void_p
        user.DdeCreateStringHandleW.argtypes = [wintypes.DWORD, wintypes.LPCWSTR, ctypes.c_int]
        user.DdeConnect.restype = ctypes.c_void_p
        user.DdeConnect.argtypes = [wintypes.DWORD, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_void_p]
        user.DdeClientTransaction.restype = ctypes.c_void_p
        user.DdeClientTransaction.argtypes = [ctypes.c_void_p, wintypes.DWORD, ctypes.c_void_p, ctypes.c_void_p,
                                              wintypes.UINT, wintypes.UINT, wintypes.DWORD,
                                              ctypes.POINTER(wintypes.DWORD)]
        user.DdeDisconnect.argtypes = [ctypes.c_void_p]
        self.instance = wintypes.DWORD(0)
        if user.DdeInitializeW(ctypes.byref(self.instance), self.callback, APPCMD_CLIENTONLY, 0) != 0:
            raise OSError("DdeInitialize failed")
        service = user.DdeCreateStringHandleW(self.instance, "PROGMAN", CP_WINUNICODE)
        self.conversation = user.DdeConnect(self.instance, service, service, None)
        if not self.conversation:
            user.DdeUninitialize(self.instance)
            raise OSError("the Program Manager does not answer (DDE service PROGMAN)")

    def execute(self, command):
        data = ctypes.create_unicode_buffer(command)
        result = wintypes.DWORD(0)
        return bool(self.user.DdeClientTransaction(ctypes.cast(data, ctypes.c_void_p), ctypes.sizeof(data),
                                                   self.conversation, None, 0, XTYP_EXECUTE, 10000,
                                                   ctypes.byref(result)))

    def close(self):
        self.user.DdeDisconnect(self.conversation)
        self.user.DdeUninitialize(self.instance)


def update(prefix, say):
    """Gives the group one prompt item for each usable target and removes
    the others. Returns False if the Program Manager did not take them."""
    python = short_path(os.path.join(prefix, "python", "python.exe"))
    script = short_path(os.path.join(prefix, "share", "nt31", "nt31_prompt.py"))
    icon = short_path(os.path.join(prefix, "share", "nt31", "nt31.ico"))
    usable = usable_targets(prefix)
    try:
        manager = ProgramManager()
    except OSError as error:
        say("No command prompt items: %s" % error)
        return False
    done = manager.execute('[CreateGroup("%s")]' % GROUP)
    for target, arch, title in PROMPTS:
        # Fails if there is no such item.
        manager.execute('[DeleteItem("%s")]' % title)
        if done and target in usable:
            done = manager.execute('[AddItem("%s %s %s","%s","%s",0)]' % (python, script, target, title, icon))
    manager.close()
    if done:
        say("Command prompt items in the group %s: %s" % (GROUP, ", ".join(usable) or "none"))
    else:
        say("The Program Manager did not take the command prompt items")
    return done
