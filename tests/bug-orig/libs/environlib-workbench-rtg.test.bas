; environlib-workbench-rtg (#1419) - environlib reads the Workbench screen
; with GetScreenData.  For a Workbench on a graphics card Intuition gives
; substitute values of a native mode there: WBWidth, WBHeight, WBDepth and
; WBViewMode are not those of the Workbench.
; Here: the Workbench on the graphics card, 800 x 600 in 24 bit, display ID
; $50011302 (wbmode sets it before the program starts).
; Correct: the values of the Workbench screen itself, WBViewMode its
; display ID, a long.
DEFTYPE .l

!TestCase{values}
  sc=LockPubScreen_("Workbench")
  !Require{sc<>0,"workbench"}
  md.l=GetVPModeID_(sc+44)
  xw.w=Peek.w(sc+78)
  UnlockPubScreen_ 0,sc
  !Require{md=$50011302,"mode"}
  !CheckEq{WBWidth,800,"width"}
  !CheckEq{WBHeight,600,"height"}
  !CheckEq{WBDepth,24,"depth"}
  !CheckEq{WBViewMode,$50011302,"viewmode"}
  e.w=WBExtViewMode
  !CheckEq{e,xw,"extviewmode"}
!EndTestCase
