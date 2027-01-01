@echo off
rem Native Windows Borland C++ 5.0 (BCC32 + IMPLIB + TLINK32) build for FW_FTRIV.DLL (Worldgroup 3.x NT)
if "%BC5%"=="" set BC5=C:\BC5
if "%WGDEV%"=="" set WGDEV=C:\WGDEV
if "%FWDEPS%"=="" set FWDEPS=C:\WGSERV
if not exist obj mkdir obj
if not exist out mkdir out
set CFLAGS=-c -w- -3 -a4 -WM -D_RTLDLL -d -K -k- -DGCWINNT
for %%F in (FW_FTCFG FW_FTSTS FW_FTUTL FW_FTHGH FW_TPREF FW_FTGAM FW_FTRIV FW_MEM FW_ACODE FW_BTV FW_RND FW_LOG FW_OUT FW_GAME GTCINFO FW_DEBUG) do (
    %BC5%\BIN\BCC32 %CFLAGS% -I..\src -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\%%F.OBJ ..\src\%%F.CPP
    if errorlevel 1 exit /b 1
)
for %%D in (fw_qserv fw_msg fw_act) do (
    %BC5%\BIN\IMPLIB obj\%%D.lib %FWDEPS%\%%D.DLL
    if errorlevel 1 exit /b 1
)
%BC5%\BIN\TLINK32 -Tpd -ap -c -m -V3.10 %BC5%\LIB\C0D32.OBJ obj\FW_FTCFG.OBJ obj\FW_FTSTS.OBJ obj\FW_FTUTL.OBJ obj\FW_FTHGH.OBJ obj\FW_TPREF.OBJ obj\FW_FTGAM.OBJ obj\FW_FTRIV.OBJ obj\FW_MEM.OBJ obj\FW_ACODE.OBJ obj\FW_BTV.OBJ obj\FW_RND.OBJ obj\FW_LOG.OBJ obj\FW_OUT.OBJ obj\FW_GAME.OBJ obj\GTCINFO.OBJ obj\FW_DEBUG.OBJ,out\fw_ftriv.DLL,out\FW_FTRIV.MAP,%BC5%\LIB\CW32MTI.LIB %BC5%\LIB\IMPORT32.LIB %WGDEV%\LIB\wgserver.lib %WGDEV%\LIB\galgsbl.lib obj\fw_qserv.lib obj\fw_msg.lib obj\fw_act.lib
if errorlevel 1 exit /b 1
if exist out\FW_FTRIV.DLL del out\FW_FTRIV.DLL
ren out\fw_ftriv.DLL FW_FTRIV.DLL
if exist FW_FTRIV.MSG %WGDEV%\BIN\WGSMSX.EXE FW_FTRIV.MSG
echo Built out\FW_FTRIV.DLL
