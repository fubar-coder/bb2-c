/*
 * newtypes.c - the types of the last compile and their fields (blitz2.s
 * 15018-15286 menu6 and its layout typereq): the COMPILER menu's VIEW
 * NEWTYPES.  The compiler gives the types and fields as data
 * (b2_firsttype, b2_firstfield), their text is the dialog's.
 */
#include <string.h>
#include <proto/intuition.h>
#include "ted.h"
#include "compui.h"

/* ------------------------------------------------ the layout
 * Generated 1:1 from the asm data:
 * xxxboN/xxxlaN Border pairs + XY lists, xxxinN IntuiTexts, xxxgaN
 * Gadgets (Flags $80 SELECTED, $100 DISABLED; Activation 4 = ENDGADGET:
 * getinput closes the dialog), xxxsgN StringInfos. */

/* forward declarations */
static struct Requester typereq;
static struct Border typereqbo1;
static WORD typereqla1[6];
static struct Border typereqla2;
static WORD typereqla3[6];
static struct Border typereqbo2;
static WORD typereqla4[6];
static struct Border typereqla5;
static WORD typereqla6[6];
static struct Border typereqbo3;
static WORD typereqla7[6];
static struct Border typereqla8;
static WORD typereqla9[6];
static struct Border typereqbo4;
static WORD typereqla10[6];
static struct Border typereqla11;
static WORD typereqla12[6];
static struct Border typereqbo5;
static WORD typereqla13[6];
static struct Border typereqla14;
static WORD typereqla15[6];
static struct Border typereqbo6;
static WORD typereqla18[6];
static struct Border typereqla19;
static WORD typereqla20[6];
static struct Border typereqbo7;
static WORD typereqla22[6];
static struct Border typereqla23;
static WORD typereqla24[6];
static struct Border typereqbo8;
static WORD typereqla26[6];
static struct Border typereqla27;
static WORD typereqla28[6];
static struct IntuiText typereqin1;
static UBYTE typereqla16[22];
static struct IntuiText typereqin2;
static UBYTE typereqla25[6];
static struct IntuiText typereqin3;
static UBYTE typereqla29[11];
static struct IntuiText typereqin4;
static UBYTE typereqla30[28];
static struct IntuiText typereqin5;
static UBYTE typereqla31[28];
static struct IntuiText typereqin6;
static UBYTE typereqla32[28];
static struct IntuiText typereqin7;
static UBYTE typereqla33[28];
static struct IntuiText typereqin8;
static UBYTE typereqla34[28];
static struct IntuiText typereqin9;
static UBYTE typereqla35[28];
static struct IntuiText typereqin10;
static UBYTE typereqla36[28];
static struct IntuiText typereqin11;
static UBYTE typereqla37[28];
static struct IntuiText typereqin12;
static UBYTE typereqla38[28];
static struct IntuiText typereqin13;
static UBYTE typereqla39[28];
static struct IntuiText typereqin14;
static UBYTE typereqla40[28];
static struct IntuiText typereqin15;
static UBYTE typereqla41[28];
static struct Gadget typereqga1;
static struct Image typereqla17;
static struct PropInfo typereqvp1;
static struct Gadget typereqga2;
static struct StringInfo typereqsg1;
static UBYTE typereqla21[32];
static struct Gadget typereqga3;
static struct Gadget typereqga4;
static struct Gadget typereqga5;
static struct Gadget typereqga6;
static struct Gadget typereqga7;
static struct Gadget typereqga8;
static struct Gadget typereqga9;
static struct Gadget typereqga10;
static struct Gadget typereqga11;
static struct Gadget typereqga12;
static struct Gadget typereqga13;
static struct Gadget typereqga14;
static struct Gadget typereqga15;
static struct Gadget typereqga16;

static struct Requester typereq = {NULL, 148, 2, 272, 172, 0, 0, (struct Gadget *)&typereqga1, (struct Border *)&typereqbo1, (struct IntuiText *)&typereqin1};
static struct Border typereqbo1 = {0, 0, 2, 1, 1, 3, (WORD *)typereqla1, (struct Border *)&typereqla2};
static WORD typereqla1[6] = {239, 24, 16, 24, 16, 123};
static struct Border typereqla2 = {0, 0, 1, 2, 1, 3, (WORD *)typereqla3, (struct Border *)&typereqbo2};
static WORD typereqla3[6] = {239, 25, 239, 123, 17, 123};
static struct Border typereqbo2 = {0, 0, 1, 2, 1, 3, (WORD *)typereqla4, (struct Border *)&typereqla5};
static WORD typereqla4[6] = {263, 20, 8, 20, 8, 127};
static struct Border typereqla5 = {0, 0, 2, 1, 1, 3, (WORD *)typereqla6, (struct Border *)&typereqbo3};
static WORD typereqla6[6] = {263, 21, 263, 127, 9, 127};
static struct Border typereqbo3 = {0, 0, 1, 2, 1, 3, (WORD *)typereqla7, (struct Border *)&typereqla8};
static WORD typereqla7[6] = {263, 132, 8, 132, 8, 151};
static struct Border typereqla8 = {0, 0, 2, 1, 1, 3, (WORD *)typereqla9, (struct Border *)&typereqbo4};
static WORD typereqla9[6] = {263, 133, 263, 151, 9, 151};
static struct Border typereqbo4 = {0, 0, 2, 1, 1, 3, (WORD *)typereqla10, (struct Border *)&typereqla11};
static WORD typereqla10[6] = {255, 136, 72, 136, 72, 147};
static struct Border typereqla11 = {0, 0, 1, 2, 1, 3, (WORD *)typereqla12, (struct Border *)&typereqbo5};
static WORD typereqla12[6] = {255, 137, 255, 147, 73, 147};
static struct Border typereqbo5 = {0, 0, 1, 2, 1, 3, (WORD *)typereqla13, (struct Border *)&typereqla14};
static WORD typereqla13[6] = {271, 0, 0, 0, 0, 171};
static struct Border typereqla14 = {0, 0, 2, 1, 1, 3, (WORD *)typereqla15, (struct Border *)&typereqbo6};
static WORD typereqla15[6] = {271, 1, 271, 171, 1, 171};
static struct Border typereqbo6 = {0, 0, 2, 1, 1, 3, (WORD *)typereqla18, (struct Border *)&typereqla19};
static WORD typereqla18[6] = {259, 26, 244, 26, 244, 121};
static struct Border typereqla19 = {0, 0, 1, 2, 1, 3, (WORD *)typereqla20, NULL};
static WORD typereqla20[6] = {259, 27, 259, 121, 245, 121};
static struct Border typereqbo7 = {0, 0, 1, 2, 1, 3, (WORD *)typereqla22, (struct Border *)&typereqla23};
static WORD typereqla22[6] = {47, 0, 0, 0, 0, 11};
static struct Border typereqla23 = {0, 0, 2, 1, 1, 3, (WORD *)typereqla24, NULL};
static WORD typereqla24[6] = {47, 1, 47, 11, 1, 11};
static struct Border typereqbo8 = {0, 0, 1, 2, 1, 3, (WORD *)typereqla26, (struct Border *)&typereqla27};
static WORD typereqla26[6] = {87, 0, 0, 0, 0, 11};
static struct Border typereqla27 = {0, 0, 2, 1, 1, 3, (WORD *)typereqla28, NULL};
static WORD typereqla28[6] = {87, 1, 87, 11, 1, 11};
static struct IntuiText typereqin1 = {1, 0, 1, 12, 6, NULL, (UBYTE *)typereqla16, NULL};
static UBYTE typereqla16[22] = "View Type Information";
static struct IntuiText typereqin2 = {1, 0, 1, 4, 2, NULL, (UBYTE *)typereqla25, NULL};
static UBYTE typereqla25[6] = "TYPE:";
static struct IntuiText typereqin3 = {1, 0, 1, 4, 2, NULL, (UBYTE *)typereqla29, NULL};
static UBYTE typereqla29[11] = " FAREWELL ";
static struct IntuiText typereqin4 = {1, 0, 1, 0, 0, NULL, (UBYTE *)typereqla30, NULL};
static UBYTE typereqla30[28] = "                           ";
static struct IntuiText typereqin5 = {1, 0, 1, 0, 0, NULL, (UBYTE *)typereqla31, NULL};
static UBYTE typereqla31[28] = "                           ";
static struct IntuiText typereqin6 = {1, 0, 1, 0, 0, NULL, (UBYTE *)typereqla32, NULL};
static UBYTE typereqla32[28] = "                           ";
static struct IntuiText typereqin7 = {1, 0, 1, 0, 0, NULL, (UBYTE *)typereqla33, NULL};
static UBYTE typereqla33[28] = "                           ";
static struct IntuiText typereqin8 = {1, 0, 1, 0, 0, NULL, (UBYTE *)typereqla34, NULL};
static UBYTE typereqla34[28] = "                           ";
static struct IntuiText typereqin9 = {1, 0, 1, 0, 0, NULL, (UBYTE *)typereqla35, NULL};
static UBYTE typereqla35[28] = "                           ";
static struct IntuiText typereqin10 = {1, 0, 1, 0, 0, NULL, (UBYTE *)typereqla36, NULL};
static UBYTE typereqla36[28] = "                           ";
static struct IntuiText typereqin11 = {1, 0, 1, 0, 0, NULL, (UBYTE *)typereqla37, NULL};
static UBYTE typereqla37[28] = "                           ";
static struct IntuiText typereqin12 = {1, 0, 1, 0, 0, NULL, (UBYTE *)typereqla38, NULL};
static UBYTE typereqla38[28] = "                           ";
static struct IntuiText typereqin13 = {1, 0, 1, 0, 0, NULL, (UBYTE *)typereqla39, NULL};
static UBYTE typereqla39[28] = "                           ";
static struct IntuiText typereqin14 = {1, 0, 1, 0, 0, NULL, (UBYTE *)typereqla40, NULL};
static UBYTE typereqla40[28] = "                           ";
static struct IntuiText typereqin15 = {1, 0, 1, 0, 0, NULL, (UBYTE *)typereqla41, NULL};
static UBYTE typereqla41[28] = "                           ";
static struct Gadget typereqga1 = {(struct Gadget *)&typereqga2, 247, 28, 10, 92, 0, 3, 3, (APTR)&typereqla17, NULL, NULL, 0, (APTR)&typereqvp1, 1, NULL};
static struct Image typereqla17 = {0};
static struct PropInfo typereqvp1 = {13, (UWORD)-1, 0, (UWORD)-1, 32768, 0, 0, 0, 0, 0, 0};
static struct Gadget typereqga2 = {(struct Gadget *)&typereqga3, 76, 138, 176, 8, 0, 1, 4, NULL, NULL, NULL, 0, (APTR)&typereqsg1, 2, NULL};
static struct StringInfo typereqsg1 = {(UBYTE *)typereqla21, (UBYTE *)undobuffer, 0, 32, 0, 0, 0, 0, 0, 0, NULL, 0, NULL};
static UBYTE typereqla21[32] = "";
static struct Gadget typereqga3 = {(struct Gadget *)&typereqga4, 16, 136, 48, 12, 0, 1, 1, (APTR)&typereqbo7, NULL, (struct IntuiText *)&typereqin2, 0, NULL, 3, NULL};
static struct Gadget typereqga4 = {(struct Gadget *)&typereqga5, 96, 156, 88, 12, 0, 5, 1, (APTR)&typereqbo8, NULL, (struct IntuiText *)&typereqin3, 0, NULL, 4, NULL};
static struct Gadget typereqga5 = {(struct Gadget *)&typereqga6, 20, 26, 216, 8, 0, 1, 1, NULL, NULL, (struct IntuiText *)&typereqin4, 0, NULL, 5, NULL};
static struct Gadget typereqga6 = {(struct Gadget *)&typereqga7, 20, 34, 216, 8, 0, 1, 1, NULL, NULL, (struct IntuiText *)&typereqin5, 0, NULL, 6, NULL};
static struct Gadget typereqga7 = {(struct Gadget *)&typereqga8, 20, 42, 216, 8, 0, 1, 1, NULL, NULL, (struct IntuiText *)&typereqin6, 0, NULL, 7, NULL};
static struct Gadget typereqga8 = {(struct Gadget *)&typereqga9, 20, 50, 216, 8, 0, 1, 1, NULL, NULL, (struct IntuiText *)&typereqin7, 0, NULL, 8, NULL};
static struct Gadget typereqga9 = {(struct Gadget *)&typereqga10, 20, 58, 216, 8, 0, 1, 1, NULL, NULL, (struct IntuiText *)&typereqin8, 0, NULL, 9, NULL};
static struct Gadget typereqga10 = {(struct Gadget *)&typereqga11, 20, 66, 216, 8, 0, 1, 1, NULL, NULL, (struct IntuiText *)&typereqin9, 0, NULL, 10, NULL};
static struct Gadget typereqga11 = {(struct Gadget *)&typereqga12, 20, 74, 216, 8, 0, 1, 1, NULL, NULL, (struct IntuiText *)&typereqin10, 0, NULL, 11, NULL};
static struct Gadget typereqga12 = {(struct Gadget *)&typereqga13, 20, 82, 216, 8, 0, 1, 1, NULL, NULL, (struct IntuiText *)&typereqin11, 0, NULL, 12, NULL};
static struct Gadget typereqga13 = {(struct Gadget *)&typereqga14, 20, 90, 216, 8, 0, 1, 1, NULL, NULL, (struct IntuiText *)&typereqin12, 0, NULL, 13, NULL};
static struct Gadget typereqga14 = {(struct Gadget *)&typereqga15, 20, 98, 216, 8, 0, 1, 1, NULL, NULL, (struct IntuiText *)&typereqin13, 0, NULL, 14, NULL};
static struct Gadget typereqga15 = {(struct Gadget *)&typereqga16, 20, 106, 216, 8, 0, 1, 1, NULL, NULL, (struct IntuiText *)&typereqin14, 0, NULL, 15, NULL};
static struct Gadget typereqga16 = {NULL, 20, 114, 216, 8, 0, 1, 1, NULL, NULL, (struct IntuiText *)&typereqin15, 0, NULL, 16, NULL};

/* ------------------------------------------------ the list */

#define LISTLINES 12
#define LINECHARS 27

/* the list lines (asm: typereqla30 + n*(typereqla31-typereqla30)) */
static UBYTE *const typelines[LISTLINES] = {
    typereqla30, typereqla31, typereqla32, typereqla33, typereqla34, typereqla35,
    typereqla36, typereqla37, typereqla38, typereqla39, typereqla40, typereqla41,
};

/* The list shown, on newtypes' stack.  DIFF: the asm keeps it in globals
   (typeat 15028, maxtypes 15029, f1 to f3 15054-15056) */
struct typelist {
    WORD at;                            /* typeat: first item shown */
    WORD max;                           /* maxtypes: number of items */
    BOOL fields;                        /* f2: the fields of `of`, else the
                                           types */
    struct b2type of;
};

/* an item of the list */
struct typeitem {
    struct b2type type;                 /* the type; of a field: its type */
    struct b2field field;               /* in a list of fields */
};

static BOOL firstitemof(const struct typelist *tl, struct typeitem *it)
{
    if (!tl->fields)
        return b2_firsttype(tedb2, &it->type);
    if (!b2_firstfield(tedb2, &tl->of, &it->field))
        return FALSE;
    it->type = it->field.type;
    return TRUE;
}

static BOOL nextitemof(const struct typelist *tl, struct typeitem *it)
{
    if (!tl->fields)
        return b2_nexttype(tedb2, &it->type);
    if (!b2_nextfield(tedb2, &it->field))
        return FALSE;
    it->type = it->field.type;
    return TRUE;
}

/* item n (from 0) of the list */
static BOOL itemat(const struct typelist *tl, WORD n, struct typeitem *it)
{
    BOOL ok = firstitemof(tl, it);

    for (; ok && n > 0; n--)
        ok = nextitemof(tl, it);
    return ok;
}

/* s to dst up to end, without its NUL: behind the last character */
static UBYTE *puttext(UBYTE *dst, const UBYTE *end, const char *s)
{
    while (*s && dst < end)
        *dst++ = *s++;
    return dst;
}

/* the text of an item in a line of blanks: a type's name; of a field its
   '*' or '@', name.type and [n] (blitz2.s:15067 showlist2) */
static void itemtext(const struct typelist *tl, const struct typeitem *it, UBYTE *dst)
{
    const UBYTE *end = dst + LINECHARS;
    const struct b2field *f = &it->field;
    UBYTE dims[12];

    if (!tl->fields) {
        puttext(dst, end, it->type.name);
        return;
    }
    if (f->flags & B2FIELD_POINTER)
        *dst++ = (f->flags & B2FIELD_AT) ? '@' : '*';
    dst = puttext(dst, end, f->name);
    dst = puttext(dst, end, ".");
    dst = puttext(dst, end, f->type.name);
    if (f->flags & B2FIELD_ARRAY) {
        uinumber(dims, f->size);
        dst = puttext(dst, end, "[");
        dst = puttext(dst, end, (const char *)dims);
        puttext(dst, end, "]");
    }
}

/* blitz2.s:15059 showlist3: the items from tl->at on into the lines */
static void showlist(const struct typelist *tl)
{
    struct typeitem it;
    BOOL ok;
    WORD i;

    for (i = 0; i < LISTLINES; i++)             /* 15018 zerotypes */
        memset(typelines[i], ' ', LINECHARS);
    ok = itemat(tl, tl->at, &it);
    for (i = 0; ok && i < LISTLINES; i++) {
        itemtext(tl, &it, typelines[i]);
        ok = nextitemof(tl, &it);
    }
}

/* a new list: the fields of a type, or (NULL) the types, from its first
   item on, with its scroll bar (15043 countlist, 15031 makebody) */
static void newlist(struct typelist *tl, const struct b2type *of)
{
    struct typeitem it;
    UWORD body = 0xffff;                /* full bodied */
    BOOL ok;

    tl->fields = of != NULL;
    if (of)
        tl->of = *of;
    tl->at = 0;
    tl->max = 0;
    for (ok = firstitemof(tl, &it); ok; ok = nextitemof(tl, &it))
        tl->max++;
    if ((UWORD)tl->max > LISTLINES)
        body = (UWORD)(((ULONG)LISTLINES << 16) / (UWORD)tl->max);  /* divu */
    typereqvp1.VertBody = body;
    typereqvp1.VertPot = 0;
    showlist(tl);
}

/* blitz2.s:15140 typeshow - list position from the prop gadget */
static void typeshow(struct typelist *tl)
{
    WORD oldat = tl->at;
    WORD range = tl->max - (LISTLINES - 1);

    if (range >= 0)
        tl->at = (WORD)(((ULONG)(UWORD)range * typereqvp1.VertPot) >> 16); /* mulu/swap */
    if (tl->at == oldat)
        return;
    showlist(tl);
    refgads(&typereqga5, LISTLINES);            /* 15152 reflist */
}

/* ------------------------------------------------ the dialog */

/* the prop gadget: poll and follow the knob until it is let go */
static void follow(struct typelist *tl)
{
    UWORD id;

    for (;;) {                                  /* .vloop */
        id = 0;
        if ((WORD)getinput2(&id) == -1 && id == 1)
            break;
        typeshow(tl);                           /* .vdo */
    }
    typeshow(tl);                               /* .vdone */
}

/* blitz2.s:15165 menu6 - Flashy Type Information.... */
void newtypes(void)
{
    struct typelist tl;
    struct typeitem it;
    WORD gadget;

    newlist(&tl, NULL);                         /* 15158 allofem */
    if (!uiopen(&typereq))                      /* fixed (#1008) */
        return;
    for (;;) {                                  /* .loop */
        actgad(&typereqga2);
        if (!uiinput(&gadget))
            continue;
        switch (gadget) {
        case 1:
            follow(&tl);
            continue;
        case 2:                                 /* a name typed into TYPE: */
            if (!typereqla21[0])
                newlist(&tl, NULL);
            else if (b2_findtype(tedb2, (const char *)typereqla21, &it.type))
                newlist(&tl, &it.type);
            else {
                DisplayBeep(myscreen);
                continue;
            }
            break;
        case 3:                                 /* TYPE: */
            typereqla21[0] = 0;
            newlist(&tl, NULL);
            break;
        case 4:
            return;                             /* FAREWELL */
        default:
            if (gadget < 5 || gadget >= 5 + LISTLINES)
                continue;
            if (!itemat(&tl, tl.at + gadget - 5, &it))
                continue;
            if (tl.fields && !it.type.newtype) {
                DisplayBeep(myscreen);
                continue;
            }
            /* 15281 typename: the name into the TYPE: gadget (MaxChars 32) */
            strncpy((char *)typereqla21, it.type.name, sizeof typereqla21 - 1);
            newlist(&tl, &it.type);             /* .gotit */
        }
        refgads(&typereqga5, LISTLINES);        /* 15152 reflist */
        refgads(&typereqga1, 2);
    }
}
