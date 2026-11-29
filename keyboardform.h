/*
 * $Id: keyboardform.h,v 1.1 2004/04/01 03:37:36 arpruss Exp $
 *
 * Code imported from Plucker project.  Copyright (c) 2003-2004.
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

#ifndef PALMBIBLE_KEYBOARDFORM_H
#define PALMBIBLE_KEYBOARDFORM_H

/* handler for keyboard customization form */
Boolean KeyboardFormHandleEvent(EventType * event);
void CleanupKeyboardForm(void);

#endif
