# Writes copies of the resource files of the SDK sample "generic" that the
# resource compiler of LLVM accepts. Script for "cmake -P" with SAMPLE (the
# directory of the sample) and OUTPUT.
#
# The changes:
#  - RCINCLUDE (a statement of the 16-bit resource compiler) becomes
#    #include, and the comment lines with ";" before it get "//".
#  - File names in lower case, for a file system that distinguishes case.
#  - Two MENUITEM statements get the comma before their identifier.
#  - Two accelerators with ALT for an ASCII key are removed: the modifier
#    is permitted for virtual keys only. F1 still opens the About dialog.
#  - The characters for (C) and (R) in the code page of the SDK become
#    ASCII text.
file(MAKE_DIRECTORY ${OUTPUT})

file(READ ${SAMPLE}/generic.rc text)
string(REPLACE "\r\n" "\n" text "${text}")
string(REPLACE "Generic ICON Generic.ICO" "Generic ICON generic.ico" text "${text}")
string(REGEX REPLACE "(MENUITEM \"Paste &Link\")( +)IDM_LINK" "\\1,\\2IDM_LINK" text "${text}")
string(REGEX REPLACE "(MENUITEM \"Lin&ks\\.\\.\\.\")( +)IDM_LINKS" "\\1,\\2IDM_LINKS" text "${text}")
string(REGEX REPLACE "\n[ \t]*\"[?/]\", IDM_ABOUT, ALT" "" text "${text}")
string(REGEX REPLACE "\n; ([^\n]*)\nRCINCLUDE GENERIC\\.DLG" "\n// \\1\n#include \"generic.dlg\"" text "${text}")
string(REGEX REPLACE "\n; ([^\n]*)\nRCINCLUDE GENERIC\\.RCV" "\n// \\1\n#include \"generic.rcv\"" text "${text}")
file(WRITE ${OUTPUT}/generic.rc "${text}")

foreach(name generic.dlg generic.rcv)
  file(READ ${SAMPLE}/${name} text)
  string(REPLACE "\r\n" "\n" text "${text}")
  string(REPLACE "\\251" "(C)" text "${text}")
  string(REPLACE "\\256" "(R)" text "${text}")
  file(WRITE ${OUTPUT}/${name} "${text}")
endforeach()
file(COPY ${SAMPLE}/generic.ico DESTINATION ${OUTPUT})
