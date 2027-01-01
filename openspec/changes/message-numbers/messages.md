# The messages and their numbers

17 warnings and 133 errors, 108 of the errors from `blitz2.s` and 25 from the port. All warnings are the port's. The lines are those
of commit `8b193750a`; paths are below `programs/blitz2/src/`, `blitz2.s` is that of `archive/sources/blitz2-1.95/`.

The numbers are a proposal until task 1.1. What `defer-block-heads` adds or removes by then is worked in before the numbers are fixed.
From then on a new message goes to the end, whatever its group.

## Warnings

The order is that of `shared/cmdline/warnlist.h`, with `forleave` in front of `popforstay`. The name is the option name.

| Number | Option name | Text | Raised in |
|---|---|---|---|
| BBW001 | `resclash` | `Clash in Residents: #` | `stmts.c:1783` and `:1789` |
| BBW002 | `divfrac` | `Whole division keeps its fraction` | `eval.c:9752` |
| BBW003 | `divquick` | `Whole division beside a Quick keeps its fraction` | `eval.c:9752` |
| BBW004 | `floattop` | `Quick operation computed in Float` | `eval.c:9752` |
| BBW005 | `shiftfrac` | `Whole shift computed with fraction bits` | `eval.c:9752` |
| BBW006 | `shiftwrap` | `Left shift wraps instead of saturating` | `eval.c:9752` |
| BBW007 | `longwrap` | `Float beyond the Long range wraps` | `eval.c:9768` |
| BBW008 | `datafrac` | `Fraction of a Data.b value discarded` | `tokens1.c:783` |
| BBW009 | `quickwrap` | `Whole constant wraps in a Quick` | `eval.c:9781` |
| BBW010 | `constfrac` | `Fraction of a constant discarded` | `eval.c:9784` |
| BBW011 | `decwrap` | `Decimal constant beyond the Long range wraps` | `eval.c:9619`, `:9731`, `:9740`, `:9763`, `:9855`, `tokens1.c:734` |
| BBW012 | `decpattern` | `Decimal constant compared as a bit pattern` | `eval.c:9786` |
| BBW013 | `forenter` | `Jump into a For loop` | `tokens2.c:1402` or `:1414` |
| BBW014 | `forleave` | `Goto out of a For loop without Pop For` | `tokens2.c:1402` or `:1414` |
| BBW015 | `popforstay` | `Pop For without leaving the loop` | `tokens2.c:1402` or `:1414` |
| BBW016 | `clrerrscope` | `ClrErr without SetErr in this block` | `tokens2.c:1402` or `:1414` |
| BBW017 | `seterrreturn` | `Return ends the SetErr of this subroutine` | `tokens2.c:298` |

`resclash` has two forms: `Clash in Residents: #NAME`, and `Clash in Residents: N more` behind the eighth. Both have `BBW001`.

## Errors

`$ffff` stands for the number that the compiler writes there, and the text of a library file ends with the file's name.
`CERR` stands for the text that the source gives.

### The compiler itself

| Number | Text | Raised in | Origin |
|---|---|---|---|
| BBE001 | `Out of Memory` | `parse.c:653` `nomemerr` | port, #369 |
| BBE002 | `Internal Error` | `parse.c:825` `internalerr` | port, internal check |
| BBE003 | `Blocks differ between the passes` | `parse.c:971` `passdifferr` | port, internal check |
| BBE004 | `Library not Found : $ffff.` | `parse.c:829` `noliberr` | `blitz2.s:7488` |
| BBE005 | `Token Not Found : $ffff.` | `parse.c:837` `notokerr` | `blitz2.s:7494` |
| BBE006 | `Library file not found:` | `asmlibs.c:2526` `libfileread` | port |
| BBE007 | `Library file changed:` | `asmlibs.c:2528` `libfileread` | port |
| BBE008 | `Library file not readable:` | `asmlibs.c:2535` `libfileread` | port |
| BBE009 | `Error creating Executable` | `parse.c:853` `makeexecerr` | `blitz2.s:7225` |

### The line

| Number | Text | Raised in | Origin |
|---|---|---|---|
| BBE010 | `Syntax Error` | `parse.c:921` `syntaxerr` | `blitz2.s:7422` |
| BBE011 | `Garbage at End of Line` | `parse.c:913` `illeolerr` | `blitz2.s:7383` |
| BBE012 | `No Terminating Quote` | `parse.c:910` `notqerr` | `blitz2.s:7371` |
| BBE013 | `Illegal Token` | `parse.c:908` `freeerr` | `blitz2.s:7357` |
| BBE014 | `Not Supported` | `parse.c:907` `nosuperr` | `blitz2.s:7354` |
| BBE015 | `Only Available in Blitz mode` | `parse.c:882` `blitzerr` | `blitz2.s:7299` |
| BBE016 | `Only Available in Amiga mode` | `parse.c:883` `amigaerr` | `blitz2.s:7302` |
| BBE017 | `Debugger must be enabled for STOP` | `parse.c:852` `badstoperr` | `blitz2.s:7222` |
| BBE018 | `CERR` | `tokens1.c:328` `docerr` | `blitz2.s:12293` |

### Names and labels

| Number | Text | Raised in | Origin |
|---|---|---|---|
| BBE019 | `Illegal Label Name` | `parse.c:923` `laberr` | `blitz2.s:7428` |
| BBE020 | `Duplicate Label` | `parse.c:938` `duplaberr` | `blitz2.s:7499` |
| BBE021 | `Label not Found` | `parse.c:939` `nolaberr` | `blitz2.s:7502` |
| BBE022 | `Label reference out of context` | `parse.c:859` `referr` | `blitz2.s:7243` |
| BBE023 | `Label has been used as a Constant` | `parse.c:860` `illlaberr` | `blitz2.s:7246` |
| BBE024 | `Illegal Local Name` | `parse.c:920` `nolocerr` | `blitz2.s:7416` |
| BBE025 | `Duplicate Offset Error` | `parse.c:900` `dupofferr` | `blitz2.s:7333` |
| BBE026 | `Offset not Found` | `parse.c:931` `noofferr` | `blitz2.s:7455` |
| BBE027 | `Path too Long` | `parse.c:979` `pathlongerr` | port, #16 |

### Constants and numbers

| Number | Text | Raised in | Origin |
|---|---|---|---|
| BBE028 | `Can't Assign Constant` | `parse.c:911` `illconerr` | `blitz2.s:7377` |
| BBE029 | `Illegal Constant` | `parse.c:937` `ilconsterr` | `blitz2.s:7485` |
| BBE030 | `Illegal Constant Expression` | `parse.c:977` `badconerr` | `blitz2.s:7629` |
| BBE031 | `Constant Not Found` | `parse.c:976` `cnferr` | `blitz2.s:7626` |
| BBE032 | `Numeric Over Flow` | `parse.c:927` `overerr` | `blitz2.s:7443` |
| BBE033 | `Division by Zero` | `parse.c:983` `divzeroerr` | port, #1044 |
| BBE034 | `Bad Data` | `parse.c:974` `baddaterr` | `blitz2.s:7620` |

### Types and NewTypes

| Number | Text | Raised in | Origin |
|---|---|---|---|
| BBE035 | `Illegal Type` | `parse.c:926` `illtypeerr` | `blitz2.s:7437` |
| BBE036 | `Type Not Found` | `parse.c:925` `notypeerr` | `blitz2.s:7434` |
| BBE037 | `Duplicated Type` | `parse.c:922` `typeerr` | `blitz2.s:7425` |
| BBE038 | `Type not yet defined` | `parse.c:980` `notdeferr` | port, #974 |
| BBE039 | `Type too Big` | `parse.c:928` `toolongerr` | `blitz2.s:7446` |
| BBE040 | `Type Mismatch` | `parse.c:935` `mismatcherr` | `blitz2.s:7467` |
| BBE041 | `Mismatched Types` | `parse.c:929` `rongtypeerr` | `blitz2.s:7449` |
| BBE042 | `Can't Convert Types` | `parse.c:973` `noconerr` | `blitz2.s:7617` |
| BBE043 | `End NewType without NewType` | `parse.c:924` `modeerr` | `blitz2.s:7431` |
| BBE044 | `Element isn't a pointer` | `parse.c:932` `pointerr` | `blitz2.s:7458` |
| BBE045 | `Can't Exchange different types` | `parse.c:855` `excerr2` | `blitz2.s:7231` |
| BBE046 | `Can't Exchange NewTypes` | `parse.c:856` `excerr` | `blitz2.s:7234` |

### Expressions and assignments

| Number | Text | Raised in | Origin |
|---|---|---|---|
| BBE047 | `Can't Assign Expression` | `parse.c:933` `noleterr` | `blitz2.s:7461` |
| BBE048 | `Illegal Operator for Type` | `parse.c:934` `illoperr` | `blitz2.s:7464` |
| BBE049 | `Expression too Complex` | `parse.c:887` `conmemerr` | `blitz2.s:7321` |
| BBE050 | `Precedence Stack Overflow` | `parse.c:897` `pserr` | `blitz2.s:7324` |
| BBE051 | `Too many comma's in Let` | `parse.c:946` `comerr` | `blitz2.s:7536` |
| BBE052 | `Can't use comma in Let` | `parse.c:947` `nocomerr` | `blitz2.s:7539` |

### Arrays and lists

| Number | Text | Raised in | Origin |
|---|---|---|---|
| BBE053 | `Array not yet Dim'd` | `parse.c:930` `noarrerr` | `blitz2.s:7452` |
| BBE054 | `Array not found` | `parse.c:875` `noarrayerr` | `blitz2.s:7273` |
| BBE055 | `Array is not a List` | `parse.c:876` `nolisterr` | `blitz2.s:7276` |
| BBE056 | `Illegal Array type` | `parse.c:857` `arrerr1` | `blitz2.s:7237` |
| BBE057 | `Illegal number of Dimensions` | `parse.c:912` `redimerr` | `blitz2.s:7380` |
| BBE058 | `Can't Create Variable inside Dim` | `parse.c:936` `nonewerr` | `blitz2.s:7473` |

### Blocks: If, While, Repeat, Select

| Number | Text | Raised in | Origin |
|---|---|---|---|
| BBE059 | `If Without End If` | `parse.c:951` `noenderr` | `blitz2.s:7557` |
| BBE060 | `End Condition without Condition` | `parse.c:940` `noiferr` | `blitz2.s:7508` |
| BBE061 | `Illegaly nested Condition` | `parse.c:942` `badenderr` | `blitz2.s:7514` |
| BBE062 | `Illegal Else in While Block` | `parse.c:914` `illelseerr` | `blitz2.s:7386` |
| BBE063 | `If Block too Large` | `parse.c:941` `bigiferr` | `blitz2.s:7511` |
| BBE064 | `Until without Repeat` | `parse.c:862` `unterr1` | `blitz2.s:7252` |
| BBE065 | `Repeat without Until` | `parse.c:864` `unterr3` | `blitz2.s:7258` |
| BBE066 | `Repeat Block too large` | `parse.c:863` `unterr2` | `blitz2.s:7255` |
| BBE067 | `Select without End Select` | `parse.c:861` `selerrz` | `blitz2.s:7249` |
| BBE068 | `End Select without Select` | `parse.c:878` `eselerr` | `blitz2.s:7282` |
| BBE069 | `Case Without Select` | `parse.c:880` `caseerr` | `blitz2.s:7288` |
| BBE070 | `Default without Select` | `parse.c:877` `defaerr` | `blitz2.s:7279` |
| BBE071 | `Case behind Default` | `parse.c:968` `casedeferr` | port |
| BBE072 | `Second Default in Select` | `parse.c:969` `defdeferr` | port |
| BBE073 | `Case inside another block` | `parse.c:970` `caseblockerr` | port |
| BBE074 | `Previous Case Block too Large` | `parse.c:879` `cbraerr` | `blitz2.s:7285` |

### For and Next

| Number | Text | Raised in | Origin |
|---|---|---|---|
| BBE075 | `For Without Next` | `parse.c:972` `nonexterr` | `blitz2.s:7608` |
| BBE076 | `Next without For` | `parse.c:962` `noforerr` | `blitz2.s:7602` |
| BBE077 | `Duplicate For...Next Error` | `parse.c:854` `fornexterr` | `blitz2.s:7228` |
| BBE078 | `Bad Type for For...Next` | `parse.c:961` `badforerr` | `blitz2.s:7599` |
| BBE079 | `For...Next Block to Long` | `parse.c:963` `bigforerr` | `blitz2.s:7605` |
| BBE080 | `Goto from one For loop into another` | `parse.c:965` `forjumperr` | port, #1441 |
| BBE081 | `On..Goto to different For depths` | `parse.c:966` `ongodeptherr` | port, #1441 |

### Statements, Functions and their parameters

| Number | Text | Raised in | Origin |
|---|---|---|---|
| BBE082 | `Not Enough Parameters` | `parse.c:901` `notparerr` | `blitz2.s:7336` |
| BBE083 | `Too many parameters` | `parse.c:954` `toovarerr` | `blitz2.s:7569` |
| BBE084 | `Illegal Parameter Type` | `parse.c:957` `illprocperr` | `blitz2.s:7584` |
| BBE085 | `Procedure not found` | `parse.c:953` `noprocerr` | `blitz2.s:7566` |
| BBE086 | `Duplicate Procedure name` | `parse.c:952` `dupprocerr` | `blitz2.s:7560` |
| BBE087 | `Unterminated Procedure` | `parse.c:955` `nopenderr` | `blitz2.s:7575` |
| BBE088 | `Illegal Procedure Call` | `parse.c:956` `illprocerr` | `blitz2.s:7578` |
| BBE089 | `Illegal Procedure return` | `parse.c:958` `sreterr` | `blitz2.s:7590` |
| BBE090 | `Illegal End Procedure` | `parse.c:978` `badpenderr` | `blitz2.s:7632` |
| BBE091 | `Shared outside of Procedure` | `parse.c:959` `sharederr` | `blitz2.s:7593` |
| BBE092 | `Variable already Shared` | `parse.c:960` `dupsherr` | `blitz2.s:7596` |

### SetErr, Defer and SetInt

| Number | Text | Raised in | Origin |
|---|---|---|---|
| BBE093 | `SetErr not allowed in Procedures` | `parse.c:865` `errerr1` | `blitz2.s:7264` |
| BBE094 | `Can't nest SetErr` | `parse.c:866` `errerr2` | `blitz2.s:7267` |
| BBE095 | `End SetErr without SetErr` | `parse.c:867` `errerr3` | `blitz2.s:7270` |
| BBE096 | `SetErr not allowed in SetInt` | `parse.c:868` `errerr4` | port, #1466 |
| BBE097 | `End SetErr inside another block` | `parse.c:869` `errerr5` | port, #1466 |
| BBE098 | `Block ends inside SetErr` | `parse.c:874` `errscope_crossed` | port, #1466 |
| BBE099 | `ErrFail outside SetErr` | `parse.c:870` `errerr6` | port, #1475 |
| BBE100 | `Not allowed in Defer` | `parse.c:871` `defererr1` | port, #1477 |
| BBE101 | `Defer with a variable list is not supported` | `parse.c:872` `defererr2` | port, #1477 |
| BBE102 | `Defer not allowed in SetInt` | `parse.c:873` `defererr3` | port, #1477 |
| BBE103 | `Illegal Interrupt Number` | `parse.c:884` `interr4` | `blitz2.s:7305` |
| BBE104 | `Can't use Set/ClrInt in Local Mode` | `parse.c:885` `interr3` | `blitz2.s:7311` |
| BBE105 | `SetInt without End SetInt` | `parse.c:819` `interr2` | `blitz2.s:7317` |
| BBE106 | `End SetInt without SetInt` | `parse.c:886` `interr` | `blitz2.s:7314` |

### Macros and conditional compiling

| Number | Text | Raised in | Origin |
|---|---|---|---|
| BBE107 | `Macro without End Macro` | `parse.c:848` `macenderr` | `blitz2.s:7523` |
| BBE108 | `Macro already Defined` | `parse.c:943` `dupmacerr` | `blitz2.s:7517` |
| BBE109 | `Macro not Found` | `parse.c:945` `nomacerr` | `blitz2.s:7533` |
| BBE110 | `Macro too Big` | `parse.c:944` `macbigerr` | `blitz2.s:7527` |
| BBE111 | `Macro Buffer Overflow` | `parse.c:909` `mbovererr` | `blitz2.s:7365` |
| BBE112 | `CNIF/CSIF without CEND` | `parse.c:858` `nocenderr` | `blitz2.s:7240` |
| BBE113 | `CEND without CNIF/CSIF...` | `parse.c:975` `nociferr` | `blitz2.s:7623` |
| BBE114 | `CNIF/CSIF Nested too Deep` | `parse.c:982` `cnifdeeperr` | port, #1269 |

### Includes and residents

| Number | Text | Raised in | Origin |
|---|---|---|---|
| BBE115 | `Can't open Include` | `parse.c:949` `noincerr` | `blitz2.s:7548` |
| BBE116 | `Already Included` | `parse.c:948` `alincerr` | `blitz2.s:7545` |
| BBE117 | `Error Reading File` | `parse.c:950` `readerr` | `blitz2.s:7551` |
| BBE118 | `Too many includes of text` | `cliinc.c:67` `cli_inctext` | port, console only |
| BBE119 | `Can't read include` | `cliinc.c:59` `cli_inctext` | port, console only |
| BBE120 | `Can't Load Resident` | `parse.c:899` `reserr` | `blitz2.s:7330` |
| BBE121 | `Clash in Residents` | `parse.c:898` `clasherr` | `blitz2.s:7327` |

### The inline assembler

| Number | Text | Raised in | Origin |
|---|---|---|---|
| BBE122 | `Illegal Immediate Value` | `parse.c:916` `illimmerr` | `blitz2.s:7398` |
| BBE123 | `Illegal Displacement` | `parse.c:917` `illdiserr` | `blitz2.s:7404` |
| BBE124 | `Illegal Assembler Instruction Size` | `parse.c:918` `illsizeerr` | `blitz2.s:7407` |
| BBE125 | `Illegal Assembler Addressing Mode` | `parse.c:919` `illeaerr` | `blitz2.s:7410` |
| BBE126 | `Illegal Trap Vector` | `parse.c:915` `illtraperr` | `blitz2.s:7395` |
| BBE127 | `Illegal TokeJsr token number` | `parse.c:881` `b2tokeerr` | `blitz2.s:7291` |
| BBE128 | `Operand too Long` | `parse.c:981` `oplongerr` | port, #997 |

### Direct mode of the debugger

| Number | Text | Raised in | Origin |
|---|---|---|---|
| BBE129 | `Illegal direct mode command` | `parse.c:904` `baddirerr` | `blitz2.s:7345` |
| BBE130 | `Library not Available in Direct Mode` | `parse.c:903` `dirliberr` | `blitz2.s:7342` |
| BBE131 | `Can't Create in Direct Mode` | `parse.c:906` `illdirerr` | `blitz2.s:7351` |
| BBE132 | `Not enough room in direct mode buffer` | `parse.c:905` `nodirmem` | `blitz2.s:7348` |
| BBE133 | `Cont not Currently Available` | `parse.c:902` `badconterr` | `blitz2.s:7339` |

## Texts that occur twice

- No text has two functions: each of the 124 fixed texts stands in `parse.c` once.
- `Clash in Residents` is an error for a type or a macro (BBE121) and the beginning of the warning for a constant (BBW001).
- `Out of Memory` stands in `parse.c:653` and, for blitz2-compiler and the test editor, in `shared/edstub/direct.c:29`. Both are BBE001. The
  editor shows an alert instead and no number.
- Alike but not the same: `Type Mismatch` and `Mismatched Types`; `Too many parameters` and `Not Enough Parameters`; `Illegal Token`
  and `Token Not Found`. `Library not Found` names a library by number, `Library file not found` a file on disk.

The spelling of the original (`Illegaly`, `to Long`, `comma's`) stays: programs, tests and old books name these texts.

## Messages without a number

| What | Where | Count |
|---|---|---|
| Arguments of blitz2-compiler (`unknown option -x`) | `shared/cmdline/cmdline.c`, `compargs.c:68` | 10 |
| Files of a run (`no executable written`, `cannot read the source`) | `clirun.c`, `clihooks.c:38` | 7 |
| A damaged `.xtra` file | `shared/xtra/xtra.c:104` | 18 |
| `Not enough memory for the compiler's stack` | `main.c:695` | 1 |
| The editor's own: `Couldn't open file!`, `Error reading file!`, `Error writing file!`, `Can't LoadSeg debug module!` | `programs/ted/src/core/`, `programs/ted/src/compui/run.c:37` | 4 |
| `Not Enough Object Memory Available!`, a question with two buttons | `programs/ted/src/compui/buffers.c` | 1 |
| `No Program Running`, the answer to a debugger that asks without a program | `stmts.c:2316` | 1 |
| Runtime errors of the compiled program | `libs/` | |
