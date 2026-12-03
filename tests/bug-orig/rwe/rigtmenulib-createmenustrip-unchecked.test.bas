; rigtmenulib-createmenustrip-unchecked (#689) - CreateMenuStrip builds
; the NewMenu array from the object's lists without checking anything:
; with no title in the list it takes the "title" at address 0 (its text
; is the long at 4, ExecBase; its items the list at the long at 8) and
; walks whatever it finds there; CreateMenusA and GetVisualInfoA are
; not checked and the result is -1 in every case.  The array block is
; (item count + 1) * 20 bytes and the walk writes 81 bytes; the lists
; are first built up with 31 items (a 660-byte block) so that the write
; stays inside the block.  Compiled without the debugger (whose check
; would report the empty list).  First on a list that GTFreeMenu emptied
; before any strip was made of it, then on a list whose only title
; GTFreeMenu removed after a strip was made of it: the old strip is
; freed, and the one made from address 0 is what GTSetMenu attaches (the
; program reads whether the object has a strip, +0, and whether the
; window has one, its MenuStrip at +28).  What the original's walk makes
; of the second strip is not fixed (it reads unmapped addresses reached
; from address 0), so the original's cell does not declare no_strip and
; no_menu with a value.
; Correct: CreateMenuStrip on a list without titles returns 0 and leaves
; the object without a strip, also after a strip was made before (that
; one is freed); a later GTSetMenu attaches nothing.
DEFTYPE .l

!TestCase{strip}
  WbToScreen 0
  Window 0,20,30,200,80,$000E,"Menus",1,2
  DefaultOutput
  GTMenuTitle 0,0,"Pad"
  For i=0 To 30
    GTMenuItem 0,0,i,0,"Pad"
  Next
  GTFreeMenu 0,0
  r0=CreateMenuStrip(0)
  !CheckEq{r0,0,"no_title"}
  GTMenuTitle 1,0,"Project"
  For i=0 To 30
    GTMenuItem 1,0,i,0,"Open"
  Next
  r1=CreateMenuStrip(1)
  !CheckEq{r1,-1,"with_title"}
  GTFreeMenu 1,0
  r2=CreateMenuStrip(1)
  !CheckEq{r2,0,"after_free"}
  !CheckEq{Peek.l(Addr GTMenuList(1))<>0,0,"no_strip"}
  GTSetMenu 1
  !CheckEq{Peek.l(Peek.l(Addr Window(0))+28)<>0,0,"no_menu"}
!EndTestCase
