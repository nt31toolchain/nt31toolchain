"""The launchers of distlib for this Python.

pip makes the programs of a package (Scripts\\<name>.exe) from the launchers
of distlib, which are programs for x86 and for later versions of Windows.
This module, which site.py imports, gives distlib (pip's copy and the
package distlib) the launchers of this port in Lib\\nt31 of the
installation: also in a virtual environment and after an upgrade of pip.
"""
import os
import sys

_MODULES = ("pip._vendor.distlib.scripts", "distlib.scripts")
_DIRECTORY = os.path.join(sys.base_prefix, "Lib", "nt31")


def _get_launcher(self, kind):
    with open(os.path.join(_DIRECTORY, kind + "32.exe"), "rb") as launcher:
        return launcher.read()


class _Loader:
    """The loader of the module, and then the change of ScriptMaker."""

    def __init__(self, loader):
        self._loader = loader

    def __getattr__(self, name):
        return getattr(self._loader, name)

    def create_module(self, spec):
        return self._loader.create_module(spec)

    def exec_module(self, module):
        self._loader.exec_module(module)
        maker = getattr(module, "ScriptMaker", None)
        if maker is not None and hasattr(maker, "_get_launcher"):
            maker._get_launcher = _get_launcher


class _Finder:
    @classmethod
    def find_spec(cls, name, path=None, target=None):
        if name not in _MODULES:
            return None
        for finder in sys.meta_path:
            if finder is cls or not hasattr(finder, "find_spec"):
                continue
            spec = finder.find_spec(name, path, target)
            if spec is not None:
                if spec.loader is not None:
                    spec.loader = _Loader(spec.loader)
                return spec
        return None


if os.path.isfile(os.path.join(_DIRECTORY, "t32.exe")):
    sys.meta_path.insert(0, _Finder)
