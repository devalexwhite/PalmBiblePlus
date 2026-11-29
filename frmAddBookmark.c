//-----------------------------------------------------------------------
// Headers
//-----------------------------------------------------------------------

#include <PalmOS.h>
#include "PalmBible.h"
#include "Palmbible_Res.h"
#include "PalmChars.h"
#include "util.h"
#include "DIA.h"

//-----------------------------------------------------------------------
// Internal constants
//-----------------------------------------------------------------------

//-----------------------------------------------------------------------
// Local functions
//-----------------------------------------------------------------------

//-----------------------------------------------------------------------
extern Boolean renCopyRef;
extern UInt16 xrefChapter, xrefVerse;

//-----------------------------------------------------------------------
// Private variables
//-----------------------------------------------------------------------

static BookmarkType fbmBookmark;
static BookmarkType viewerBookmark;
static char *fbmCurrentText;
static char categoryNameLabel[ dmCategoryLength ];

//-----------------------------------------------------------------------
// Functions defined in other files (will remove soon).
//-----------------------------------------------------------------------

DmOpenRef getBookmarkDB();

//-----------------------------------------------------------------------
// Public functions: implementation
//-----------------------------------------------------------------------

//-----------------------------------------------------------------------
// Local functions: implementation
//-----------------------------------------------------------------------

//! Applies changes to bookmark record from Add Bookmark dialog controls.
/*!
    The annotation is currently applied separately, elswhere.
    \param category Category (index) maintained in the form's event loop.
    \param categoryEdited True if user edited categories.
*/
static FRMADDBOOKMARK_SECTION UInt16 frmAddBookmark_ApplyChanges
    (UInt16 category, Boolean categoryEdited) {
    FormPtr frm;
    UInt16 attr;

    DmRecordInfo(getBookmarkDB(), editingBookmarkIndex, &attr, NULL, NULL);

    frm = FrmGetActiveForm();

    // Compare the current category to the category setting of the
    // dialog. Update the record if the categories are different.
    if ((attr & dmRecAttrCategoryMask) != category) {
        attr = (attr & ~dmRecAttrCategoryMask) | category;
        DmSetRecordInfo(getBookmarkDB(), editingBookmarkIndex, &attr, NULL);
    }
    //return (updateCode);
    return 0;
}


//! Initialially sets the trgAddBookmarkCategory trigger
/*!
    \param categoryP Pointer to the category (index) maintained in
        this form's event loop.
*/
static FRMADDBOOKMARK_SECTION void frmAddBookmark_trgAddBookmarkCategory_Init
    (UInt16 * categoryP) {
    UInt16 attr;
    UInt16 category;
    Char *name;
    ControlPtr ctl;

    DmRecordInfo(getBookmarkDB(), editingBookmarkIndex, &attr, NULL, NULL);

    // Set the label of the category trigger.
    category = attr & dmRecAttrCategoryMask;
    ctl = getObjectPtr(trgAddBookmarkCategory);
    name = (Char *) CtlGetLabel(ctl);
    CategoryGetName(getBookmarkDB(), category, categoryNameLabel);
    CategorySetTriggerLabel(ctl, categoryNameLabel);

    // Return the category back to the Event loop for this form.
    *categoryP = category;
}


//! Refreshes the parent form of this form.
/*!
    This form can be called by multiple forms, such as the frmMain and
    frmBookmark .
    \return True if handled.
*/
static FRMADDBOOKMARK_SECTION Boolean frmAddBookmark_RefreshParentForm()
{
    if (lastForm == frmBookmark) {
        FrmUpdateForm(frmBookmark, bookmarkListAndCategoryUpdateCode);
    }
    UpdateMainOnReentry();

    return true;
}

//! Free memory allocated for this form
static FRMADDBOOKMARK_SECTION void frmAddBookmark_FreeMemory()
{
    MemPtrFree(fbmCurrentText);
}

//! Event handler when user clicks this form's OK button
/*!
    \param Pointer to the click event onto this button.
    \param category The category (index) maintained in this form's event
        loop.
    \return True if handled.
*/
static FRMADDBOOKMARK_SECTION Boolean frmAddBookmark_cmdOK_OnSelect
    (EventPtr event, UInt16 category, Boolean categoryEdited) {
    frmAddBookmark_ApplyChanges(category, categoryEdited);
    frmAddBookmark_FreeMemory();
    frmAddBookmark_RefreshParentForm();
    FrmReturnToForm(lastForm);
    return true;
}

//! Event handler when user clicks this form's Note button
/*!
    \param Pointer to the click event onto this button.
    \return True if handled.
*/
static FRMADDBOOKMARK_SECTION Boolean frmAddBookmark_cmdNote_OnSelect
    (EventPtr event, UInt16 category, Boolean categoryEdited)
{
    frmAddBookmark_ApplyChanges(category, categoryEdited);
    frmAddBookmark_FreeMemory();
    FrmReturnToForm(lastForm);
    BmkEditAnnotation(editingBookmarkIndex);

    return true;
}

//! Event handler when user selects the trgAddBookmarkCategory trigger.
/*!
    \param Pointer to the click event onto this button.
    \param categoryP Pointer to the category (index) maintained in
        this form's event loop.
    \return True if handled.
*/
static FRMADDBOOKMARK_SECTION Boolean
    frmAddBookmark_trgAddBookmarkCategory_OnSelect(EventPtr event,
    UInt16 * categoryP) {
    Char *categoryName;
    Boolean categoryEdited;

    currentForm = FrmGetActiveForm();
//    SysFatalAlert("Entered Category OnSelect");

    categoryName = (Char *) CtlGetLabel(getObjectPtr(trgAddBookmarkCategory));

//    SysFatalAlert("Got the label");

    categoryEdited = CategorySelect(getBookmarkDB(), currentForm, trgAddBookmarkCategory, lstAddBookmarkCategory, false,        // false=No 'All' item in the list
        categoryP,              // passed in as argument to this function
        categoryName, 1, categoryDefaultEditCategoryString);

//    SysFatalAlert("Finished category select");

    return (categoryEdited);
}

//! Event handler when user clicks this form's Cancel button
/*!
    \param Pointer to the click event onto this button.
    \return True if handled.
*/
static FRMADDBOOKMARK_SECTION Boolean frmAddBookmark_cmdCancel_OnSelect
    (EventPtr event) {
    frmAddBookmark_FreeMemory();

    // If we press cancel on a new bookmark, then delete we delete it.
    // Otherwise it was editing an existing bookmark, so do nothing.
    if (isNewBookmark) {
        BmkDelBookmark(editingBookmarkIndex);
    }
    frmAddBookmark_RefreshParentForm();

    // We don't need to refresh since the display hasn't changed.
    FrmReturnToForm(lastForm);

    return true;
}


//! Event handler when user clicks this form's Delete button
/*!
    \param Pointer to the click event onto this button.
    \return True if handled.
*/
static FRMADDBOOKMARK_SECTION Boolean frmAddBookmark_cmdDelete_OnSelect
    (EventPtr event) {
    BmkDelBookmark(editingBookmarkIndex);
    frmAddBookmark_FreeMemory();
    frmAddBookmark_RefreshParentForm();
    UpdateMainOnReentry();
    FrmReturnToForm(lastForm);
    return true;
}

//! Event handler for when this form closes.
/*!
    \param Pointer to the click event onto this button.
    \return False to allow the OS to erase the form and frees memory.
*/
static FRMADDBOOKMARK_SECTION Boolean frmAddBookmark_OnClose(EventPtr event) {
    frmAddBookmark_FreeMemory();

    return false;
}

//! Initialize the lblCurrentLocation label on this form.
static FRMADDBOOKMARK_SECTION void frmAddBookmark_lblCurrentLocation_Init()
{
    RectangleType lblbd, frmbd;
    FormPtr frmP = FrmGetActiveForm();

    FrmGetObjectBounds(frmP, FrmGetObjectIndex(frmP, lblCurrentLocation),
        &lblbd);

    if (romVersion >= 0x04000000)
        WinGetBounds(FrmGetWindowHandle(frmP), &frmbd);
    else
        frmbd.extent.x = 160;

    if (isNewBookmark) {
        fbmCurrentText =
            InfGetComplexFormattedVerse(upperViewer.version,
            viewerBookmark.book, viewerBookmark.chapter, viewerBookmark.verse);
    } else {
        fbmBookmark = BmkGetBookmark(editingBookmarkIndex);
        fbmCurrentText =
            InfGetComplexFormattedVerse(upperViewer.version,
            fbmBookmark.book, fbmBookmark.chapter, fbmBookmark.verse);
    }

    FntSetFont(HanderaAdjustFont(0));
    if (FntCharsWidth(fbmCurrentText, StrLen(fbmCurrentText)) >
        frmbd.extent.x - lblbd.topLeft.x) {

        MemPtrFree(fbmCurrentText);
        fbmCurrentText =
            InfGetSimpleFormattedVerse(upperViewer.version,
            viewerBookmark.book, viewerBookmark.chapter, viewerBookmark.verse);
    }

    FrmCopyLabel(currentForm, lblCurrentLocation, fbmCurrentText);
}

//! Event handler for when this form opens
/*!
    \param Pointer to the click event onto this button.
    \param categoryP Pointer to the category (index) maintained in
        this form's event loop.
    \return True if handled.
*/
static FRMADDBOOKMARK_SECTION Boolean frmAddBookmark_OnOpen
    (EventPtr event, UInt16 * categoryP)
{
    currentForm = FrmGetActiveForm();

    FrmDrawForm(currentForm);
	if (renCopyRef){
		renCopyRef = false;
		viewerBookmark.chapter = xrefChapter;
		viewerBookmark.verse   = xrefVerse;
	} else {
		viewerBookmark.chapter = upperViewer.chapter;
		viewerBookmark.verse   = upperViewer.verse;
	}
	viewerBookmark.book    = upperViewer.book;

    if (isNewBookmark) {
		editingBookmarkIndex = BmkSeek(viewerBookmark.book,
        	    viewerBookmark.chapter, viewerBookmark.verse);
		isNewBookmark = editingBookmarkIndex == -1;
	}
    if (isNewBookmark) {

    // If its a new bookmark...
    // if (isNewBookmark) {
        // ...then add a new bookmark for us to play with (we will
        // delete if they press cancel). The editingBookmarkIndex
        // is the returned index of the bookmark we just added.
        editingBookmarkIndex =
            BmkAddBookmark(viewerBookmark.book,
        	    viewerBookmark.chapter, viewerBookmark.verse);
    }
    // Initialize the category popup trigger and the current location
    // label. The Category trigger initialization needes to be after the
    // BmkAddBookmark call above.
    frmAddBookmark_lblCurrentLocation_Init();
    frmAddBookmark_trgAddBookmarkCategory_Init(categoryP);

    return true;
}

//! Primary event handler for this form.
/*!
    \param Pointer to the event passed on from the application
        event handler.
*/
Boolean frmAddBookmark_HandleEvent(EventPtr event) {
    Boolean handled = false;
    static Boolean categoryEdited;
    static UInt16 category;

    handled = ResizeHandleEvent(event);
    if (handled)
        return handled;

    switch (event->eType) {
        case frmOpenEvent:
            handled = frmAddBookmark_OnOpen(event, &category);
            break;
        case ctlSelectEvent:
            switch (event->data.ctlSelect.controlID) {
                case cmdOK:
                    handled =
                        frmAddBookmark_cmdOK_OnSelect(event, category,
                        categoryEdited);
                    UpdateMain();
                    break;
                case cmdCancel:
                    handled = frmAddBookmark_cmdCancel_OnSelect(event);
                    break;
                case cmdDelete:
                    handled = frmAddBookmark_cmdDelete_OnSelect(event);
                    break;
                case cmdNote:
                    handled =
                        frmAddBookmark_cmdNote_OnSelect(event, category,
                        categoryEdited);
                    break;
                case trgAddBookmarkCategory:
                    categoryEdited =
                        frmAddBookmark_trgAddBookmarkCategory_OnSelect(event,
                        &category) || categoryEdited;
                    handled = true;
                    break;
            }
            break;
        case frmCloseEvent:
            handled = frmAddBookmark_OnClose(event);
            break;
        default:
            break;
    }
    return handled;
}
