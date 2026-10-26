# The 7-Zip File Manager (7zFM.exe, all archive formats in the program) for
# GNU make: the file lists of Bundles/Fm/makefile and UI/FileManager/FM.mak
# (nmake only) with the rules of 7zip_gcc.mak. Run in CPP/7zip/Bundles/Fm:
#   make -C <source>/CPP/7zip/Bundles/Fm -f fm.mak ...
PROG = 7zFM

include ../Format7zF/Arc_gcc.mak

LOCAL_FLAGS = \
  $(LOCAL_FLAGS_ST) \
  -DZ7_LANG \
  -DZ7_DEVICE_FILE \

FM_OBJS = \
  $O/App.o \
  $O/BrowseDialog.o \
  $O/BrowseDialog2.o \
  $O/ClassDefs.o \
  $O/EnumFormatEtc.o \
  $O/ExtractCallback.o \
  $O/FileFolderPluginOpen.o \
  $O/FilePlugins.o \
  $O/FM.o \
  $O/FoldersPage.o \
  $O/FormatUtils.o \
  $O/FSFolder.o \
  $O/FSFolderCopy.o \
  $O/HelpUtils.o \
  $O/LangUtils.o \
  $O/MemDialog.o \
  $O/MenuPage.o \
  $O/MyLoadMenu.o \
  $O/OpenCallback.o \
  $O/OptionsDialog.o \
  $O/Panel.o \
  $O/PanelCopy.o \
  $O/PanelCrc.o \
  $O/PanelDrag.o \
  $O/PanelFolderChange.o \
  $O/PanelItemOpen.o \
  $O/PanelItems.o \
  $O/PanelKey.o \
  $O/PanelListNotify.o \
  $O/PanelMenu.o \
  $O/PanelOperations.o \
  $O/PanelSelect.o \
  $O/PanelSort.o \
  $O/PanelSplitFile.o \
  $O/ProgramLocation.o \
  $O/PropertyName.o \
  $O/RegistryAssociations.o \
  $O/RegistryUtils.o \
  $O/RootFolder.o \
  $O/SplitUtils.o \
  $O/StringUtils.o \
  $O/SysIconUtils.o \
  $O/TextPairs.o \
  $O/UpdateCallback100.o \
  $O/ViewSettings.o \
  $O/AboutDialog.o \
  $O/ComboDialog.o \
  $O/CopyDialog.o \
  $O/EditDialog.o \
  $O/EditPage.o \
  $O/LangPage.o \
  $O/ListViewDialog.o \
  $O/MessagesDialog.o \
  $O/OverwriteDialog.o \
  $O/PasswordDialog.o \
  $O/ProgressDialog2.o \
  $O/SettingsPage.o \
  $O/SplitDialog.o \
  $O/SystemPage.o \
  $O/VerCtrl.o \
  $O/AltStreamsFolder.o \
  $O/FSDrives.o \
  $O/LinkDialog.o \
  $O/NetFolder.o \

AGENT_OBJS = \
  $O/Agent.o \
  $O/AgentOut.o \
  $O/AgentProxy.o \
  $O/ArchiveFolder.o \
  $O/ArchiveFolderOpen.o \
  $O/ArchiveFolderOut.o \
  $O/UpdateCallbackAgent.o \

COMMON_OBJS_2 = \
  $O/CommandLineParser.o \
  $O/Lang.o \
  $O/ListFileUtils.o \
  $O/Random.o \

WIN_OBJS_2 = \
  $O/Clipboard.o \
  $O/CommonDialog.o \
  $O/DLL.o \
  $O/DllSecur.o \
  $O/ErrorMsg.o \
  $O/FileLink.o \
  $O/FileSystem.o \
  $O/MemoryGlobal.o \
  $O/MemoryLock.o \
  $O/Menu.o \
  $O/Net.o \
  $O/ProcessUtils.o \
  $O/Registry.o \
  $O/ResourceString.o \
  $O/SecurityUtils.o \
  $O/Shell.o \
  $O/SystemInfo.o \
  $O/Window.o \

WIN_CTRL_OBJS = \
  $O/ComboBox.o \
  $O/Dialog.o \
  $O/ListView.o \
  $O/PropertyPage.o \
  $O/Window2.o \

7ZIP_COMMON_OBJS_2 = \
  $O/FilePathAutoRename.o \
  $O/FileStreams.o \
  $O/MultiOutStream.o \

UI_COMMON_OBJS = \
  $O/ArchiveExtractCallback.o \
  $O/ArchiveName.o \
  $O/ArchiveOpenCallback.o \
  $O/Bench.o \
  $O/CompressCall2.o \
  $O/DefaultName.o \
  $O/EnumDirItems.o \
  $O/Extract.o \
  $O/ExtractingFilePath.o \
  $O/HashCalc.o \
  $O/LoadCodecs.o \
  $O/OpenArchive.o \
  $O/PropIDUtils.o \
  $O/SetProperties.o \
  $O/SortUtils.o \
  $O/TempFiles.o \
  $O/Update.o \
  $O/UpdateAction.o \
  $O/UpdateCallback.o \
  $O/UpdatePair.o \
  $O/UpdateProduce.o \
  $O/WorkDir.o \
  $O/ZipRegistry.o \

EXPLORER_OBJS = \
  $O/ContextMenu.o \
  $O/MyMessages.o \
  $O/RegistryContextMenu.o \

GUI_OBJS = \
  $O/BenchmarkDialog.o \
  $O/CompressDialog.o \
  $O/ExtractDialog.o \
  $O/ExtractGUI.o \
  $O/HashGUI.o \
  $O/UpdateCallbackGUI.o \
  $O/UpdateCallbackGUI2.o \
  $O/UpdateGUI.o \

OBJS = \
  $(ARC_OBJS) \
  $(FM_OBJS) \
  $(AGENT_OBJS) \
  $(COMMON_OBJS_2) \
  $(WIN_OBJS_2) \
  $(WIN_CTRL_OBJS) \
  $(7ZIP_COMMON_OBJS_2) \
  $(UI_COMMON_OBJS) \
  $(EXPLORER_OBJS) \
  $(GUI_OBJS) \
  $O/resource.o \

include ../../7zip_gcc.mak
