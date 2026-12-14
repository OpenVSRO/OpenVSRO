#pragma once

#include <windows.h>
#include <stddef.h>
#include "BSLib/PoolStl.h"   // LWString / LList

class CStringProcessW;
struct __PML_TAG_COMMAND;
struct __PML_DATA_OUTPUT;

// CPMLParser (RTTI .?AVCPMLParser@@, vftable 0x00DE1A64, 1 slot = scalar deleting destructor
// 0x9B38F0). Polymorphic root, no base. Object size 0x20. It cuts a PML markup text into tags and text
// runs and appends them to a __PML_DATA_OUTPUT, matching every closing tag to its opening one (the
// open-tag stack) and counting the rows / cells of every <table> (the table stack).
class CPMLParser
{
public:
    // 0x9B3A30: install the vftable; both lists start empty, no document.
    CPMLParser();
    // 0x9B2D60: reset the vftable, forget the document; the lists free their nodes.
    virtual ~CPMLParser();

    // --- markup lexer helpers (free functions of the parser's source file; static here) ---------
    // 0x9B20F0: index of the last '<' of the first run of '<' (the end of the plain text before
    // the next tag), -1 when there is none.
    static int FindTagStart(const LWString& strText);
    // 0x9B2140: index of the first '>', -1 when there is none.
    static int FindTagEnd(const LWString& strText);
    // 0x9B2160: the tag id (2..14) and kind (0 generic, 1 <img>, 2 <layer>) of a tag name. Returns
    // 2 when the name is known, else 0 (both outputs 0).
    static int ClassifyTag(const LWString& strName, BYTE* pbyKind, DWORD* pdwTagId);
    // 0x9B23E0: the attribute id (2..24) of an attribute name on a tag id; 0 when not allowed there.
    static int ClassifyAttribute(DWORD dwTagId, const LWString& strName);

    // 0x9B2DC0: read the name="value" attributes of pTag from pReader (each value parsed by the tag's
    // ParseAttribute). FALSE on a malformed attribute; an unknown name ends the list (TRUE).
    BOOL ParseAttributes(__PML_TAG_COMMAND* pTag, CStringProcessW* pReader);

    // 0x9B3090: the font style flags of a '|'-separated style value (shadow 0x01, bold 0x02,
    // blur 0x04, outline 0x08, underline 0x10, glow 0x20, italic 0x40), read up to the closing '"'.
    static DWORD ParseFontStyle(CStringProcessW* pReader);
    // 0x9B3AA0: the text is a markup document (longer than 13 characters, starts with "<sml2>").
    static BOOL IsSml2Text(const LWString& strText);
    // 0x9B3B60: drop every CR, TAB and LF from the text.
    static void NormalizeMarkupWhitespace(LWString* pstrText);
    // 0x9B3E40: cut the next token off the front of the text into *pstrToken: a tag (its text
    // between '<' and '>'; returns TRUE) or the plain text before the next tag (FALSE). Text
    // without a tag is moved whole.
    static BOOL ExtractNextMarkupToken(LWString* pstrText, LWString* pstrToken);

    // 0x9B4BD0: a text run tag with the next id appended to the document. Its id; 0 for no text.
    DWORD AddTextTag(const LWString* pText);
    // 0x9B4C90: a <tr> / </tr>: the table's next row (opening) or its column count (closing).
    void  ProcessTableRow(const __PML_TAG_COMMAND* pTag);
    // 0x9B4D60: a <td>: count the cell (and the cells its colspan / rowspan cover) in its rows.
    void  ProcessTableCell(const __PML_TAG_COMMAND* pTag);
    // 0x9B4F70: an opening tag onto the open-tag stack.
    void  PushOpenTag(__PML_TAG_COMMAND* pTag);
    // 0x9B5070: the innermost open tag taken off the stack, NULL when none is open.
    __PML_TAG_COMMAND* PopOpenTag();
    // 0x9B5600: a tag token ("name attr=..." or "/name"): the tag made, parsed and appended to the
    // document. Its id; 0 when the tag is unknown or malformed.
    DWORD ParseMarkupTag(const LWString* pToken);
    // 0x9B59A0: parse the markup *pText (normalized in place) into pDocument's tags. FALSE when the text
    // is no <sml2> document or a token does not parse.
    char  ParseDocument(LWString* pText, __PML_DATA_OUTPUT* pDocument);
    // 0x9B5EE0: a <table> (its counters created, onto the table stack) or </table> (off the stack).
    void  ProcessTableTag(const __PML_TAG_COMMAND* pTag);

public:
    LList<DWORD>::Type                  m_tableStack;   // +0x04 ids of the open <table>s, front = innermost
    LList<__PML_TAG_COMMAND*>::Type     m_openTags;     // +0x10 open tags, front = innermost
    __PML_DATA_OUTPUT*                  m_pDocument;    // +0x1C the document being filled
};

C_ASSERT(sizeof(CPMLParser) == (sizeof(void*) == 8 ? 48 : 0x20));
C_ASSERT(offsetof(CPMLParser, m_tableStack) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CPMLParser, m_openTags) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(offsetof(CPMLParser, m_pDocument) == (sizeof(void*) == 8 ? 40 : 0x1C));
