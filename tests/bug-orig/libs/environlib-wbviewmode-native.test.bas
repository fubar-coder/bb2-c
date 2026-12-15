; environlib-wbviewmode-native (#1419) - WBViewMode is the word
; ViewPort.Modes of the Workbench, which is not its display mode: Screen
; takes the display ID as its view mode (a long, #250).
; Here: the native Workbench of the test emulator (PAL high res): Screen
; with WBViewMode, then the display ID of that screen.  Assigned to a word
; the long is cut to its low word (no error without overflow checking).
; ViewPort.Modes ($C000) is no display ID: the original's Screen does not open.
; Correct: WBViewMode is the display ID of the Workbench, a long, and the
; new screen has the same; width, height, depth and WBExtViewMode are the
; screen's.
DEFTYPE .l

!TestCase{native_mode}
  sc=LockPubScreen_("Workbench")
  !Require{sc<>0,"workbench"}
  md.l=GetVPModeID_(sc+44)
  wd.w=Peek.w(sc+12) : hg.w=Peek.w(sc+14) : xw.w=Peek.w(sc+78)
  dp.w=Peek.b(Peek.l(sc+88)+5)
  UnlockPubScreen_ 0,sc
  !CheckEq{WBViewMode,md,"viewmode"}
  !CheckEq{WBWidth,wd,"width"}
  !CheckEq{WBHeight,hg,"height"}
  !CheckEq{WBDepth,dp,"depth"}
  e.w=WBExtViewMode
  !CheckEq{e,xw,"extviewmode"}
  Screen 0,0,0,640,200,2,WBViewMode,"wbviewmode",1,2
  ns.l=Peek.l(Addr Screen(0)) : id.l=0
  If ns Then id=GetVPModeID_(ns+44) : CloseScreen 0
  !CheckEq{id,md,"screen_mode"}
  v.w=WBViewMode
  !CheckEq{v&$FFFF,md&$FFFF,"low_word"}
!EndTestCase
