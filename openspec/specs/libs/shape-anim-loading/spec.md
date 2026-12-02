# libs/shape-anim-loading Specification

## Purpose
Defines how shapeslib's `LoadShape` applies the delta frames of an ANIM (operation 5) to the shapes after the first frame: the rows and planes a DLTA may change, and what a short or missing DLTA does.

## Requirements

### Requirement: A DLTA changes only its own frame
`LoadShape` SHALL apply the ops of each DLTA column only to the rows of that column inside the frame's height. An op, or the part of an op, beyond the last row SHALL write nothing; its bytes SHALL still be read, so that the next columns and planes are read from the right place. No DLTA SHALL write into another plane of the frame or behind the shape's data. This is an intended deviation from the original, which writes on into the next plane and behind the data (kind F, #1193).

#### Scenario: A skip past the last row
- **WHEN** a program loads an ANIM of 16 x 1 pixels with two planes (plane 0 $0102, plane 1 $0304) whose delta frame skips one row in plane 0 column 0 and then sets one byte to $EE
- **THEN** plane 0 of frame 1 is $0102 and plane 1 is $0304 (the original: $EE04)

#### Scenario: A run past the last row
- **WHEN** a delta frame of a picture 1 row high sets a run of 3 bytes $EE in plane 0 column 0
- **THEN** row 0 of plane 0 column 0 is $EE, and plane 1 and the memory behind the shape's data are unchanged

#### Scenario: Unique bytes that start inside the frame
- **WHEN** a delta frame of a picture 2 rows high writes 4 unique bytes $A1 $A2 $A3 $A4 into plane 0 column 0, followed by an op for column 1
- **THEN** rows 0 and 1 of column 0 are $A1 and $A2, plane 1 is unchanged, and column 1 gets its op's value

#### Scenario: A valid ANIM
- **WHEN** a program loads an ANIM whose DLTAs stay inside the frame
- **THEN** every frame is as before this change

### Requirement: A short or missing DLTA leaves the frame unchanged
When the file ends before a frame's DLTA is complete, `LoadShape` SHALL leave that frame as the copy of the frame it was made from, with none of that DLTA's ops applied. When the file ends before the frame's DLTA is found, the frame SHALL stay the copy as well. In both cases the load SHALL end after that frame, with no runtime error, and the shapes loaded before it SHALL stay as they are. The original reads the missing bytes as $FF and writes up to 255 ops of up to 127 rows per column (#1193).

#### Scenario: The file ends inside the ops
- **WHEN** a delta frame's DLTA names 3 ops for plane 0 column 0 and the file ends after the first
- **THEN** that frame equals the frame it was made from, no memory behind the shape's data is changed, and the load ends without a runtime error

#### Scenario: No DLTA
- **WHEN** an ANIM's last ANHD is followed by no DLTA before the end of the file
- **THEN** that frame equals the frame it was made from, and the load ends without a runtime error
