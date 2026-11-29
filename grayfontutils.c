/* $Id: grayfontutils.c,v 1.10 2005/08/16 12:35:39 arpruss Exp $ */
/*
 * $Id: grayfontutils.c,v 1.10 2005/08/16 12:35:39 arpruss Exp $
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.
 *
 */

/* This is a compatibility module for grayfont.c to make it work outside
   of the Plucker project */

static Boolean force8Bits = false;



/* Force 8 bit character set */
void GrayFntForce8Bits(Boolean state)
{
    force8Bits = state;
}


#undef TxtGlueGetNextChar
static UInt16 MyTxtGlueGetNextChar(const Char * chars, UInt16 inOffset,
    WChar * chP)
{
    if (force8Bits) {
        *chP = (UInt8) (chars[inOffset]);
        return 1;
    } else
        return TxtGlueGetNextChar(chars, inOffset, chP);
}
