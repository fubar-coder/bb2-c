; newtype - NEWTYPE records, arrays and a list
;
; Shows: a NEWTYPE with fields of several types, an array of it filled
; from Data statements, a Statement that gets a record by its address,
; and a list array (Dim List): adding, stepping through and removing
; items. Runs in the Shell window (Amiga mode).
;
; This example may be used, copied and changed without restriction.

; Without WBStartup a program started from a Workbench icon crashes.
WBStartup

NEWTYPE .Planet
  name$
  moons.w
  distance.l              ; from the sun, in million km
End NEWTYPE

; a Statement cannot take a NEWTYPE value, but a pointer to one
Statement listplanet{*p.Planet}
  NPrint LSet$(*p\name,9),RSet$(Str$(*p\moons),4)," moons",RSet$(Str$(*p\distance),6)," million km"
End Statement

; an array of 8 planets: Dim gives the highest index, 0 to 7
Dim planets.Planet(7)
For i=0 To 7
  Read planets(i)\name,planets(i)\moons,planets(i)\distance
Next
Data$ "Mercury"  : Data.w 0  : Data.l 58
Data$ "Venus"    : Data.w 0  : Data.l 108
Data$ "Earth"    : Data.w 1  : Data.l 150
Data$ "Mars"     : Data.w 2  : Data.l 228
Data$ "Jupiter"  : Data.w 95 : Data.l 778
Data$ "Saturn"   : Data.w 146: Data.l 1434
Data$ "Uranus"   : Data.w 28 : Data.l 2871
Data$ "Neptune"  : Data.w 16 : Data.l 4495

NPrint "All planets:"
For i=0 To 7
  listplanet{&planets(i)}
Next

; find the planet with the most moons
best=0
For i=1 To 7
  If planets(i)\moons>planets(best)\moons Then best=i
Next
NPrint ""
NPrint "Most moons: ",planets(best)\name
NPrint "The record takes ",SizeOf .Planet," bytes"

; a list: the planets with moons, in the order they are added
Dim List withmoons.Planet(7)
For i=0 To 7
  If planets(i)\moons>0
    If AddLast(withmoons())
      withmoons()\name=planets(i)\name,planets(i)\moons,planets(i)\distance
    EndIf
  EndIf
Next

; remove the gas giants (more than 20 moons) from the list
ResetList withmoons()
While NextItem(withmoons())
  If withmoons()\moons>20 Then KillItem withmoons()
Wend

; a new first item (Pluto is a dwarf planet)
If AddFirst(withmoons())
  withmoons()\name="Pluto",5,5906
EndIf

NPrint ""
NPrint "The list: planets with 1 to 20 moons, the dwarf planet Pluto first:"
n=0
ResetList withmoons()
While NextItem(withmoons())
  listplanet{&withmoons()}
  n+1
Wend
NPrint n," items"
End
