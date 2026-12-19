; audiolib-diskplay-auddat (#1442) - DiskPlay writes 0 to AUDxDAT before it
; loads the first buffer and switches the audio DMA on.  With the DMA off
; the write plays one word in Paula's manual mode.  If the DMA is switched
; on before that word is over, the channel is not idle: the interrupt of
; the DMA start does not come, and DiskPlay waits for it.
; Here: a BODY of 100 bytes and a DiskBuffer of 64 (no multiple: not the
; endless loop of audiolib-diskplay-endless) at 500 samples per second, so
; that the word lasts 4 ms, longer than the first buffer takes to load.
; Needs Amiberry 8.6.0 or later to show: up to 8.5.0 its Paula went back to
; idle after the write.
; Correct: DiskPlay returns after the 100 bytes.
DEFTYPE .l

!TestCase{short_second_buffer}
  DiskBuffer 64
  DiskPlay "CORPUS:t.8svx",1
  !Check{1,"returned"}
!EndTestCase
